#pragma once
#include "input.hpp"
#include "video.hpp"
#include "transfer.hpp"
#include <QTcpServer>
#include <QUdpSocket>
#include <QTimer>
#include <QPointer>
namespace dl {
class Host : public QObject {
    Q_OBJECT
public:
    explicit Host(Mailbox *box):mailbox(box){}
    void init();
    void cursor(QPointF pos){cfg["pos"]=pos;}
    void configure(QVariantMap options);
    void command(const QString &op,const QString &arg={});
    void stop();
    void tick();
signals:
    void report(QVariantMap data);
    void keyChanged(QByteArray key);
    void profile(int index);
    void emergency();
    void gameRequested(QString peer);
private:
    void accept();
    void handle(Message m);
    void negotiate();
    void approve();
    void disconnectPeer(QString reason);
    void stats();
    void sendFrame();
    void streamAudio();
    void labels();
    QTcpServer *server=nullptr;
    QUdpSocket *udp=nullptr;
    QPointer<QTcpSocket> socket;
    std::unique_ptr<Transport> tls;
    QElapsedTimer clock;
    Keys keys;
    QVariantMap cfg;
    Input input;
    Transfer transfer;
    Mailbox *mailbox;
    Loopback loopback;
    Encoder encoder;
    QString state="idle",detail,device,ip,system;
    qint64 now=0,expires=0,connected=0,lastRx=0,lastTx=0,lastStats=0,lastDiscovery=-2000,lastFrame=0,lastReport=0,lastAudio=0;
    int failures=0,flags=0,battery=255,codec=0,quality=60,outstanding=0,frames=0,fps=0,rtt=-1,skips=0;
    double encodeMs=0;
    bool active=false,pending=false,wantsVideo=true,forceJpeg=false,sound=false;
    int lid=-1;
    qint64 bytes=0,kbps=0,lastTune=0;
};
}
