#include "host.hpp"
#include <QtEndian>
#include <QRandomGenerator>
#include <QHostInfo>
#include <QNetworkInterface>
#include <QGuiApplication>
#include <QScreen>
#include <QCursor>
#include <QDateTime>
namespace dl {
void Host::init(){
    clock.start();
    server=new QTcpServer(this);
    server->setMaxPendingConnections(3);
    udp=new QUdpSocket(this);
    connect(server,&QTcpServer::newConnection,this,&Host::accept);
    timer=new QTimer(this);
    timer->setTimerType(Qt::PreciseTimer);
    connect(timer,&QTimer::timeout,this,&Host::tick);
    timer->start(6);
}
void Host::configure(QVariantMap options){
    auto changed=[&](const char *key){return options.value(key)!=cfg.value(key);};
    if(changed("local")&&server&&server->isListening())stop();
    if(changed("share")){
        if(active&&transfer.busy())transfer.command(*tls,"cancel","");
        transfer.setRoot(options["share"].toString(),active);
        if(active&&transfer.available())transfer.command(*tls,"list","");
    }
    bool restart=changed("video")||changed("audio")||changed("avc")||changed("output");
    bool pacing=changed("lowLatency")||changed("fps")||changed("quality")||changed("auto");
    bool refreshLabels=false;
    for(int i=0;i<12;++i){
        auto n=QString::number(i);
        for(QString stem:{"label","icon"}){
            if(cfg.value(stem+n)!=options.value(stem+n))refreshLabels=true;
        }
    }
    if(input.cfg!=options)input.release();
    options["pos"]=changed("source") ? QPointF(-1,-1) : cfg.value("pos",QPointF(-1,-1)).toPointF();
    cfg=std::move(options);input.cfg=cfg;
    if(pacing)resetPacing();
    if(active){if(restart)negotiate();if(refreshLabels)labels();sendViewState();}
}
void Host::command(const QString &op,const QString &arg){
    if(op=="stop"){stop();return;}
    if(op=="forget"){stop();keys={};emit keyChanged({});return;}
    if(op=="restore"){keys.saved=QByteArray::fromBase64(arg.toLatin1());return;}
    if(op=="retrySave"){
        if(keys.saved.size()==32)emit keyChanged(keys.saved);
        return;
    }
    if(op=="watchViewer"){watchViewer=arg=="on";return;}
    if(op=="pair"||op=="listen"){
        stop();now=clock.elapsed();failures=0;
        const QHostAddress local(cfg.value("local").toString());
        bool found=false;
        for(auto &a:QNetworkInterface::allAddresses())if(local==a)found=true;
        if(!found||local.protocol()!=QAbstractSocket::IPv4Protocol||!server->listen(local,Port)){
            state="error";detail="Bind";return;
        }
        if(op=="pair"){
            keys.temporary=QByteArray::number(QRandomGenerator::system()->bounded(10000)).rightJustified(4,'0');
            expires=now+180000;
        }else if(keys.saved.size()!=32){stop();state="error";detail="Pair";return;}
        state="listening";detail.clear();lastDiscovery=-2000;
        return;
    }
    if(op=="yes"&&pending&&now<expires)approve();
    if(op=="no")disconnectPeer("Denied");
    if(op=="center")input.calibrate=true;
    if(active&&(op=="push"||op=="pull"||op=="list"||op=="cancel"))
        transfer.command(*tls,op,arg);
}
void Host::stop(){
    if(server)server->close();
    disconnectPeer({});
    keys.temporary.clear();expires=0;state="idle";
}
void Host::disconnectPeer(QString reason){
    if(tls){tls->close();tls.reset();}
    if(socket){socket->disconnectFromHost();socket->deleteLater();socket=nullptr;}
    input.release();transfer.reset();
    loopback.stop();encoder.reset();mailbox->clear();
    active=pending=forceJpeg=sound=false;wantsVideo=true;lid=-1;
    codec=flags=fps=frames=skips=decoded=decodedFps=0;device.clear();ip.clear();battery=255;rtt=-1;
    video={};resetPacing();
    bytes=kbps=0;encodeMs=0;
    state=server&&server->isListening()?"listening":"idle";detail=reason;
}
void Host::accept(){
    while(auto s=server->nextPendingConnection()){
        if(tls||!server->isListening()||(!s->peerAddress().isLoopback()&&!s->peerAddress().isPrivateUse())){
            s->abort();s->deleteLater();continue;
        }
        socket=s;
        socket->setParent(this);
        tls=std::make_unique<Transport>(*s,keys);
        connected=lastRx=clock.elapsed();
        ip=s->peerAddress().toString();state="authenticating";detail.clear();
    }
}
void Host::approve(){
    pending=false;
    QByteArray key;
    if(tls->isPairing()){
        if(keys.temporary.isEmpty()||now>=expires){disconnectPeer("Expired");return;}
        key=randomKey(32);
    }
    if(!tls->send(Type::Welcome,key)){disconnectPeer("TLS");return;}
    if(!key.isEmpty()){
        keys.saved=key;keys.temporary.clear();expires=0;emit keyChanged(key);
    }
    state="connected";active=true;lastRx=lastStats=lastTx=now;failures=0;
    if(flags&ClockCapability)tls->send(Type::Clock,number(quint32(QDateTime::currentSecsSinceEpoch())));
    negotiate();labels();sendViewState();
    if(!cfg["share"].toString().isEmpty())transfer.command(*tls,"list","");
}
void Host::sendViewState(){
    if (!(flags & ViewCapability)) return;
    const int count=qBound(0,cfg["screenCount"].toInt(),255);
    const int index=cfg["source"].toInt();
    QByteArray state(6,0);
    state[0]=char(index>=0 && index<count ? index+1 : 0);
    state[1]=char(count);
    state[2]=char(qBound(10,qRound(cfg["zoom"].toDouble()*10),80));
    state[3]=char((cfg["follow"].toBool()?1:0) | (cfg["fillScreen"].toBool()?2:0)
                  | (cfg["switchScreens"].toBool() && !cfg["region"].toBool() && codec && state[0] && count>1 ? 4:0));
    state[4]=char(qBound(0,cfg["panX"].toInt(),100));
    state[5]=char(qBound(0,cfg["panY"].toInt(),100));
    tls->send(Type::ViewState,state);
}
void Host::labels(){
    const QStringList symbols={"","♪ ","◆ ","▶ ","→ ","★ "};
    for(int i=0;i<12;++i){
        auto k=QString::number(i);
        QString label=cfg["label"+k].toString().left(14);
        if(!label.isEmpty())label.prepend(symbols.value(cfg["icon"+k].toInt()));
        tls->send(Type::Label,QByteArray(1,char(i))+label.toUtf8());
    }
}
void Host::negotiate(){
    encoder.reset();mailbox->clear();video={};
    codec=wantsVideo&&cfg["video"].toBool()?(!forceJpeg&&(flags&3)==3&&cfg["avc"].toBool()?2:1):0;
    resetPacing();
    frames=fps=decoded=decodedFps=0;
    bytes=kbps=0;lastStats=now;
    sound=false;lastSound=-1;loopback.stop();
    if(detail=="Audio")detail.clear();
    if(codec&&(flags&4)&&cfg["audio"].toBool()){
        sound=loopback.start(cfg["output"].toInt());
        if(!sound)detail="Audio";
    }
    QByteArray settings(12,0);settings[0]=char(codec);settings[1]=char(sound);
    auto p=reinterpret_cast<Byte*>(settings.data());
    for(int i:{2,6}){put16(p+i,400);put16(p+i+2,240);}
    put16(p+10,64);tls->send(Type::Settings,settings);
}
void Host::handle(Message m){
    auto &b=m.body;
    if(!active){
        if(!pending&&m.type==Type::Hello){
            flags=uchar(b[0]);battery=uchar(b[1]);
            device=QString::fromUtf8(b.mid(2)).simplified().left(40);
            if(tls->isPairing()){pending=true;state="confirm";}
            else approve();
        }else if(pending&&m.type==Type::Ping)tls->send(Type::Pong,b);
        else tls->fail();
        return;
    }
    if(int(m.type)>=int(Type::List)){transfer.receive(*tls,m);return;}
    switch(m.type){
    case Type::Input:input.frame(b,flags&1,now);break;
    case Type::Text:input.text(QString::fromUtf8(b));break;
    case Type::Release:input.release();break;
    case Type::Profile:if(uchar(b[0])<3&&input.permitted())emit profile(int(b[0]));break;
    case Type::Action:
        if(uchar(b[0])<12&&input.permitted()){
            auto id=QString::number(uchar(b[0]));
            if(cfg["kind"+id].toInt()==3)emit profile(qBound(0,cfg["value"+id].toInt()-1,2));
            else input.action(uchar(b[0]));
        }
        break;
    case Type::Mode:wantsVideo=b[0]==1;input.release();negotiate();sendViewState();break;
    case Type::View:
        if ((flags&ViewCapability) && uchar(b[0])<=Byte(ViewCommand::Next))
            emit viewRequested(uchar(b[0]));
        break;
    case Type::Game: {
        const auto source=ip;
        stop();
        stats();
        emit gameRequested(source);
        break;
    }
    case Type::Lid:
        if(uchar(b[0])>3){tls->fail();break;}
        lid=uchar(b[0]);
        if(lid==1||lid==2)input.release();
        break;
    case Type::Ping:tls->send(Type::Pong,b);break;
    case Type::Pong:rtt=int(quint32(now)-unpack(b));break;
    case Type::Ack:{
        const int skipped=video.acknowledge(unpack(b),now);
        if(skipped>=0){++decoded;omitted+=skipped;skips+=skipped;}
        break;
    }
    case Type::Fallback:forceJpeg=true;negotiate();break;
    case Type::Bye:tls->fail();break;
    default:tls->fail();
    }
}
void Host::resetPacing(){
    fast=cfg.value("lowLatency").toBool();
    target=fast?60:qBound(1,cfg.value("fps",20).toInt(),60);
    quality=fast?45:qBound(20,cfg.value("quality",62).toInt(),90);
    video.rate=0;
    reduceDetail=false;
    meanBytes=tuneCount=omitted=0;
    lastTune=now;
    const int interval=codec && target>30 ? 2 : 6;
    if(timer&&timer->interval()!=interval)timer->setInterval(interval);
}
void Host::sendFrame(){
    if(!video.sent.empty() && now-video.sent.back()>500){
        if(codec==2){forceJpeg=true;negotiate();return;}
        skips+=int(video.sent.size());video={};
    }
    if(!video.ready(now,target)||tls->backlog()>(fast?8192:32768))return;
    auto frame=mailbox->take();
    if(!frame.isValid())return;
    QElapsedTimer cost;cost.start();
    auto image=Encoder::compose(frame.toImage(),cfg,cfg["pos"].toPointF(),reduceDetail);
    if(image.isNull()){detail="Crop";return;}
    auto data=encoder.encode(image,codec==2,quality);
    encodeMs=cost.nsecsElapsed()/1000000.;
    if(data.isEmpty()||data.size()>65532){
        if(codec==2){forceJpeg=true;negotiate();}
        else {++skips;if(fast||cfg["auto"].toBool())quality=qMax(20,quality-5);}
        return;
    }
    if(tls->send(codec==2?Type::H264:Type::Jpeg,number(quint32(now))+data)){
        video.push(now,target);
        ++frames;bytes+=data.size();
        if(fast){
            // Adapt to actual decode feedback, never to a static desktop
            // producing fewer captures than the requested rate.
            meanBytes=meanBytes?(meanBytes*3+int(data.size()))/4:int(data.size());
            ++tuneCount;
            if(now-lastTune>=350 && tuneCount>=4){
                // When slow delivery persists at low quality, filter fine
                // detail before compression. Keep the wire size and pointer.
                if(video.turnaround>42 && meanBytes>8*1024 && quality<=33)
                    reduceDetail=true;
                else if(video.turnaround>=0 && video.turnaround<28 && quality>=37)
                    reduceDetail=false;
                if(video.turnaround>35||omitted>1||(meanBytes>14*1024&&video.turnaround>30))
                    quality=qMax(20,quality-6);
                else if(video.turnaround>=0&&video.turnaround<28&&!omitted&&meanBytes<13*1024)
                    quality=qMin(60,quality+2);
                lastTune=now;tuneCount=omitted=0;
            }
        }
    }
}
void Host::streamAudio(){
    if(!sound||now-lastAudio<18)return;
    lastAudio=now;
    auto pcm=loopback.read();
    if(pcm.isEmpty()||tls->backlog()>49152)return;
    const int scale=qBound(0,cfg.value("volume",80).toInt(),100);
    bool signal=false;
    for(int i=0;i+1<pcm.size();i+=2){
        auto s=qFromLittleEndian<qint16>(pcm.constData()+i);
        const auto sample=qint16(s*scale/100);
        if(qAbs(int(sample))>4)signal=true;
        qToLittleEndian<qint16>(sample,pcm.data()+i);
    }
    if(tls->send(Type::Audio,number(quint32(now))+pcm)){
        bytes+=pcm.size();
        if(signal)lastSound=now;
    }
}
void Host::tick(){
    now=clock.elapsed();
    if((server->isListening() || watchViewer) && stopPressed()){
        watchViewer=false;
        stop();
        emit emergency();
    }
    if(expires&&now>=expires){keys.temporary.clear();expires=0;if(!active){stop();detail="Expired";}}
    if(server->isListening()&&!active&&now-lastDiscovery>=2000){
        lastDiscovery=now;
        const auto local=server->serverAddress();
        for(auto i:QNetworkInterface::allInterfaces())for(auto a:i.addressEntries())
            if(a.ip()==local&&!local.isLoopback()&&!a.broadcast().isNull()){
                QUdpSocket ad;
                if(ad.bind(local,0))ad.writeDatagram("Dualink/1 "+QHostInfo::localHostName().toUtf8().left(48),a.broadcast(),Port+1);
            }
    }
    if(tls){
        if(!socket||(socket->state()!=QAbstractSocket::ConnectedState&&!socket->bytesAvailable())||!tls->ok()||
           (pending?now-lastRx>60000:now-lastRx>10000)){
            bool bad=!active&&!pending;
            disconnectPeer(bad?"TLS":"Retry");
            if(bad&&++failures>=5){stop();detail="Limit";}
        }else if(tls->handshake()){
            for(int i=0;i<32&&tls&&tls->ok();++i){
                auto msg=tls->read();if(!msg)break;
                lastRx=now;handle(std::move(*msg));
            }
            if(active&&tls&&tls->ok()){
                if(input.age.isValid()&&(input.age.elapsed()>350||!input.permitted()))input.release();
                if(!input.error.isEmpty()){detail=input.error;input.error.clear();}
                if(now-lastTx>=2000){tls->send(Type::Ping,number(quint32(now)));lastTx=now;}
                if(now-lastStats>=1000){
                    fps=qRound(frames*1000.0/(now-lastStats));kbps=bytes*8/(now-lastStats);
                    decodedFps=qRound(decoded*1000.0/(now-lastStats));
                    if(!fast&&cfg["auto"].toBool()&&now-lastTune>3000&&frames){
                        if(fps<target*0.65)quality=qMax(20,quality-5);
                        else if(fps>=target*0.9)quality=qMin(cfg["quality"].toInt(),quality+2);
                        lastTune=now;
                    }
                    decoded=frames=0;bytes=0;lastStats=now;
                    system=Native::stats()+QString("   %1 kb/s").arg(kbps);
                    tls->send(Type::Status,system.toUtf8().left(128));
                }
                if(codec){streamAudio();sendFrame();}
                transfer.tick(*tls);
            }
        }
    }
    if(now-lastReport>=90){lastReport=now;stats();}
}
void Host::stats(){
    emit report({{"state",state},{"detail",detail},{"peer",ip},{"device",device},{"flags",flags},{"battery",battery},
        {"active",active},{"lid",lid},{"paired",keys.saved.size()==32},{"code",QString::fromLatin1(keys.temporary)},
        {"ttl",int(qMax<qint64>(0,expires-now)/1000)},{"buttons",input.previous},{"pad",input.padActive},
        {"codec",codec},{"audio",sound},{"fps",fps},{"encode",encodeMs},{"rtt",rtt},{"kbps",kbps},{"skips",skips},
        {"audioSignal",sound && lastSound>=0 && now-lastSound<800},
        {"decodedFps",decodedFps},{"frameRtt",video.turnaround},{"targetFps",target},
        {"quality",quality},{"queue",int(video.sent.size())},{"stats",system},{"progress",transfer.percent()},
        {"busy",transfer.busy()},{"file",transfer.status},{"remote",transfer.remote},
        {"remoteSizes",transfer.remoteSizes},{"listing",transfer.listing()},
        {"fileName",transfer.filename},{"toSD",transfer.toSD},{"revision",transfer.revision}});
}
}
