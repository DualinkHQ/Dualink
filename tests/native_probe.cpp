#include <QGuiApplication>
#include <QQuickWindow>
#include <QAudioSink>
#include <QMediaDevices>
#include <QWindowCapture>
#include <QScreenCapture>
#include <QCapturableWindow>
#include <QMediaCaptureSession>
#include <QVideoSink>
#include <QTest>
#include <QTimer>
#include <QFile>
#include <QTemporaryDir>
#include "session/input.hpp"
#include "session/video.hpp"
#include "protocol/wire.hpp"
#ifdef Q_OS_WIN
#include <windows.h>
#endif

// Interactive, opt-in smoke test. There is no frame, audio or keystroke log.
class Target : public QQuickWindow {
public:
    int downs=0,ups=0,drags=0,scrolls=0;
    bool left=false,letter=false,kana=false;
    void keyPressEvent(QKeyEvent *e) override{
        ++downs;
        letter|=e->key()==Qt::Key_A;
        kana|=e->text()==QStringLiteral("あ");
    }
    void keyReleaseEvent(QKeyEvent *) override{++ups;}
    void mousePressEvent(QMouseEvent *e) override {left=e->button()==Qt::LeftButton;}
    void mouseReleaseEvent(QMouseEvent *) override {left=false;}
    void mouseMoveEvent(QMouseEvent *) override {if(left)++drags;}
    void wheelEvent(QWheelEvent *) override {++scrolls;}
};
class Probe : public QObject {
    Q_OBJECT
    Target w;
    QMediaCaptureSession session;
    QVideoSink sink;
    QScreenCapture screen;
    QWindowCapture win;
    int frames=0;
    QSize size;
    QImage cropped;
private slots:
    void initTestCase(){
        w.setTitle("Dualink local test surface");
        w.setFlags(Qt::Window|Qt::WindowStaysOnTopHint);
        w.resize(520,320);w.setColor(QColor("#3168ed"));w.showNormal();w.raise();w.requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(&w,8000));
        session.setVideoSink(&sink);
        connect(&sink,&QVideoSink::videoFrameChanged,this,[this](const QVideoFrame &frame){
            size=frame.size();
            if(win.isActive())cropped=dl::Encoder::compose(frame.toImage(),{{"zoom",2.0}},QPointF(-1,-1));
            ++frames;
        });
    }
    void screenFrames(){
        session.setScreenCapture(&screen);screen.setScreen(w.screen());screen.start();
        w.setColor(Qt::green);QTest::qWait(500);w.setColor(Qt::red);
        QTRY_VERIFY_WITH_TIMEOUT(frames>=2,8000);
        QVERIFY(size.isValid());qInfo()<<"Screen size"<<size;
        screen.stop();session.setScreenCapture(nullptr);
    }
    void windowFrames(){
        screen.stop();session.setScreenCapture(nullptr);
        bool found=false;
        for(const auto &s:QWindowCapture::capturableWindows()){
            if(s.description()==w.title()){win.setWindow(s);found=true;break;}
        }
        QVERIFY(found);
        session.setWindowCapture(&win);win.start();
        QTimer redraw;
        connect(&redraw,&QTimer::timeout,&w,[this]{w.update();});
        redraw.start(60);w.setColor(Qt::green);
        QTRY_VERIFY_WITH_TIMEOUT(!cropped.isNull()&&cropped.pixelColor(200,120).green()>150,8000);
        w.setColor(Qt::red);
        QTRY_VERIFY_WITH_TIMEOUT(cropped.pixelColor(200,120).red()>150,8000);
        qInfo()<<"Window size"<<size<<"cropped"<<cropped.size();
        win.stop();session.setWindowCapture(nullptr);
    }
    void input(){
#ifdef Q_OS_WIN
        w.raise();w.requestActivate();
        SetForegroundWindow(reinterpret_cast<HWND>(w.winId()));
        QTRY_VERIFY_WITH_TIMEOUT(w.isActive(),2000);
        auto target=reinterpret_cast<HWND>(w.winId());
        auto here=[&]{return GetForegroundWindow()==target;};
        auto center=w.mapToGlobal(QPoint(260,160));auto old=QCursor::pos();QCursor::setPos(center);
        struct CursorRestore { QPoint pos; ~CursorRestore(){ QCursor::setPos(pos); } } restore{old};
        QTest::qWait(100);
        dl::Input input;
        input.cfg={{"focus","native_probe.exe"},{"input",true},{"key0","A"}};
        auto underCursor=[&]{POINT pt{};GetCursorPos(&pt);return WindowFromPoint(pt)==target;};
        if(!here()&&underCursor()){
            dl::Native::key("Mouse1",true);dl::Native::key("Mouse1",false);
        }
        QTRY_VERIFY_WITH_TIMEOUT(here(),3000);
        QVERIFY(input.permitted());
        QByteArray b(24,0);b[3]=1;
        input.frame(b,false,1);QTest::qWait(100);
        input.release();QTest::qWait(100);
        QVERIFY(w.letter&&w.ups>=1);
        QVERIFY(here());input.text(QStringLiteral("あ"));QTest::qWait(120);
        QVERIFY(here()&&underCursor());
        b[3]=0;b[22]=1;b[17]=10;
        input.frame(b,false,200);QTest::qWait(80);
        b[21]=1;
        if(here())input.frame(b,false,280);
        QTest::qWait(80);
        input.release();QTest::qWait(80);
        if(here())QCursor::setPos(old);
        qInfo()<<"A, Unicode, drag, release, wheel"<<w.letter<<w.kana<<w.drags<<!w.left<<w.scrolls;
        QVERIFY(w.kana&&w.drags>0&&!w.left&&w.scrolls>0);
#endif
    }
    void loopback(){
        dl::Loopback audio;
        QVERIFY(audio.start(0));
        auto dev=QMediaDevices::defaultAudioOutput();
        QVERIFY(!dev.isNull());
        QAudioSink silence(dev,dev.preferredFormat());
        auto output=silence.start();QVERIFY(output);
        int received=0;
        for(int i=0;i<25;++i){
            output->write(QByteArray(silence.bytesFree(),0));
            QTest::qWait(20);received+=audio.read().size();
        }
        silence.stop();audio.stop();qInfo()<<"PCM bytes from silent stream"<<received;
        QVERIFY(received>0);
    }
};
QTEST_MAIN(Probe)
#include "native_probe.moc"
