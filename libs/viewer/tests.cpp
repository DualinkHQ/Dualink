#include "decoder.h"
#include "demo.h"
#include "gamepad.h"
#include "shellitem.h"
#include "viewer.h"

#include <QBuffer>
#include <QtMath>
#include <cmath>
#include <QQuickWindow>
#include <QMouseEvent>
#include <QSettings>
#include <QSignalSpy>
#include <QScreen>
#include <QQmlApplicationEngine>
#include <QTemporaryDir>
#include <tuple>
#include <QTest>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QNetworkDatagram>
#include <QtEndian>

using namespace dl::view;

class ViewerTests : public QObject {
    Q_OBJECT
    QTemporaryDir tmp;

    static QByteArray wire(int id, int flags, int type, int index, const QByteArray &body) {
        QByteArray p;
        return p.append(char(id)).append(char(flags)).append(char(type)).append(char(index)).append(body);
    }
    static QByteArray rs(int seq, int part, QByteArray data) {
        QByteArray packet(1448, 0);
        qToLittleEndian(quint16(seq << 4), packet.data());
        qToLittleEndian(quint16(seq | part << 14), packet.data() + 2);
        memcpy(packet.data() + 4, data.data(), std::min<int>(payload, int(data.size())));
        return packet;
    }
    static QByteArray terminal(int flags, int rows, const QByteArray &end) {
        QByteArray data(6, 0);
        qToLittleEndian(quint16(0x8080 | flags), data.data());
        qToLittleEndian(quint16(0x4000), data.data() + 2);
        qToLittleEndian(quint16((rows << 11) | end.size()), data.data() + 4);
        return data + end;
    }
    QString artifact(QString name) const {
        QString dir = qEnvironmentVariable("DUALINK_VIEWER_TEST_OUTPUT");
        return QDir(dir.isEmpty() ? tmp.path() : dir).filePath(name);
    }

private slots:
    void frenchTranslations(){
        QQmlApplicationEngine engine;
        engine.loadData(R"(
import QtQuick
import Dualink.Viewer
QtObject {
    property string languageName: I18n.names[5]
    property string settingsLabel: I18n.text(6, "Settings", "")
    property string missing: Object.keys(I18n.extra).filter(key => !I18n.extra[key][3]?.trim()).join(", ")
}
)");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *labels = engine.rootObjects().front();
        QCOMPARE(labels->property("languageName").toString(), QStringLiteral("Français"));
        QCOMPARE(labels->property("settingsLabel").toString(), QStringLiteral("Paramètres"));
        QCOMPARE(labels->property("missing").toString(), QString());
    }

    void entireDeviceFitsWindow() {
        dl::console::Spec s;
        s.fitWindow = true;
        s.preview = true;
        for (int model = 0; model < 6; ++model) {
            s.model = model;
            for (const QSize size : {QSize(320, 280), QSize(320, 520), QSize(550, 292)}) {
                s.width = size.width();
                s.height = size.height();
                for (auto [yaw, pitch, angle] : {std::tuple{45, -36, 180}, {65, 54, 154},
                                                {-28, 32, 139}, {118, 76, 95}, {-165, -42, 0}}) {
                    s.yaw = yaw;
                    s.pitch = pitch;
                    s.angle = angle;
                    const auto frame = dl::console::render(s);
                    const auto &image = frame->housing;
                    for (int x = 0; x < image.width(); ++x) {
                        QVERIFY(!qAlpha(image.pixel(x, 0)));
                        QVERIFY(!qAlpha(image.pixel(x, image.height()-1)));
                    }
                    for (int y = 0; y < image.height(); ++y) {
                        QVERIFY(!qAlpha(image.pixel(0, y)));
                        QVERIFY(!qAlpha(image.pixel(image.width()-1, y)));
                    }
                }
            }
        }
    }
    void orbitKeepsMagnification() {
        dl::console::Spec s;
        s.width=540; s.height=300; s.preview=true;
        // With zero yaw both ends of a horizontal LCD line share a depth.
        // Correct the measured width for perspective to recover camera scale.
        auto scale = [&](){
            const auto scene=dl::console::render(s);
            const auto &plane=scene->plane[1];
            const auto a=plane.map(QPointF(0,.5)), b=plane.map(QPointF(1,.5));
            const double pitch=qDegreesToRadians(s.pitch);
            const double depth=42.7*std::sin(pitch)+.61*std::cos(pitch);
            return (b.x()-a.x())*(1-depth/610.);
        };
        s.yaw=0; s.pitch=0;
        const auto front=scale();
        QVERIFY(front>0);
        for(double tilt:{-35.,25.,60.,75.}){
            s.pitch=tilt;
            QVERIFY(qAbs(scale()/front-1)<.001);
        }
        s.zoom=1.3;
        QVERIFY(qAbs(scale()/front-1.3)<.001);
        // In a portrait viewport, yaw used to cause a second width-based fit.
        s.width=300; s.height=540; s.pitch=0; s.zoom=1;
        for(double yaw:{0.,-45.,70.}){
            s.yaw=yaw;
            const auto scene=dl::console::render(s);
            const auto &lcd=scene->plane[1];
            const auto span=lcd.map(QPointF(.5,1)).y()-lcd.map(QPointF(.5,0)).y();
            const double depth=.61*std::cos(qDegreesToRadians(yaw));
            const double expected=.92*s.width/160*63.72/s.height;
            QVERIFY(qAbs(span*(1-depth/610.)-expected)<.001);
        }
    }
    void physicalModels() {
        for (int n=0;n<6;n++) {
            dl::console::Spec spec;
            spec.model=n; spec.width=640; spec.height=560; spec.preview=true;
            spec.yaw=-24; spec.pitch=25; spec.angle=142;
            auto scene=dl::console::render(spec);
            QVERIFY(scene->visible[0]&&scene->visible[1]);
            for (QPointF uv: {QPointF(.08,.1),QPointF(.5,.5),QPointF(.90,.90)}) {
                auto p=scene->plane[1].map(uv);
                QCOMPARE(scene->hit(p),24);
                const auto t=scene->touch(p);
                QVERIFY(qAbs(t.x()-uv.x()*320)<.1&&qAbs(t.y()-uv.y()*240)<.1);
            }
            spec.mapping=true;spec.yaw=0;spec.pitch=10;
            auto mapped=dl::console::render(spec);
            QSet<int> controls;
            for(const auto &item:mapped->targets){
                auto v=item.toMap();
                QPointF p(v["x"].toDouble(),v["y"].toDouble());
                const int id=v["id"].toInt();
                QCOMPARE(mapped->hit(p),id);
                controls.insert(id);
            }
            QCOMPARE(controls.size(),n<3?16:22);
            QCOMPARE(controls.contains(15),n>=3);
            spec.mapping=false;spec.angle=0;
            auto shut=dl::console::render(spec);
            QCOMPARE(shut->visible[0],n==2);
            QCOMPARE(shut->hit(shut->plane[1].map(QPointF(.5,.5)))==24,n==2);
        }
    }
    void initTestCase() {
        QQuickWindow::setDefaultAlphaBuffer(true);
        QVERIFY(tmp.isValid());
        QCoreApplication::setOrganizationName("DualinkTests");
        QCoreApplication::setApplicationName("ViewerTests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tmp.path());
    }
    void input() {
        QCOMPARE(controls({}, true).toHex(), "ff0f000000000002fff77f008100808000000000");
        QCOMPARE(controls({}, false).toHex(), "ff0f000000000002fff77f00");
        Input state;
        state.zl = state.zr = true;
        state.stick = {1, 1};
        QCOMPARE(controls(state, false), controls({}, false));
        QCOMPARE(controls(state, true).mid(12, 2).toHex(), "8106");
        Bindings map;
        map.matchLetters(true);
        QCOMPARE(mapInput({1}, {}, map, 0).buttons, 2);
        QCOMPARE(mapInput({}, {Qt::Key_X, Qt::Key_E}, map, 0).buttons, 257);
        map.pad[0] = 16;
        map.pad[16] = 0;
        Input thumb;
        thumb.pad = {.7, .1};
        auto combined = mapInput(thumb, {Qt::Key_Z}, map, (1u << 7) | (1u << 14) | (1u << 23));
        QCOMPARE(combined.buttons, 131);
        QCOMPARE(combined.stick, QPointF(0,-1));
        QVERIFY(combined.zl);
        QCOMPARE(activeButtons(combined, true), 131u | (1u << 14) | (1u << 23));
        QCOMPARE(activeButtons(combined, false), 131u);
        QCOMPARE(mapInput({1}, {}, map, 0).pad.x(), 1.);
        for (qreal scale : {1., 1.25, 1.5, 2., 3.5}) {
            QSizeF size(320 * scale, 240 * scale);
            QCOMPARE(*touchAt(QPointF(160,120)*scale,size), QPoint(160,120));
            QCOMPARE(*touchAt(QPointF(319.5,239.5)*scale,size), QPoint(319,239));
            QVERIFY(!touchAt({size.width(), 1},size));
            QVERIFY(!touchAt({-1, 1},size));
        }
        QVERIFY(!lan(0x08080808));
        QCOMPARE(request(0, nullptr, 0).size(), 84);
        Options o;
        o.mode = Delta;
        QCOMPARE(request(1, &o, 8001).mid(32, 8).toHex(), "411f00c002000000");
    }
    void mapping() {
        GameMonitor original;
        original.resetBindings();
        const auto keys = original.keyMap(), pad = original.padMap();
        original.assign(0, false, keys[1]);
        original.assign(8, true, pad[6]);
        original.assign(12, true, 1);
        original.assign(1, false, 10000);
        original.assign(-1, false, 2);
        QVERIFY(original.mappingSaved());
        GameMonitor restored;
        QCOMPARE(restored.keyMap()[0], keys[1]);
        QCOMPARE(restored.keyMap()[1], keys[0]);
        QCOMPARE(restored.padMap()[8], pad[6]);
        QCOMPARE(restored.padMap()[6], pad[8]);
        QCOMPARE(restored.padMap()[12], 0);
        restored.matchLetters(true);
        QCOMPARE(restored.padMap()[0], pad[1]);
        restored.resetBindings();
        QCOMPARE(restored.keyMap(), keys);
        QCOMPARE(restored.padMap(), pad);
    }
    void packetLoss() {
        Packets p;
        QList<int> panels;
        p.frame = [&](const Frame &f) {
            panels.append(f.panel);
            return f.segments[0].size() > 0;
        };
        QByteArray start = wire(255, 1, 2, 0, QByteArray(payload,'x'));
        QByteArray tail = wire(255, 17, 2, 1, "end");
        p.consume(tail, 1);
        p.consume(tail, 2);
        p.consume(start, 3);
        p.consume(start, 4);
        p.consume(wire(0, 16, 2, 0, "bottom"), 5);
        p.consume(wire(0, 17, 2, 0, "top"), 6);
        p.consume(wire(1, 17, 2, 1, "missing"), 7);
        p.tick(126000);
        p.consume(wire(2, 1, 2, 0, "bad size"), 126001);
        p.consume("x", 126002);
        p.consume(wire(2, 1, 9, 0, "bad format"), 126003);
        QCOMPARE(panels, QList<int>({0,1,0}));
        QCOMPARE(p.dropped, 1);
        QCOMPARE(p.invalid, 3);
        QCOMPARE(p.repeated, 2);
    }
    void delta() {
        Decoder decoder;
        Packets p;
        QImage image;
        QByteArray feedback;
        p.reply = [&](auto &data) { feedback = data; };
        p.frame = [&](const Frame &f) { image = decoder.decode(f); return !image.isNull(); };
        p.resync = [&] { decoder.clear(); };
        auto hello = QByteArray::fromHex("0c00");
        p.consume(hello, 1);
        QCOMPARE(feedback, hello);
        // 15 x 25 MCUs, 4:2:0, 6 blocks per MCU. Y DC +8 (100 1000)
        // followed by EOB. All remaining differences and EOBs are zero.
        QByteArray first(payload, 0);
        first[0] = '\x90';
        QByteArray end(1088, 0);
        const auto frameEnd = terminal(0x101f, 25, end);
        p.consume(rs(1,3,frameEnd), 5000);
        QCOMPARE(feedback.toHex(), "100000002000");
        QCOMPARE(p.depth(), 1);
        p.consume(rs(0,0,first), 10000);
        QCOMPARE(p.depth(), 0);
        QCOMPARE(p.recovered, 1);
        QCOMPARE(image.size(), QSize(400,240));
        QCOMPARE(image.pixelColor(0, 0), QColor(129,129,129));
        p.consume(rs(2,0,first), 15000);
        p.consume(rs(3,3,frameEnd), 20000);
        QCOMPARE(image.pixelColor(200, 0), QColor(130,130,130));
        p.consume(rs(5,3,frameEnd), 25000);
        p.tick(810000);
        QCOMPARE(p.dropped, 1);
        QCOMPARE(feedback.toHex(), "5100");
        p.consume(hello, 830000);
        p.consume(rs(0,0,first), 840000);
        p.consume(rs(1,3,frameEnd), 850000);
        QCOMPARE(image.pixelColor(123,234), QColor(129,129,129));
        p.consume(rs(2,3,terminal(0x101f, 30, "xx")), 860000);
        QCOMPARE(p.invalid, 1);
    }
    void reliable() {
        QImage img(240, 320, QImage::Format_RGB32);
        img.fill(QColor("#994c34"));
        QBuffer jpeg;
        jpeg.open(QIODevice::WriteOnly);
        QVERIFY(img.save(&jpeg, "JPEG", 72));
        const int start = int(jpeg.data().indexOf("\xff\xda"));
        QVERIFY(start > 0);
        const int offset = start + 2 + qFromBigEndian<quint16>(jpeg.data().data() + start + 2);
        QByteArray scan = jpeg.data().mid(offset, jpeg.size() - offset - 2);
        scan.replace(QByteArray::fromHex("ff00"), QByteArray::fromHex("ff"));
        Decoder decoder;
        Packets p;
        QImage decoded;
        p.frame = [&](const Frame &f) { decoded = decoder.decode(f); return !decoded.isNull(); };
        p.consume(QByteArray::fromHex("0c00"), 1);
        int seq = 0;
        while (scan.size() > payload - 6) {
            p.consume(rs(seq++,0,scan.left(payload)), 2);
            scan.remove(0,payload);
        }
        p.consume(rs(seq,3,terminal(0x200|72,20,scan)), 3);
        QCOMPARE(decoded.size(), QSize(320,240));
        QVERIFY(std::abs(decoded.pixelColor(0, 0).red() - 153) <= 3);
    }
    void audio() {
        Audio pcm;
        QVERIFY(pcm.open({}, false, false));
        Packets p;
        p.sound = [&](int id,QByteArrayView b,bool r) { pcm.push(id,b,r); };
        QByteArray silent(audioBlock, 0);
        p.consume(wire(1,0,4,0,silent), 0);
        QVERIFY(pcm.pump(1000, 0).isEmpty());
        p.consume(wire(2,0,4,0,silent+silent), 1);
        p.consume(wire(4,0,4,0,silent+silent), 2);
        QVERIFY(!pcm.pump(10000, 0).isEmpty());
        QCOMPARE(pcm.state, Quiet);
        p.consume(QByteArray::fromHex("0c00"), 12000);
        p.consume(rs(0,3,QByteArray::fromHex("008000e8")+silent+silent), 13000);
        p.consume(rs(1,3,QByteArray::fromHex("008000e0")+silent+QByteArray(audioBlock,1)), 14000);
        QVERIFY(!pcm.pump(20000, 0).isEmpty());
        QCOMPARE(pcm.state, Audible);
        pcm.pump(390000, 0);
        QCOMPARE(pcm.state, Waiting);
    }
    void continuousAudio() {
        Audio pcm;
        QVERIFY(pcm.open({}, false, false));
        const QByteArray sound(audioBlock, 1);
        qint64 now = 0;
        for (int i = 0; i < 4096; ++i) {
            now += 4900;
            pcm.push(i & 255, sound, false);
            const auto block = pcm.pump(now, 80);
            if (i >= 3) {
                QVERIFY(!block.isEmpty());
                QCOMPARE(pcm.state, Audible);
            }
        }
        pcm.pump(now += 500000, 80);
        QCOMPARE(pcm.state, Waiting);
        for (int i = 0; i < 4; ++i) pcm.push(210 + i, sound, false);
        QVERIFY(!pcm.pump(now + 20000, 80).isEmpty());
        QCOMPARE(pcm.state, Audible);
    }
    void movie() {
        QCOMPARE(Movie::audioSamples(89'478), 143'164'800u);
        QCOMPARE(Movie::audioSamples(89'479), 143'166'400u);
        QCOMPARE(Movie::audioSamples(108'000), 172'800'000u);
        Movie recording;
        const auto filename = artifact("signal.avi");
        QVERIFY(recording.open(filename));
        for (int i = 0; i < 30; ++i) {
            QByteArray signal(Movie::audioBytes, 0);
            if (i >= 15) {
                for (int n = 0; n < signal.size(); n += 4)
                    qToLittleEndian<qint16>(n % 384 < 192 ? 2048 : -2048, signal.data() + n);
            }
            QVERIFY(recording.append(combine({pattern(0,i),pattern(1,i)}),signal));
        }
        QVERIFY(recording.finish());
        QFile avi(filename);
        QVERIFY(avi.open(QFile::ReadOnly));
        const auto header = avi.read(512);
        const auto audio = header.indexOf("auds");
        QVERIFY(audio >= 0 && audio + 36 <= header.size());
        QCOMPARE(qFromLittleEndian<quint32>(header.constData() + audio + 32), 48000u);
        Movie other;
        QVERIFY(!other.open(filename));
        QVERIFY(!other.open(artifact("missing/file.avi")));
    }
    void localServices() {
        Receiver client;
        Config config;
        config.options.audio = false;
        client.connectTo(config);
        QCOMPARE(int(client.link), int(BadAddress));

        const QHostAddress loopback(QHostAddress::LocalHost);
        QTcpServer server;
        QUdpSocket luma, sender;
        if (!server.listen(loopback, 8000) || !luma.bind(loopback, 4950, QAbstractSocket::DontShareAddress))
            QSKIP("The local test ports are already in use");
        QVERIFY(sender.bind(loopback, 0));
        config.local = config.peer = loopback;
        config.port = sender.localPort();
        client.connectTo(config);
        QTRY_COMPARE(int(client.link), int(Busy));
        sender.close();
        client.connectTo(config);
        QTRY_VERIFY(server.hasPendingConnections());
        auto *connection = server.nextPendingConnection();
        QVERIFY(connection);
        QTRY_VERIFY(connection->bytesAvailable() >= 168);
        const auto command = connection->read(168);
        QCOMPARE(command.left(4).toHex(), "78563412");
        QCOMPARE(command.mid(96, 4).toHex(), "85030000");
        QCOMPARE(qFromLittleEndian<quint16>(command.data() + 116), config.port);

        simulate(sender, config.port, 1, 0);
        QTRY_COMPARE(int(client.link), int(Live));
        client.setArmed(true);
        client.press(Qt::Key_X, true);
        client.tap({240,180}, {480,360}, true);
        QByteArray lastReport;
        auto take = [&] {
            while (luma.hasPendingDatagrams()) lastReport = luma.receiveDatagram().data();
            return lastReport;
        };
        QTRY_VERIFY(take().size() == 12 && !(lastReport[0] & 1) && lastReport[7] == 1);
        auto active = take();
        QCOMPARE(active.size(), 12);
        QCOMPARE(active.at(0) & 1, 0);
        QCOMPARE(active.at(7), char(1));
        client.control(1, true);
        client.control(17, true);
        client.control(21, true);
        client.control(31, true);
        QTRY_VERIFY(take().size() == 12 && !(lastReport[0] & 3)
                    && (qFromLittleEndian<quint32>(lastReport.data() + 8) & 4095u) < 2047);
        active = take();
        QCOMPARE(active.size(), 12);
        QCOMPARE(active.at(0) & 3, 0);
        QVERIFY((qFromLittleEndian<quint32>(active.data() + 8) & 4095u) < 2047);
        client.control(1, false);
        client.control(17, false);
        client.disarm();
        // Previously transmitted reports can be queued before the worker
        // services a disarm request. Verify the actual neutral wire image.
        const auto released = QByteArray::fromHex("ff0f000000000002fff77f00");
        QTRY_COMPARE_WITH_TIMEOUT(take(), released, 1200);
        Bindings mapping;
        std::swap(mapping.key[0], mapping.key[1]);
        client.setBindings(mapping);
        client.setArmed(true);
        client.press(Qt::Key_Z, true);
        QTRY_VERIFY(take().size() == 12 && !(lastReport[0] & 1));
        active = take();
        QCOMPARE(active.size(), 12);
        QCOMPARE(active.at(0) & 1, 0);
        QCOMPARE(client.buttons.load() & 1u, 1u);
        client.setModern(true);
        QVERIFY(!client.armed);
        QTRY_COMPARE_WITH_TIMEOUT(take(), released, 1200);
        client.setArmed(true);
        client.press(Qt::Key_Z, true);
        QTRY_VERIFY(take().size() == 20 && !(lastReport[0] & 1));
        client.disconnectFromPeer();
        QTRY_COMPARE_WITH_TIMEOUT(take(), controls({}, true), 1200);
        QCOMPARE(client.buttons.load(), 0u);
    }
    void startScreen() {
        QQmlApplicationEngine engine;
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls.Basic
import Dualink.Viewer
ApplicationWindow {
    width: 900; height: 680; visible: true
    color: 'white'
    ViewerPage {
        anchors.fill: parent; objectName: 'page'
        onAddressEdited: address => peer = address
    }
}
)");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().front());
        auto *page = window->findChild<QQuickItem *>("page");
        auto *monitor = window->findChild<GameMonitor *>();
        QVERIFY(page && monitor);
        QVERIFY(monitor->validAddress("192.168.1.2"));
        QVERIFY(!monitor->validAddress("192.168.1.256"));
        QVERIFY(!monitor->validAddress("8.8.8.8"));
        QVERIFY(!monitor->validAddress("127.1"));
        auto find = [&](const char *name) { return window->findChild<QQuickItem *>(name); };
        auto click = [&](QQuickItem *item) {
            QTest::mouseClick(window, Qt::LeftButton, {}, item->mapToScene(item->boundingRect().center()).toPoint());
        };
        auto *mainField = find("viewerAddress");
        auto *start = find("viewerLaunch");
        auto *settings = find("viewerSettings");
        auto *options = window->findChild<QObject *>("viewerOptions");
        QVERIFY(mainField && start && settings && options);
        QVERIFY(mainField->isVisible() && start->isVisible());
        QSignalSpy switchRequested(page, SIGNAL(requestSwitch()));
        QSignalSpy changed(page, SIGNAL(addressEdited(QString)));
        QSignalSpy network(page, SIGNAL(editNetwork()));
        QTest::qWait(650);
        QVERIFY(window->grabWindow().save(artifact("start.png")));
        mainField->setProperty("text", "192.168.4.256");
        click(start);
        QVERIFY(find("viewerAddressError")->isVisible());
        QCOMPARE(changed.size(), 0);
        QCOMPARE(monitor->link(), int(Offline));
        mainField->setProperty("text", "127.0.0.1");
        page->setProperty("hostActive", true);
        QVERIFY(QMetaObject::invokeMethod(page, "launch"));
        QCOMPARE(switchRequested.size(), 1);
        QCOMPARE(monitor->link(), int(Offline));
        page->setProperty("hostActive", false);
        QVERIFY(QMetaObject::invokeMethod(page, "launch"));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(network.size(), 1);
        QCOMPARE(page->property("peer").toString(), "127.0.0.1");
        page->setProperty("localIp", "127.0.0.1");
        page->setProperty("japanese", true);
        page->setProperty("dark", true);
        window->setColor(QColor("#14161b"));
        window->resize(600,480);
        QTest::qWait(150);
        QVERIFY(window->grabWindow().save(artifact("start-compact.png")));
        click(settings);
        auto *edit = find("settingsAddress");
        auto *apply = find("settingsAddressApply");
        auto *changeLan = find("settingsNetwork");
        QVERIFY(edit && apply && changeLan);
        QTRY_VERIFY(edit->isVisible());
        QCOMPARE(edit->property("text").toString(), "127.0.0.1");
        edit->setProperty("text", "192.168.4.12");
        // An edit made during the entrance transition must survive it.
        QTRY_VERIFY(options->property("opened").toBool());
        QCOMPARE(edit->property("text").toString(), "192.168.4.12");
        click(apply);
        QCOMPARE(page->property("peer").toString(), "192.168.4.12");
        edit->setProperty("text", "127.0.0.1");
        edit->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(page->property("peer").toString(), "127.0.0.1");
        QCOMPARE(mainField->property("text").toString(), "127.0.0.1");
        QVERIFY(find("qualityPreset0"));
        click(find("qualityPreset0"));
        QTRY_VERIFY(find("qualityPreset0")->property("primary").toBool());
        click(changeLan);
        QTRY_COMPARE(network.size(), 2);
        QTRY_VERIFY(!edit->isVisible());
        QTcpServer console;
        QUdpSocket reservation;
        if (!console.listen(QHostAddress::LocalHost, 8000)
            || !reservation.bind(QHostAddress::LocalHost, 8001, QAbstractSocket::DontShareAddress))
            QSKIP("The test ports are in use");
        reservation.close();
        mainField->setProperty("text", "192.168.4.11");
        QVERIFY(QMetaObject::invokeMethod(page, "launchFromHome"));
        QCOMPARE(mainField->property("text").toString(), "127.0.0.1");
        QCOMPARE(page->property("peer").toString(), "127.0.0.1");
        QTRY_VERIFY(console.hasPendingConnections());
        auto *control = console.nextPendingConnection();
        QTRY_VERIFY(control->bytesAvailable() >= 168);
        const auto first = control->read(168);
        QCOMPARE(qFromLittleEndian<quint32>(first.data()+104), 93u);
        QCOMPARE(qFromLittleEndian<quint32>(first.data()+108), 18u * 131072u);
        QCOMPARE(qFromLittleEndian<quint32>(first.data()+120),2u);
        click(settings);
        QTRY_VERIFY(options->property("opened").toBool());
        QTRY_VERIFY(edit->isVisible());
        click(find("qualityPreset2"));
        QByteArray stream;
        auto updateSeen = [&] {
            stream += control->readAll();
            while (stream.size() >= 84) {
                const auto packet = stream.first(84);
                stream.remove(0,84);
                if (qFromLittleEndian<quint32>(packet.data()+12) == 901 &&
                    qFromLittleEndian<quint32>(packet.data()+20) == 58 &&
                    qFromLittleEndian<quint32>(packet.data()+24) == 6u * 131072u) return true;
            }
            return false;
        };
        bool found = false;
        QTRY_VERIFY(found || (found = updateSeen()));
        QVERIFY(!console.hasPendingConnections());
        QVERIFY(QMetaObject::invokeMethod(page, "stopAll"));
    }
    void mirrorSession() {
        QUdpSocket origin;
        QVERIFY(origin.bind(QHostAddress::LocalHost, 0));
        const auto port = origin.localPort();
        origin.close();
        QQmlApplicationEngine engine;
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls.Basic
import Dualink.Viewer
ApplicationWindow {
    width: 900; height: 680; visible: true
    ViewerPage { anchors.fill: parent; objectName: "page" }
}
)");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *root = engine.rootObjects().front();
        auto *page = root->findChild<QQuickItem *>("page");
        auto *monitor = root->findChild<GameMonitor *>();
        QVERIFY(page && monitor);
        monitor->start({{"local","127.0.0.1"}, {"peer","127.0.0.1"}, {"port",port},
                        {"request",false}, {"source",1}, {"monitor",false}});
        QTRY_COMPARE(monitor->link(), int(Listening));
        simulate(origin, port, 0, 0);
        QTRY_VERIFY(page->property("streaming").toBool());
        const auto folder = QUrl::fromLocalFile(tmp.path());
        QVERIFY(monitor->save(folder, true));
        const QString movie = monitor->filename();
        QVERIFY(movie.endsWith(".avi"));
        QVERIFY(page->setProperty("deviceModel", 4));
        QVERIFY(page->setProperty("newModel", true));
        QCOMPARE(monitor->movie(), 1);
        QCOMPARE(monitor->link(), int(Live));
        QVERIFY(QMetaObject::invokeMethod(page, "openSound"));
        auto *source = root->findChild<QQuickItem *>("viewerAudioSource");
        auto *apply = root->findChild<QQuickItem *>("applyAudioSource");
        auto *hint = root->findChild<QQuickItem *>("viewerSoundHint");
        auto *activeSource = root->findChild<QQuickItem *>("viewerCurrentSource");
        QVERIFY(source && apply && hint && activeSource);
        QTRY_VERIFY(source->isVisible());
        QTRY_COMPARE(source->property("currentIndex").toInt(), 1);
        QVERIFY(!activeSource->isVisible());
        const auto wirelessSource = source->property("displayText").toString();
        QVERIFY(!wirelessSource.isEmpty());
        const auto wirelessHint = hint->property("text").toString();
        QVERIFY(!wirelessHint.isEmpty());
        source->setProperty("currentIndex", 0);
        QVERIFY(QMetaObject::invokeMethod(source, "activated", Q_ARG(int, 0)));
        QVERIFY(apply->isVisible() && !apply->isEnabled());
        QVERIFY(activeSource->isVisible());
        const auto currentText = activeSource->property("text").toString();
        QVERIFY2(currentText.contains(wirelessSource), qPrintable(currentText + " / " + wirelessSource));
        QCOMPARE(hint->property("text").toString(), wirelessHint);
        QVERIFY(monitor->save(folder, false));
        QVERIFY(monitor->filename().endsWith(".png"));
        QVERIFY(monitor->save(folder, true));
        QCOMPARE(monitor->filename(), movie);
        QCOMPARE(monitor->movie(), 2);
        QVERIFY(apply->isEnabled());
        QTRY_COMPARE(monitor->link(), int(NoTraffic));
        QTRY_VERIFY(!page->property("streaming").toBool());
        QVERIFY(monitor->ready());
        simulate(origin, port, 0, 1);
        QTRY_VERIFY(page->property("streaming").toBool());
        monitor->stop();
        QVERIFY(hint->property("text").toString() != wirelessHint);
        // A disconnected physical input cannot reuse another device's row.
        QVERIFY(source->setProperty("selection", "00ffdead"));
        monitor->refreshDevices();
        QTRY_COMPARE(source->property("currentIndex").toInt(), -1);
        QSignalSpy refreshed(monitor, &GameMonitor::sourcesChanged);
        QVERIFY(QMetaObject::invokeMethod(page, "openSettings"));
        QCOMPARE(refreshed.count(), 1);
        QTRY_COMPARE(source->property("currentIndex").toInt(), -1);
    }
    void demo() {
        QQmlApplicationEngine engine;
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls.Basic
import Dualink.Viewer
ApplicationWindow {
    width: 900; height: 680; visible: true
    color: 'white'
    ViewerPage { anchors.fill: parent; objectName: 'page' }
}
)");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().front());
        QVERIFY(window);
        auto *page = window->findChild<QQuickItem *>("page");
        auto *monitor = window->findChild<GameMonitor *>();
        QVERIFY(page && monitor);
        QVERIFY(QMetaObject::invokeMethod(page, "startDemo"));
        QTRY_COMPARE_WITH_TIMEOUT(monitor->link(), int(Live), 4500);
        QVERIFY(monitor->ready());
        QTRY_VERIFY(monitor->metrics()["top"].toInt() > 0 && monitor->metrics()["bottom"].toInt() > 0);
        monitor->arm(true);
        QVERIFY(!monitor->armed());
        QTest::qWait(200);
        const auto shot = window->grabWindow();
        QVERIFY(!shot.isNull());
        QVERIFY(shot.save(artifact("viewer.png")));
        QVERIFY(shot.pixelColor(shot.width()/3, shot.height()/2).blue() > 70);
        QVERIFY(monitor->save(QUrl::fromLocalFile(tmp.path()),false));
        QVERIFY(monitor->save(QUrl::fromLocalFile(tmp.path()),true));
        QTest::qWait(1050);
        QVERIFY(monitor->save({},true));
        QCOMPARE(monitor->movie(),2);
        qInfo() << monitor->metrics();
        window->resize(600,480);
        page->setProperty("dark", true);
        page->setProperty("japanese", true);
        window->setColor(QColor("#131923"));
        QTest::qWait(100);
        QVERIFY(window->grabWindow().save(artifact("compact.png")));
        auto *settings = window->findChild<QQuickItem *>("viewerSettings");
        auto *options = window->findChild<QObject *>("viewerOptions");
        auto *layout = window->findChild<QObject *>("viewerLayout");
        QVERIFY(settings && options && layout);
        auto *sound = window->findChild<QQuickItem *>("viewerSound");
        QVERIFY(sound && sound->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, {}, sound->mapToScene(sound->boundingRect().center()).toPoint());
        QTRY_VERIFY(options->property("opened").toBool());
        auto *source = window->findChild<QQuickItem *>("viewerAudioSource");
        auto *play = window->findChild<QQuickItem *>("viewerPlayback");
        QVERIFY(source && source->isVisible() && play && play->isVisible());
        QCOMPARE(source->property("currentIndex").toInt(),1);
        auto *priority=window->findChild<QQuickItem *>("viewerPriority");
        QVERIFY(priority);
        QVERIFY(QMetaObject::invokeMethod(layout,"activated",Q_ARG(int,2)));
        QVERIFY(QMetaObject::invokeMethod(priority,"activated",Q_ARG(int,1)));
        for(int locale:{3,4,5,6,1,2}){
            QVERIFY(page->setProperty("language",locale));
            QTest::qWait(50);
            QCOMPARE(layout->property("currentIndex").toInt(),2);
            QCOMPARE(priority->property("currentIndex").toInt(),1);
        }
        QVERIFY(QMetaObject::invokeMethod(layout,"activated",Q_ARG(int,0)));
        QVERIFY(QMetaObject::invokeMethod(priority,"activated",Q_ARG(int,0)));
        // Explicit Off must survive a translation just as the default does.
        source->setProperty("currentIndex",0);
        QVERIFY(QMetaObject::invokeMethod(source,"activated",Q_ARG(int,0)));
        page->setProperty("language",1);
        monitor->refreshDevices();
        QTest::qWait(50);
        QCOMPARE(source->property("currentIndex").toInt(),0);
        source->setProperty("currentIndex",1);
        QVERIFY(QMetaObject::invokeMethod(source,"activated",Q_ARG(int,1)));
        page->setProperty("language",2);
        monitor->refreshDevices();
        QTRY_COMPARE(source->property("currentIndex").toInt(),1);
        QTRY_VERIFY(play->isEnabled());
        QVERIFY(window->grabWindow().save(artifact("sound.png")));
        QTest::qWait(100);
        const bool wasMuted=options->property("muted").toBool();
        for(int i=0;i<2;++i){
            QTest::mouseClick(window,Qt::LeftButton,{},play->mapToScene({10,play->height()/2}).toPoint());
            QTRY_COMPARE(options->property("muted").toBool(), i == 0 ? !wasMuted : wasMuted);
        }
        QVERIFY(QMetaObject::invokeMethod(options, "close"));
        QTRY_VERIFY(!options->property("visible").toBool());
        QTest::mouseClick(window, Qt::LeftButton, {}, settings->mapToScene(settings->boundingRect().center()).toPoint());
        QTRY_VERIFY(options->property("opened").toBool());
        QVERIFY(window->grabWindow().save(artifact("settings.png")));
        auto *tab = window->findChild<QQuickItem *>("inputTab");
        QVERIFY(tab);
        QTest::mouseClick(window, Qt::LeftButton, {}, tab->mapToScene(tab->boundingRect().center()).toPoint());
        QTRY_VERIFY(tab->property("checked").toBool());
        QTest::qWait(100);
        QVERIFY(window->grabWindow().save(artifact("mapping.png")));
        QVERIFY(QMetaObject::invokeMethod(options, "close"));
        for (int n = 0; n < 5; ++n) {
            layout->setProperty("currentIndex", n);
            options->setProperty("swapped", n % 2);
            options->setProperty("filterMode", n % 3);
            QTest::qWait(40);
            QVERIFY(!window->grabWindow().isNull());
        }
        QVERIFY(QMetaObject::invokeMethod(page, "separate"));
        QTest::qWait(100);
        int shown = 0;
        for (auto *w : QGuiApplication::topLevelWindows()) shown += w->isVisible();
        QVERIFY(shown >= 3);
        QVERIFY(QMetaObject::invokeMethod(page, "showDevice"));
        QCOMPARE(layout->property("currentIndex").toInt(), 5);
        QTRY_VERIFY(page->findChild<QQuickItem *>("viewerDevice"));
        QVERIFY(QMetaObject::invokeMethod(page, "deviceOnly"));
        auto *detached = page->findChild<QQuickWindow *>("deviceOnlyWindow");
        QVERIFY(detached);
        QTRY_VERIFY(detached->isVisible());
        QVERIFY(!window->isVisible());
        QCOMPARE(detached->color().alpha(), 0);
        QVERIFY(detached->flags().testFlag(Qt::FramelessWindowHint));
        QCOMPARE(detached->transientParent(), nullptr);
        QTest::qWait(300);
        // A move still queued when the window moved can have stale local coordinates.
        // Applying the same global pointer position twice must not move it twice.
        if (QGuiApplication::platformName() == "offscreen") {
            const QPoint start = detached->position();
            const QPoint press(110, 120);
            const QPoint delta(35, 18);
            const QPoint target = detached->mapToGlobal(press) + delta;
            QTest::mousePress(detached, Qt::RightButton, {}, press);
            for (int i = 0; i < 2; ++i) {
                QMouseEvent move(QEvent::MouseMove, press + delta + QPoint(i, 0), target,
                                 Qt::NoButton, Qt::RightButton, Qt::NoModifier);
                QCoreApplication::sendEvent(detached, &move);
                QTRY_COMPARE(detached->position(), start + delta);
            }
            QTest::mouseRelease(detached, Qt::RightButton, {}, press);
            detached->setPosition(start);
        }
        if (qEnvironmentVariableIsSet("DUALINK_VIEWER_TEST_OUTPUT")) {
            QTRY_VERIFY_WITH_TIMEOUT(page->property("deviceReady").toBool(), 15000);
            QTest::qWait(200);
            const auto transparent = detached->grabWindow();
            QVERIFY(transparent.save(artifact("device.png")));
            QVERIFY(transparent.hasAlphaChannel());
            QCOMPARE(transparent.pixelColor(0,0).alpha(), 0);
            auto *device = detached->findChild<QQuickItem *>("viewerDevice");
            QVERIFY(device);
            const double initial = device->property("yaw").toReal();
            const QPoint location = detached->position();
            const auto work = detached->screen()->availableGeometry();
            QTest::mousePress(detached, Qt::RightButton, {}, {125,145});
            const QPoint dest(detached->x() > work.center().x() - detached->width()/2 ? 65 : 198, 163);
            QTest::mouseMove(detached, dest, 40);
            QTest::mouseRelease(detached, Qt::RightButton, {}, dest);
            QVERIFY(detached->isVisible());
            QTRY_VERIFY(detached->position() != location);
            QCOMPARE(initial, device->property("yaw").toReal());
            QTest::mousePress(detached, Qt::LeftButton, {}, {125,145});
            QTest::mouseMove(detached, {198,163}, 40);
            QTest::mouseRelease(detached, Qt::LeftButton, {}, {198,163});
            QVERIFY(std::abs(initial - device->property("yaw").toReal()) > 10);
            const int before = detached->width();
            const auto cursor = detached->mapToGlobal(QPoint(125,145));
            QTest::wheelEvent(detached, {125,145}, {0,-120});
            QTRY_VERIFY(detached->width() < before);
            const QPoint position = detached->mapFromGlobal(cursor);
            QVERIFY(std::abs(position.x() * before / double(detached->width()) - 125.) < 2.);
            const int smaller = detached->width();
            QTest::wheelEvent(detached, position, {0,120}, {}, Qt::ControlModifier);
            QTRY_VERIFY(detached->width() > smaller);
            QCOMPARE(device->property("zoom").toReal(), 1.);
            QTest::wheelEvent(detached, position, {0,4800});
            QTRY_VERIFY(detached->width() >= before);
            QVERIFY(work.contains(detached->geometry()));
            QCOMPARE(device->property("zoom").toReal(), 1.);
        }
        if (detached->isActive()) QTest::keyClick(detached, Qt::Key_Escape);
        else QVERIFY(QMetaObject::invokeMethod(page, "restoreViewer"));
        QTRY_VERIFY(window->isVisible());
        QVERIFY(!detached->isVisible());
        QVERIFY(!monitor->armed());
        if (QGuiApplication::platformName() != "offscreen") {
            for (const auto key : {Qt::Key_F11, Qt::Key_Escape, Qt::Key_unknown}) {
                QVERIFY(QMetaObject::invokeMethod(page, "full"));
                auto *output = page->findChild<QQuickWindow *>("fullViewer");
                QVERIFY(output);
                QTRY_VERIFY(output->isActive() && output->isVisible());
                if (key == Qt::Key_unknown) {
                    auto *exit = output->findChild<QQuickItem *>("returnViewer");
                    QVERIFY(exit);
                    QTest::mouseMove(output, {output->width() - 60, 23});
                    QTRY_VERIFY(exit->isVisible());
                    QTest::mouseClick(output, Qt::LeftButton, {}, exit->mapToScene(exit->boundingRect().center()).toPoint());
                } else QTest::keyClick(output, key);
                QTRY_VERIFY(!output->isVisible());
                QVERIFY(window->isVisible());
            }
            QVERIFY(QMetaObject::invokeMethod(page, "deviceOnly"));
            QTRY_VERIFY(detached->isActive());
            QTest::keyClick(detached, Qt::Key_F11);
            QTRY_VERIFY(window->isVisible());
            QVERIFY(!detached->isVisible());
        }
        QVERIFY(QMetaObject::invokeMethod(page, "deviceOnly"));
        QTRY_VERIFY(detached->isVisible());
        detached->close();
        QTRY_VERIFY(window->isVisible());
        QVERIFY(!detached->isVisible());
        QVERIFY(QMetaObject::invokeMethod(page, "deviceOnly"));
        QTRY_VERIFY(detached->isVisible());
        QTRY_VERIFY(detached->findChild<QQuickItem *>("viewerDevice"));
        QTest::qWait(60);
        QTest::mouseClick(detached, Qt::RightButton, {}, {148,196});
        QTRY_VERIFY(window->isVisible());
        QVERIFY(!detached->isVisible());
        auto *hide = window->findChild<QQuickItem *>("onlyConsole");
        auto *clean = detached->findChild<QQuickItem *>("cleanStage");
        QVERIFY(hide && clean);
        for (int mode=0;mode<5;++mode) {
            layout->setProperty("currentIndex",mode);
            options->setProperty("swapped",mode%2==0);
            options->setProperty("filterMode",mode%3);
            QTest::qWait(65);
            QVERIFY(hide->isVisible());
            QTest::mouseClick(window,Qt::LeftButton,{},hide->mapToScene(hide->boundingRect().center()).toPoint());
            QTRY_VERIFY(detached->isVisible());
            QVERIFY(!window->isVisible());
            QCOMPARE(clean->property("layoutMode").toInt(),mode);
            QCOMPARE(clean->property("swapped").toBool(),mode%2==0);
            QCOMPARE(clean->property("filterMode").toInt(),mode%3);
            const auto ratio=clean->property("contentRatio").toDouble();
            QVERIFY(qAbs(detached->width()-ratio*detached->height())<3);
            auto *first=clean->findChild<QQuickItem *>("primarySurface");
            auto *second=clean->findChild<QQuickItem *>("secondarySurface");
            QVERIFY(first && first->isVisible() && second);
            QCOMPARE(second->isVisible(),mode<3);
            QCOMPARE(first->property("panel").toInt(),mode<3?int(mode%2==0):mode-3);
            QTest::qWait(80);
            const auto image=detached->grabWindow();
            QVERIFY(!image.isNull());
            if(qEnvironmentVariableIsSet("DUALINK_VIEWER_TEST_OUTPUT"))
                QVERIFY(image.save(artifact(QString("clean-%1.png").arg(mode))));
            if(mode%2==0)QTest::mouseClick(detached,Qt::RightButton,{}, {110,95});
            else detached->close();
            QTRY_VERIFY(window->isVisible()&&!detached->isVisible());
            QCOMPARE(layout->property("currentIndex").toInt(),mode);
            QVERIFY(!monitor->armed());
        }
        layout->setProperty("currentIndex", 0);
        QVERIFY(QMetaObject::invokeMethod(page, "stopAll"));
        for (int i = 0; i < 4; ++i) {
            monitor->stop();
            QVERIFY(!monitor->ready());
            QVERIFY(QMetaObject::invokeMethod(page, "startDemo"));
            QTRY_COMPARE(monitor->link(), int(Live));
        }
        monitor->stop();
    }
    void deviceInput() {
        if (QGuiApplication::platformName() == "offscreen")
            QSKIP("Requires a window manager for active-window input");
        QUdpSocket receiver, origin;
        if (!receiver.bind(QHostAddress::LocalHost, 4950, QAbstractSocket::DontShareAddress))
            QSKIP("The test input port is in use");
        QVERIFY(origin.bind(QHostAddress::LocalHost, 0));
        const quint16 port = origin.localPort();
        origin.close();
        QQmlApplicationEngine engine;
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls.Basic
import Dualink.Viewer
ApplicationWindow {
    width: 880; height: 720; visible: true
    ViewerPage { anchors.fill: parent; objectName: 'page'; deviceModel: 4; newModel: true }
}
)");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *host = qobject_cast<QQuickWindow *>(engine.rootObjects().front());
        auto *page = host->findChild<QQuickItem *>("page");
        auto *monitor = host->findChild<GameMonitor *>();
        QVERIFY(page && monitor);
        monitor->resetBindings();
        monitor->start({{"local","127.0.0.1"},{"peer","127.0.0.1"},{"modern",true},
                        {"port",port},{"request",false},{"source",0}});
        int tick = 0;
        QTimer feed;
        connect(&feed, &QTimer::timeout, &feed, [&] {
            simulate(origin, port, 0, tick);
            simulate(origin, port, 1, tick++);
        });
        feed.start(65);
        QTRY_COMPARE(monitor->link(), int(Live));
        QVERIFY(QMetaObject::invokeMethod(page, "deviceOnly"));
        auto *detached = page->findChild<QQuickWindow *>("deviceOnlyWindow");
        QVERIFY(detached);
        QTRY_VERIFY_WITH_TIMEOUT(page->property("deviceReady").toBool(), 15000);
        QTRY_VERIFY(detached->isActive());
        auto *mesh = detached->findChild<QQuickItem *>("viewerDevice");
        QVERIFY(mesh);
        QTest::qWait(300);
        const auto hits = mesh->property("hits").toList();
        QPoint click;
        for (const auto &value : hits) {
            const auto h = value.toMap();
            if (h.value("id").toInt() == 0) {
                click = mesh->mapToScene(QPointF(h.value("x").toReal() * mesh->width(),
                                                h.value("y").toReal() * mesh->height())).toPoint();
                break;
            }
        }
        QVERIFY(!click.isNull());
        QTest::keyClick(detached, Qt::Key_F8);
        QTRY_VERIFY(monitor->armed());
        QTest::mousePress(detached, Qt::LeftButton, {}, click);
        QTest::keyPress(detached, Qt::Key_Z);
        QTRY_COMPARE(monitor->buttons() & 3, 3);
        auto latest = [&] {
            QByteArray last;
            while (receiver.hasPendingDatagrams()) last = receiver.receiveDatagram().data();
            return last;
        };
        auto both = latest();
        QCOMPARE(both.size(), 20);
        QCOMPARE(both.at(0) & 3, 0);
        QTest::mouseRelease(detached, Qt::LeftButton, {}, click);
        QTest::keyRelease(detached, Qt::Key_Z);
        QTRY_COMPARE(monitor->buttons() & 3, 0);
        auto *shell = mesh->findChild<ShellItem *>();
        QVERIFY(shell);
        const QPoint track(detached->width() / 2, detached->height() * 7 / 10);
        QCOMPARE(shell->hitAt(track.x(), track.y()), 24);
        QTest::mousePress(detached, Qt::LeftButton, {}, track);
        QTest::qWait(45);
        auto point1 = latest();
        QCOMPARE(point1.size(), 20);
        QCOMPARE(point1.at(7), char(1));
        QTest::mouseMove(detached, track + QPoint(35, 8), 30);
        QTest::qWait(45);
        auto point2 = latest();
        QCOMPARE(point2.size(), 20);
        QVERIFY(point2.mid(4, 3) != point1.mid(4, 3));
        QTest::mouseRelease(detached, Qt::LeftButton, {}, track + QPoint(35, 8));
        QTest::keyPress(detached, Qt::Key_X);
        QTRY_VERIFY(monitor->buttons() & 1);
        QTest::keyClick(detached, Qt::Key_Escape);
        QTRY_VERIFY(host->isVisible());
        QTRY_VERIFY(!monitor->armed());
        QTest::qWait(80);
        QCOMPARE(latest(), controls({}, true));
        QTest::keyRelease(host, Qt::Key_X);
        for (const auto key : {Qt::Key_Escape, Qt::Key_F11}) {
            QVERIFY(QMetaObject::invokeMethod(page, "full"));
            auto *output = page->findChild<QQuickWindow *>("fullViewer");
            QVERIFY(output);
            QTRY_VERIFY(output->isActive() && output->isVisible());
            QTest::qWait(150);
            QTest::keyClick(output, Qt::Key_F8);
            QTRY_VERIFY(monitor->armed());
            QTest::keyPress(output, Qt::Key_X);
            QTRY_VERIFY(monitor->buttons() & 1);
            QTest::keyClick(output,key);
            QTRY_VERIFY(!output->isVisible());
            QVERIFY(!monitor->armed());
            QTest::keyRelease(host, Qt::Key_X);
            QTest::qWait(80);
            QCOMPARE(latest(), controls({}, true));
        }
        monitor->stop();
    }
};

QTEST_MAIN(ViewerTests)
#include "tests.moc"
