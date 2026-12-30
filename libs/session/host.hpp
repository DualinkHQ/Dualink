#pragma once
#include "input.hpp"
#include "video.hpp"
#include "transfer.hpp"
#include <QTcpServer>
#include <QUdpSocket>
#include <QTimer>
#include <QPointer>
#include <deque>
namespace dl {
// At most two independent pictures are in flight. A decoded frame implies
// that all older ones have either been decoded or discarded by Link::deliver.
struct VideoWindow {
    std::deque<qint64> sent;
    qint64 due=0;
    int rate=0,turnaround=-1;
    bool ready(qint64 now,int target) const {
        return sent.size()<2 && (target!=rate || now*target>=due);
    }
    void push(qint64 now,int target) {
        sent.push_back(now);
        // Deadlines in 1/target milliseconds. Preserve fractional periods
        // across timer ticks but never send a burst after a long hold.
        const auto current=now*target;
        if(rate!=target || current-due>=500)due=current;
        rate=target;
        due+=1000;
    }
    int acknowledge(quint32 stamp,qint64 now) {
        for(int i=0;i<int(sent.size());++i){
            if(quint32(sent[i])!=stamp)continue;
            const int ms=int(now-sent[i]);
            turnaround=turnaround<0?ms:(3*turnaround+ms+2)/4;
            sent.erase(sent.begin(),sent.begin()+i+1);
            return i;
        }
        return -1;
    }
};
class Host : public QObject {
    Q_OBJECT
public:
    explicit Host(Mailbox *box,bool (*stopPressed)()=Native::emergency)
        :mailbox(box),stopPressed(stopPressed){}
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
    void viewRequested(int command);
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
    void resetPacing();
    void streamAudio();
    void labels();
    void sendViewState();
    QTcpServer *server=nullptr;
    QTimer *timer=nullptr;
    QUdpSocket *udp=nullptr;
    QPointer<QTcpSocket> socket;
    std::unique_ptr<Transport> tls;
    QElapsedTimer clock;
    Keys keys;
    QVariantMap cfg;
    Input input;
    Transfer transfer;
    Mailbox *mailbox;
    bool (*stopPressed)();
    Loopback loopback;
    Encoder encoder;
    QString state="idle",detail,device,ip,system;
    qint64 now=0,expires=0,connected=0,lastRx=0,lastTx=0,lastStats=0,lastDiscovery=-2000,lastReport=0,lastAudio=0;
    VideoWindow video;
    int failures=0,flags=0,battery=255,codec=0,quality=60,frames=0,fps=0,rtt=-1,skips=0;
    int decoded=0,decodedFps=0,target=20,meanBytes=0,tuneCount=0,omitted=0;
    bool fast=false,reduceDetail=false;
    double encodeMs=0;
    bool active=false,pending=false,wantsVideo=true,forceJpeg=false,sound=false;
    bool watchViewer=false;
    int lid=-1;
    qint64 bytes=0,kbps=0,lastTune=0;
    qint64 lastSound=-1;
};
}
