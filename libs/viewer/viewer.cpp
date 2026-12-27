#include "viewer.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMediaDevices>
#include <QQuickWindow>
#include <QSGImageNode>
#include <QStandardPaths>
#include <QStorageInfo>

using namespace dl::view;

GameMonitor::GameMonitor(QObject *parent) : QObject(parent) {
    connect(&poll, &QTimer::timeout, this, [this] {
        const auto seq = receiver.changed.load();
        if (generation != seq) {
            generation = seq;
            emit frameChanged();
        }
        if (++ticks >= 12) {
            ticks = 0;
            emit stateChanged();
        }
    });
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState s) {
        if (s != Qt::ApplicationActive) arm(false);
    });
}

QVariantMap GameMonitor::metrics() const {
    const Metrics m = receiver.stats();
    return {{"top", m.top}, {"bottom", m.bottom}, {"losses", m.losses},
        {"invalid", m.invalid}, {"depth", m.depth}, {"mbps", m.mbps},
        {"mode", m.protocol}, {"quality", m.quality}, {"decode", m.decode},
        {"assembly", m.assembly}, {"upload", renderNs.load() < 0 ? -1. : renderNs.load() / 1e6}};
}

void GameMonitor::timed(qint64 duration) {
    const auto old = renderNs.load();
    renderNs = old < 0 ? duration : (old * 7 + duration) / 8;
}

void GameMonitor::refreshDevices() {
    devices = QMediaDevices::audioInputs();
    emit sourcesChanged();
}

QStringList GameMonitor::sources() const {
    QStringList result;
    for (const auto &d : devices) result << d.description();
    return result;
}

QUrl GameMonitor::defaultFolder() const {
    return QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::MoviesLocation));
}

void GameMonitor::start(const QVariantMap &p) {
    Config cfg;
    cfg.demo = p.value("demo").toBool();
    cfg.local = QHostAddress(p.value("local").toString().trimmed());
    cfg.peer = QHostAddress(p.value("peer").toString().trimmed());
    cfg.modern = p.value("modern").toBool();
    cfg.port = quint16(std::clamp(p.value("port", 8001).toInt(), 1024, 65535));
    cfg.options.mode = std::clamp(p.value("mode").toInt(), 0, 2);
    cfg.options.quality = std::clamp(p.value("quality", 72).toInt(), 10, 100);
    cfg.options.mbps = std::clamp(p.value("mbps", 12).toInt(), 4, 20);
    cfg.options.priority = std::clamp(p.value("priority").toInt(), 0, 3);
    cfg.options.automatic = p.value("automatic").toBool();
    cfg.options.wide = p.value("wide").toBool();
    cfg.sendRequest = p.value("request", true).toBool();
    const int source = p.value("source", 1).toInt();
    cfg.options.audio = source == 1;
    cfg.monitor = p.value("monitor").toBool();
    if (source >= 2) {
        cfg.line = true;
        const auto requested = devices.value(source - 2);
        for (const auto &d : QMediaDevices::audioInputs())
            if (!requested.isNull() && requested.id() == d.id()) cfg.audioDevice = d;
    }
    receiver.swapButtons = p.value("swapAB").toBool();
    receiver.connectTo(cfg);
    renderNs = -1;
    poll.start(9);
    emit stateChanged();
}

void GameMonitor::stop() {
    receiver.disconnectFromPeer();
    poll.stop();
    renderNs = -1;
    emit frameChanged();
    emit stateChanged();
}

void GameMonitor::arm(bool enabled) {
    receiver.setArmed(enabled);
    emit stateChanged();
}
void GameMonitor::press(int key, bool down) { receiver.press(key, down); }
void GameMonitor::setVolume(int percent) { receiver.volume = std::clamp(percent, 0, 100); }
void GameMonitor::tap(qreal x, qreal y, qreal w, qreal h, bool down) { receiver.tap({x, y}, {w, h}, down); }
QImage GameMonitor::image(int panel) const { return receiver.frames()[panel == 1]; }

bool GameMonitor::save(const QUrl &folder, bool movie) {
    if (movie && receiver.movie.status == 1) {
        receiver.movie.end();
        emit stateChanged();
        return receiver.movie.status != 3;
    }
    if (!ready() || !folder.isLocalFile() || folder.toLocalFile().isEmpty()) return false;
    QDir dir(folder.toLocalFile());
    if (!dir.exists() && !dir.mkpath(".")) return false;
    const auto filename = "Dualink-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")
        + (movie ? ".avi" : ".png");
    QStorageInfo storage(dir.absolutePath());
    if (storage.isValid() && storage.bytesAvailable() < (movie ? 32 : 1) * 1024 * 1024) return false;
    const QString path = dir.filePath(filename);
    if (movie) receiver.movie.begin(path, receiver.frames());
    else {
        QFile file(path);
        if (!file.open(QFile::NewOnly | QFile::WriteOnly)
            || !combine(receiver.frames()).save(&file, "PNG") || !file.flush()) return false;
    }
    lastName = filename;
    emit stateChanged();
    return true;
}

GameSurface::GameSurface(QQuickItem *parent) : QQuickItem(parent) {
    setFlag(ItemHasContents);
    connect(this, &QQuickItem::smoothChanged, this, &QQuickItem::update);
}

void GameSurface::setMonitor(GameMonitor *value) {
    if (owner == value) return;
    if (owner) disconnect(owner, nullptr, this, nullptr);
    owner = value;
    if (owner) {
        connect(owner, &GameMonitor::frameChanged, this, &QQuickItem::update);
        connect(owner, &QObject::destroyed, this, &QQuickItem::update);
    }
    emit monitorChanged();
    update();
}

void GameSurface::setPanel(int value) {
    if (index == value) return;
    index = value;
    emit panelChanged();
    update();
}

QSGNode *GameSurface::updatePaintNode(QSGNode *old, UpdatePaintNodeData *) {
    delete old;
    if (!owner || !window() || !isVisible()) return nullptr;
    const auto image = owner->image(index);
    if (image.isNull()) return nullptr;
    QElapsedTimer timer;
    timer.start();
    auto *texture = window()->createTextureFromImage(image, QQuickWindow::TextureIsOpaque);
    if (!texture) return nullptr;
    auto *node = window()->createImageNode();
    if (!node) { delete texture; return nullptr; }
    node->setOwnsTexture(true);
    node->setTexture(texture);
    node->setFiltering(smooth() ? QSGTexture::Linear : QSGTexture::Nearest);
    node->setRect(boundingRect());
    owner->timed(timer.nsecsElapsed());
    return node;
}
