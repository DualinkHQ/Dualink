#include "session/host.hpp"
#include "protocol/release.hpp"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QVideoFrame>
#include <QPainter>
#include <QFile>
using namespace dl;
class Suite : public QObject {
    Q_OBJECT
    Mailbox box;
    Host host{&box};
    QVariantMap status;
    QByteArray token;
    QTemporaryDir home;
    QVariantMap cfg;
    QTcpSocket socket;
    std::unique_ptr<Transport> remote;
    void dial(Keys key){
        remote.reset();socket.abort();
        socket.connectToHost(QHostAddress::LocalHost,Port);
        QVERIFY(socket.waitForConnected(1000));
        remote=std::make_unique<Transport>(socket,key,true);
    }
    void hello(bool views=false){
        QTRY_VERIFY_WITH_TIMEOUT(remote->handshake(),3000);
        auto caps=QByteArray::fromHex("0d04");
        if(views)caps[0]=char(uchar(caps[0])|ViewCapability);
        QVERIFY(remote->send(Type::Hello,caps+"test"));
    }
    std::optional<Message> wait(Type t,int timeout=4000){
        QElapsedTimer timer;timer.start();
        while(timer.elapsed()<timeout&&remote->ok()){
            QTest::qWait(8);
            while(auto m=remote->read()){
                if(m->type==t)return m;
                if(m->type==Type::Ping)remote->send(Type::Pong,m->body);
            }
        }
        return {};
    }
private slots:
    void initTestCase(){
        QVERIFY(home.isValid());
        host.init();connect(&host,&Host::report,this,[this](QVariantMap v){status=v;});
        connect(&host,&Host::keyChanged,this,[this](QByteArray k){token=k;});
        cfg={{"local","127.0.0.1"},{"share",home.path()},{"video",true},{"fps",20},{"quality",65}};
        host.configure(cfg);
    }
    void rejectUnsignedUpdates(){
        std::array<Byte,release::manifestSize> bytes{};
        std::memcpy(bytes.data(),"DLU1",4);
        bytes[6]=42;
        release::Asset asset;
        QCOMPARE(release::check(bytes.data(),bytes.size(),release::Target::Windows,asset),release::Check::Invalid);
        QVERIFY(asset.url.empty());
        QCOMPARE(release::versionNumber("1.2.3"),0x010203u);
        QCOMPARE(release::versionNumber("1.2.3pre"),0u);
        QCOMPARE(release::versionNumber("256.2.3"),0u);
    }
    void wire(){
        QVERIFY(vectorTest());
        auto bad=header(Type::Hello,0,2);bad[2]=2;QVERIFY(!valid(bad,0));
        QVERIFY(!valid(header(Type::Input,1,23),1));
        QVERIFY(!valid(header(Type(52),1,23),1));
        QVERIFY(!valid(header(Type::Jpeg,1,65537),1));
        QVERIFY(!valid(header(Type::Data,1,8193),1));
        for(auto name:{"..","../x","c:evil","aux.txt","NUL","con .txt",".temp","a\\b","a ","x.","x/y","LPT3","CONIN$","bad?"})
            QVERIFY(!Transfer::safeName(name));
        QVERIFY(Transfer::safeName(QStringLiteral("写真.txt").toUtf8()));
    }
    void remoteViewport(){
        QVERIFY(valid(header(Type::View,0,1),0));
        QVERIFY(!valid(header(Type::View,0,0),0));
        QVERIFY(valid(header(Type::ViewState,0,6),0));
        QVERIFY(!valid(header(Type::ViewState,0,7),0));
        QImage wide(3440,1440,QImage::Format_RGB32);
        wide.fill(Qt::red);
        QVariantMap options{{"fillScreen",true},{"cursor",false}};
        auto full=Encoder::compose(wide,options,{-1,-1});
        QCOMPARE(full.pixelColor(0,0),QColor(Qt::red));
        options={{"region",true},{"left",1800},{"top",240},{"cw",1200},{"ch",720},
                 {"zoom",2.},{"follow",true},{"cursor",true}};
        auto crop=Encoder::compose(wide,options,{2400./3440,600./1440});
        QCOMPARE(crop.pixelColor(200,120),QColor(Qt::white));
        auto outside=Encoder::compose(wide,options,{-1,-1});
        QCOMPARE(outside.pixelColor(200,120),QColor(Qt::red));
    }
    void compression(){
        QImage image(880,360,QImage::Format_RGB32);image.fill(Qt::red);
        auto frame=Encoder::compose(image,{},QPointF(-1,-1));
        QCOMPARE(frame.size(),QSize(400,240));QCOMPARE(frame.pixelColor(200,120),QColor(Qt::red));
        QVERIFY(frame.pixelColor(200,0)!=QColor(Qt::red));
        auto filtered=Encoder::compose(image,{},QPointF(.5,.5),true);
        QCOMPARE(filtered.size(),frame.size());
        QCOMPARE(filtered.pixelColor(200,120),QColor(Qt::white));
        QCOMPARE(filtered.pixelColor(100,120),QColor(Qt::red));
        QCOMPARE(filtered.pixelColor(200,0),frame.pixelColor(200,0));
        Encoder e;
        auto jpg=e.encode(frame,false,60);
        QCOMPARE(QImage::fromData(jpg).size(),frame.size());
        for(int i=0;i<3;++i){
            auto avc=e.encode(frame,true,60);
            QVERIFY(avc.startsWith(QByteArray::fromHex("0000000167")));
            QVERIFY(avc.contains(QByteArray::fromHex("00000168")));
            QVERIFY(avc.contains(QByteArray::fromHex("00000165")));
        }
        for(int i=0;i<100;i++)box.put(QVideoFrame(frame));
        QVERIFY(box.take().isValid());QVERIFY(!box.take().isValid());
    }
    void videoPacing(){
        VideoWindow w;
        int count=0;
        for(qint64 t=0;t<4000;t+=2){
            if(!w.ready(t,60))continue;
            w.push(t,60);++count;
            QCOMPARE(w.acknowledge(quint32(t),t+1),0);
        }
        QCOMPARE(count,240);
        w.push(5000,60);
        QVERIFY(!w.ready(5002,60));
        QVERIFY(w.ready(5017,60));
        w.push(5017,60);
        QVERIFY(!w.ready(5034,60));
        QCOMPARE(w.acknowledge(5019,5035),-1);
        QCOMPARE(w.acknowledge(5017,5040),1);
        QVERIFY(w.sent.empty());
        w.push(5042,60);
        QCOMPARE(w.acknowledge(5017,5044),-1);
        QCOMPARE(w.acknowledge(5000,5045),-1);
        QCOMPARE(w.sent.size(),size_t(1));
        w={};
        const qint64 wrap=qint64(1)<<32;
        w.push(wrap-10,60);
        w.push(wrap+7,60);
        QCOMPARE(w.acknowledge(7,wrap+31),1);
        QCOMPARE(w.turnaround,24);
    }
    void unauthorized(){
        host.command("pair");
        QTRY_VERIFY(status["code"].toString().size()==4);
        dial({status["code"].toByteArray()=="0000"?QByteArray("0001"):QByteArray("0000"),{}});
        QTRY_VERIFY_WITH_TIMEOUT((remote->handshake(),!remote->ok()),3500);
        QVERIFY(!status["active"].toBool());
        QTRY_COMPARE(status["state"].toString(),QString("listening"));
        dial({status["code"].toByteArray(),{}});
        hello();
        QTRY_COMPARE(status["state"].toString(),QString("confirm"));
        QVERIFY(remote->send(Type::Begin,number(1)+"blocked.txt"));
        QTRY_COMPARE(status["state"].toString(),QString("listening"));
        QVERIFY(!QFile::exists(home.filePath("blocked.txt")));
        QVERIFY(token.isEmpty());
    }
    void pairAndStream(){
        cfg["screenCount"]=2;
        cfg["zoom"]=2.;
        cfg["switchScreens"]=true;
        host.configure(cfg);
        host.command("pair");QTest::qWait(180);
        dial({status["code"].toByteArray(),{}});
        hello(true);
        QTRY_COMPARE(status["state"].toString(),QString("confirm"));
        host.command("yes");
        auto welcome=wait(Type::Welcome);QVERIFY(welcome);
        QCOMPARE(welcome->body,token);QCOMPARE(token.size(),32);
        auto settings=wait(Type::Settings);QVERIFY(settings);QCOMPARE(settings->body[0],char(1));
        auto view=wait(Type::ViewState);
        QVERIFY(view);
        QCOMPARE(view->body.size(),6);
        QCOMPARE(view->body.left(4),QByteArray::fromHex("01021404"));
        QSignalSpy requested(&host,&Host::viewRequested);
        QVERIFY(remote->send(Type::View,QByteArray(1,char(ViewCommand::Next))));
        QTRY_COMPARE(requested.count(),1);
        QCOMPARE(requested.first()[0].toInt(),int(ViewCommand::Next));
        cfg["region"]=true;
        cfg["cw"]=800;cfg["ch"]=480;
        host.configure(cfg);
        view=wait(Type::ViewState);
        QVERIFY(view);
        QCOMPARE(int(view->body[3])&4,0);
        cfg["region"]=false;cfg["zoom"]=1.;cfg["switchScreens"]=false;
        host.configure(cfg);
        QImage image(800,480,QImage::Format_ARGB32);image.fill(Qt::blue);
        for(int i=0;i<12;++i){
            box.put(QVideoFrame(image));
            auto m=wait(Type::Jpeg);
            QVERIFY(m);
            QCOMPARE(QImage::fromData(m->body.mid(4)).size(),QSize(400,240));
            remote->send(Type::Ack,m->body.left(4));
        }
        QTRY_VERIFY(status["active"].toBool());
        for (int event:{0,1,2,3}) {
            QVERIFY(remote->send(Type::Lid,QByteArray(1,char(event))));
            QTRY_COMPARE(status["lid"].toInt(),event);
        }
        QVERIFY(remote->send(Type::Input,QByteArray(24,1)));
        QTest::qWait(150);QCOMPARE(status["buttons"].toUInt(),0u);
    }
    void latestVideoAcknowledgement(){
        cfg["lowLatency"]=true;
        host.configure(cfg);
        QTRY_COMPARE(status["targetFps"].toInt(),60);
        QImage image(400,240,QImage::Format_RGB32);
        auto sendImage=[&](QColor c){
            image.fill(c);
            box.put(QVideoFrame(image));
            return wait(Type::Jpeg);
        };
        auto first=sendImage(Qt::blue);QVERIFY(first);
        auto second=sendImage(Qt::red);QVERIFY(second);
        // The 3DS only decodes the newest frame when two arrive together.
        QVERIFY(remote->send(Type::Ack,second->body.left(4)));
        QTRY_COMPARE(status["skips"].toInt(),1);
        QCOMPARE(status["queue"].toInt(),0);
        QVERIFY(status["frameRtt"].toInt()>=0);
        auto third=sendImage(Qt::green);QVERIFY(third);
        QVERIFY(remote->send(Type::Ack,first->body.left(4)));
        QTRY_COMPARE(status["queue"].toInt(),1);
        QVERIFY(remote->send(Type::Ack,third->body.left(4)));
        QTRY_COMPARE(status["queue"].toInt(),0);
        cfg["lowLatency"]=false;
        host.configure(cfg);
        QTRY_COMPARE(status["targetFps"].toInt(),20);
    }
    void stopWhenOnlyMirroring(){
        Mailbox images;
        Host background(&images,[]{return true;});
        background.init();
        QSignalSpy stop(&background,&Host::emergency);
        background.tick();
        QCOMPARE(stop.count(),0);
        background.command("watchViewer","on");
        background.tick();
        QCOMPARE(stop.count(),1);
        background.tick();
        QCOMPARE(stop.count(),1);
        background.command("watchViewer","on");
        background.command("watchViewer","off");
        background.tick();
        QCOMPARE(stop.count(),1);
    }
    void changeShareWithoutReconnecting(){
        QVERIFY(status["active"].toBool());
        const auto previous=token;
        cfg["share"]="";
        host.configure(cfg);
        QVERIFY(remote->send(Type::Get,"private.txt"));
        QVERIFY(wait(Type::Cancel));
        QTemporaryDir second;
        QVERIFY(second.isValid());
        cfg["share"]=second.path();
        host.configure(cfg);
        QVERIFY(wait(Type::List));
        const auto file=QStringLiteral("写真.png").toUtf8();
        QVERIFY(remote->send(Type::Entry,number(12345)+file));
        QVERIFY(remote->send(Type::Entry,number(12345)+file));
        QVERIFY(remote->send(Type::Entry,number(12)+"../bad"));
        QVERIFY(remote->send(Type::EndList));
        QTRY_COMPARE(status["remote"].toStringList(),QStringList{QString::fromUtf8(file)});
        QCOMPARE(status["remoteSizes"].toMap().value(QString::fromUtf8(file)).toUInt(),12345u);
        QVERIFY(!status["listing"].toBool());
        cfg["share"]=home.path();
        host.configure(cfg);
        QVERIFY(wait(Type::List));
        QVERIFY(remote->send(Type::EndList));
        QTRY_VERIFY(status["remote"].toStringList().isEmpty());
        QVERIFY(remote->send(Type::List));
        QVERIFY(wait(Type::EndList));
        QCOMPARE(previous,token);
        QVERIFY(status["active"].toBool());
    }
    void transfers(){
        QVERIFY(remote&&remote->ok());
        QByteArray data(20017,'z');data[0]='A';data[172]=0;
        auto hash=QCryptographicHash::hash(data,QCryptographicHash::Sha256);
        auto begin=number(quint32(data.size()))+"sample.bin";
        QVERIFY(remote->send(Type::Begin,begin));QVERIFY(wait(Type::Ready));
        QVERIFY(remote->send(Type::Data,data.first(12)));QVERIFY(remote->send(Type::Cancel,"cancel"));
        QTest::qWait(80);QVERIFY(!QFile::exists(home.filePath("sample.bin")));
        for(int attempt=0;attempt<2;attempt++){
            QVERIFY(remote->send(Type::Begin,begin));QVERIFY(wait(Type::Ready));
            for(int i=0;i<data.size();i+=8192)QVERIFY(remote->send(Type::Data,data.mid(i,8192)));
            QVERIFY(remote->send(Type::Digest,attempt?hash:QByteArray(32,1)));
            QVERIFY(wait(attempt?Type::Done:Type::Cancel));
        }
        QFile file(home.filePath("sample.bin"));QVERIFY(file.open(QFile::ReadOnly));QCOMPARE(file.readAll(),data);file.close();
        QVERIFY(remote->send(Type::Begin,begin));QVERIFY(wait(Type::Cancel));
        QVERIFY(remote->send(Type::Get,"sample.bin"));
        auto start=wait(Type::Begin);QVERIFY(start);QCOMPARE(start->body,begin);remote->send(Type::Ready);
        QByteArray received;
        while(received.size()<data.size()){
            auto chunk=wait(Type::Data);QVERIFY(chunk);received+=chunk->body;
        }
        QCOMPARE(received,data);
        auto digest=wait(Type::Digest);QVERIFY(digest);QCOMPARE(digest->body,hash);remote->send(Type::Done);
        QVERIFY(wait(Type::List));
        remote->send(Type::Entry,begin);
        remote->send(Type::EndList);
        QTRY_COMPARE(status["file"].toString(),QString("OK"));
        QCOMPARE(status["fileName"].toString(),QString("sample.bin"));
        QCOMPARE(status["revision"].toULongLong(),2ULL);
        QVERIFY(status["toSD"].toBool());
        remote->send(Type::Get,"../file");QVERIFY(wait(Type::Cancel));
    }
    void staleFileSelection(){
        QTemporaryDir first,second;
        QVERIFY(first.isValid() && second.isValid());
        auto write=[](const QTemporaryDir &dir,const QByteArray &data){
            QFile file(dir.filePath("photo.png"));
            return file.open(QFile::WriteOnly) && file.write(data)==data.size();
        };
        QVERIFY(write(first,"old"));
        QVERIFY(write(second,"new"));
        auto changeFolder=[&](const QTemporaryDir &dir){
            cfg["share"]=dir.path();
            host.configure(cfg);
            QVERIFY(wait(Type::List));
            QVERIFY(remote->send(Type::EndList));
        };
        auto refresh=[&]{
            QVERIFY(remote->send(Type::List));
            auto entry=wait(Type::Entry);
            QVERIFY(entry);
            QCOMPARE(entry->body,number(3)+"photo.png");
            QVERIFY(wait(Type::EndList));
        };
        changeFolder(first);
        refresh();
        cfg["share"]=second.path();
        host.configure(cfg);
        QVERIFY(wait(Type::List));
        QVERIFY(remote->send(Type::Get,"photo.png"));
        QVERIFY(wait(Type::Cancel,1000));
        QVERIFY(remote->send(Type::Entry,number(6)+"sd.txt"));
        QVERIFY(remote->send(Type::EndList));
        QTRY_COMPARE(status["remote"].toStringList(),QStringList{"sd.txt"});
        refresh();
        QVERIFY(remote->send(Type::Get,"photo.png"));
        QVERIFY(wait(Type::Begin));
        QVERIFY(remote->send(Type::Ready));
        auto chunk=wait(Type::Data);
        QVERIFY(chunk);
        QCOMPARE(chunk->body,QByteArray("new"));
        QVERIFY(wait(Type::Digest));
        QVERIFY(remote->send(Type::Done));
        QVERIFY(wait(Type::List));
        QVERIFY(remote->send(Type::EndList));
        changeFolder(home);
        QVERIFY(status["active"].toBool());
    }
    void reconnectAndRevoke(){
        QVERIFY(token.size()==32);
        const auto old=token;
        for(int i=0;i<5;++i){
            socket.abort();QTRY_COMPARE(status["state"].toString(),QString("listening"));
            dial({{},old});hello();
            auto m=wait(Type::Welcome);QVERIFY(m);QVERIFY(m->body.isEmpty());
            QTRY_VERIFY(status["active"].toBool());
        }
        QSignalSpy handoff(&host,&Host::gameRequested);
        QVERIFY(!valid(header(Type::Game,0,1),0));
        QVERIFY(remote->send(Type::Game));
        socket.flush();
        QTRY_COMPARE(handoff.size(),1);
        QCOMPARE(handoff.first().first().toString(),QString("127.0.0.1"));
        QCOMPARE(status["state"].toString(),QString("idle"));
        QVERIFY(!status["active"].toBool());
        host.command("forget");QVERIFY(token.isEmpty());
        host.command("pair");dial({{},old});
        QTRY_VERIFY_WITH_TIMEOUT((remote->handshake(),!remote->ok()),3000);
        QTRY_VERIFY(!status["active"].toBool());
        host.stop();
    }
};
QTEST_GUILESS_MAIN(Suite)
#include "test.moc"
