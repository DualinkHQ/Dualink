#include "viewer.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QKeySequence>
#include <QMediaDevices>
#include <QQuickWindow>
#include <QSGImageNode>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>

using namespace dl::view;

namespace {
const QList<int> &keyCodes() {
    static const QList<int> codes = [] {
        QList<int> result{0, Qt::Key_Left, Qt::Key_Up, Qt::Key_Right, Qt::Key_Down, Qt::Key_Return,
            Qt::Key_Backspace, Qt::Key_Space, Qt::Key_Insert, Qt::Key_Delete, Qt::Key_Home,
            Qt::Key_End, Qt::Key_PageUp, Qt::Key_PageDown};
        for (int key = Qt::Key_A; key <= Qt::Key_Z; ++key) result.append(key);
        for (int key = Qt::Key_0; key <= Qt::Key_9; ++key) result.append(key);
        return result;
    }();
    return codes;
}
const QList<int> padCodes{-1,0,1,10,11,8,9,14,15,2,3,4,5,6,7,16,17,18,19,20,21,22,23};
}

GameMonitor::GameMonitor(QObject *parent) : QObject(parent) {
    QSettings settings;
    bindings.matchLetters(settings.value("viewer/face", false).toBool());
    for (int id = 0; id < 24; ++id) {
        if (!validControl(id)) continue;
        const QString prefix = "viewer/input/" + QString::number(id);
        bool ok = false;
        const int key = settings.value(prefix + "/key").toInt(&ok);
        if (ok && keyCodes().contains(key)) bindings.key[id] = key;
        const int pad = settings.value(prefix + "/pad").toInt(&ok);
        if (ok && padCodes.contains(pad)) bindings.pad[id] = pad;
    }
    receiver.setBindings(bindings);
    connect(&poll, &QTimer::timeout, this, [this] {
        if (buttons() != previousButtons) {
            previousButtons = buttons();
            emit buttonsChanged();
        }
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

QStringList GameMonitor::keyNames() const {
    QStringList result;
    for (int key : keyCodes())
        result.append(key ? QKeySequence(key).toString(QKeySequence::PortableText) : QStringLiteral("—"));
    return result;
}

QList<int> GameMonitor::keyMap() const {
    QList<int> result;
    for (int code : bindings.key) result.append(int(keyCodes().indexOf(code)));
    return result;
}
QList<int> GameMonitor::padMap() const {
    QList<int> result;
    for (int code : bindings.pad) result.append(int(padCodes.indexOf(code)));
    return result;
}

void GameMonitor::applyBindings() {
    receiver.setBindings(bindings);
    QSettings settings;
    for (int id = 0; id < 24; ++id) {
        if (!validControl(id)) continue;
        const QString prefix = "viewer/input/" + QString::number(id);
        settings.setValue(prefix + "/key", bindings.key[id]);
        settings.setValue(prefix + "/pad", bindings.pad[id]);
    }
    settings.sync();
    saved = settings.status() == QSettings::NoError;
    emit bindingsChanged();
    emit stateChanged();
    emit buttonsChanged();
}

void GameMonitor::assign(int id, bool pad, int choice) {
    const auto &codes = pad ? padCodes : keyCodes();
    if (!validControl(id) || choice < 0 || choice >= codes.size()) return;
    auto &map = pad ? bindings.pad : bindings.key;
    const int selected = codes.at(choice);
    if (selected == map[id]) return;
    if (choice != 0)
        for (int i = 0; i < 24; ++i)
            if (validControl(i) && map[i] == selected) map[i] = map[id];
    map[id] = selected;
    applyBindings();
}

void GameMonitor::matchLetters(bool letters) {
    for (int id = 0; id < 24; ++id) {
        if ((id >= 2 && id <= 9) || id >= 14) {
            const int source = bindings.pad[id];
            if (source == 0 || source == 1 || source == 10 || source == 11) bindings.pad[id] = -1;
        }
    }
    bindings.matchLetters(letters);
    applyBindings();
}

void GameMonitor::resetBindings() {
    bindings = {};
    applyBindings();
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
    emit buttonsChanged();
    emit stateChanged();
}

void GameMonitor::arm(bool enabled) {
    receiver.setArmed(enabled);
    emit buttonsChanged();
    emit stateChanged();
}
void GameMonitor::press(int key, bool down) { receiver.press(key, down); }
void GameMonitor::control(int id, bool down) { receiver.control(id, down); }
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
