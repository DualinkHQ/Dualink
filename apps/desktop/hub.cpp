#include "hub.h"
#include <QGuiApplication>
#include <QNetworkInterface>
#include <QStandardPaths>
#include <QSaveFile>
#include <QDesktopServices>
#include <QCursor>
#include <QStyleHints>
#include <QLocale>
#include <QFileInfo>
#include <QRegularExpression>
using namespace dl;

static QStringList outputs(){
    QStringList options{"-","Mouse1","Mouse2","Mouse3","Enter","Esc","Space","Tab","Backspace",
        "Ctrl","Shift","Alt","Left","Right","Up","Down","Play","Next","Prev","Mute","Vol+","Vol-"};
    for(auto c:QString("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"))options<<QString(c);
    return options;
}
void Hub::loadProfile(int i){
    profile=qBound(0,i,2);data["profile"]=profile;
    QStringList defaults={"Enter","Esc","Tab","Space","Right","Left","Up","Down","Mouse2","Mouse1","X","Y",
        "-","-","Vol-","Vol+","D","A","W","S","Right","Left","Up","Down"};
    if(i==1){defaults[0]="Space";defaults[1]="Shift";defaults[10]="R";defaults[11]="E";}
    if(i==2){defaults[0]="Play";defaults[1]="Mute";defaults[4]="Next";defaults[5]="Prev";}
    auto prefix=QString("profiles/%1/").arg(profile);
    for(int j=0;j<defaults.size();++j){
        auto n=QString::number(j);
        auto code=prefs.value(prefix+"key"+n,defaults[j]).toString();
        data["key"+n]=outputs().contains(code)?code:"-";
        data["mode"+n]=qBound(0,prefs.value(prefix+"mode"+n,0).toInt(),2);
    }
}
Hub::Hub(QObject *parent):QObject(parent),host(new Host(&mailbox)){
    const QLocale locale=QLocale::system();
    int language=1;
    switch(locale.language()){
        case QLocale::Japanese: language=2; break;
        case QLocale::Korean: language=3; break;
        case QLocale::Chinese: language=locale.script()==QLocale::TraditionalHanScript ? 5 : 4; break;
        case QLocale::French: language=6; break;
        default: break;
    }
    resources={{"systemLanguage",language},{"platform",Native::capability()},{"keys",outputs()},
        {"dark",QGuiApplication::styleHints()->colorScheme()==Qt::ColorScheme::Dark},
        {"review",qApp->arguments().contains("--review")}};
    connect(QGuiApplication::styleHints(),&QStyleHints::colorSchemeChanged,this,[this](Qt::ColorScheme s){resources["dark"]=s==Qt::ColorScheme::Dark;emit changed();});
    QVariantMap defaults{{"language",0},{"theme",0},{"quality",62},{"fps",30},{"lowLatency",true},{"auto",true},{"avc",false},
        {"output",0},{"volume",80},{"audio",false},{"video",true},{"cursor",true},{"region",false},{"panX",50},{"panY",50},
        {"fillScreen",false},{"switchScreens",false},{"zoom",1.0},{"left",0},{"top",0},{"cw",800},{"ch",600},{"follow",false},{"source",0},{"speed",1.0},
        {"dead",25},{"input",false},{"gyro",false},{"invert",false},{"virtual",false},{"focus",""},{"local",""},
        {"ip",""},{"autoAddress",false},{"model",0},{"runtime",""},{"recent",QStringList{}},{"share",""},{"scale",100},{"motion",true},
        {"app0",""},{"app1",""},{"app2",""},{"deviceMode",0},{"knownDevices",QVariantMap{}},
        {"lastDevice",-1},{"lidSync",true},{"openAngle",155}};
#ifdef Q_OS_WIN
    // Start setup in English, even when Windows uses another display language.
    if (!prefs.contains("language") && !prefs.value("desktop/setupComplete", false).toBool())
        prefs.setValue("language", 1);
#endif
    const QStringList outside={"#269ba9","#345d92","#227db6","#f1f0eb","#285385","#1db0c9"};
    const QStringList inside={"#1e4f5e","#252629","#232632","#dfddd6","#203e62","#242935"};
    for(int n=0;n<6;++n){
        defaults["shell"+QString::number(n)]=outside[n];
        defaults["inside"+QString::number(n)]=inside[n];
    }
    const QStringList labels={"Play","Next","Mute","Vol-","Vol+","Prev","Copy","Paste","Undo","Desktop","Game","Media"};
    const QStringList values={"Play","Next","Mute","Vol-","Vol+","Prev","Ctrl,C","Ctrl,V","Ctrl,Z","1","2","3"};
    for(int i=0;i<12;i++){
        auto n=QString::number(i);
        defaults["label"+n]=labels[i];defaults["kind"+n]=i>=9?3:0;defaults["value"+n]=values[i];
        defaults["icon"+n]=i<6?1:0;
    }
    deviceFields={"ip","model","runtime","recent","deviceMode","knownDevices","lastDevice","autoAddress","lidSync","openAngle","share"};
    for(int n=0;n<6;++n)deviceFields<<"inside"+QString::number(n)<<"shell"+QString::number(n);
    for(const auto &key:deviceFields)initialDevice[key]=defaults[key];
    for(auto it=defaults.begin();it!=defaults.end();++it){
        auto v=prefs.value(it.key(),it.value());
        data[it.key()]=v.convert(it.value().metaType())?v:it.value();
    }
    data["input"]=data["audio"]=false;
    data["video"]=true;
    // Migrate a single authenticated device from builds with separate viewer settings.
    const auto knownHosts=data["knownDevices"].toMap();
    if(data["ip"].toString().isEmpty()&&knownHosts.size()==1){
        QHostAddress addr(knownHosts.firstKey());
        if(addr.protocol()==QAbstractSocket::IPv4Protocol&&addr.isPrivateUse()){
            data["ip"]=addr.toString();
            data["autoAddress"]=true;
        }
    }
    data["source"]=0;data["output"]=0;data["switchScreens"]=false;
    for(auto bounds:QList<std::tuple<QString,int,int>>{{"language",0,6},{"theme",0,2},{"model",0,2},
        {"quality",20,90},{"fps",1,60},{"volume",0,100},{"scale",85,145},{"dead",0,100},
        {"deviceMode",0,6},{"lastDevice",-1,5},{"openAngle",0,180}})
        data[std::get<0>(bounds)]=qBound(std::get<1>(bounds),data[std::get<0>(bounds)].toInt(),std::get<2>(bounds));
    loadProfile(prefs.value("profile",0).toInt());
    connect(&sink,&QVideoSink::videoFrameChanged,this,[this](const QVideoFrame &f){mailbox.put(f);},Qt::DirectConnection);
    auto error=[this](){resources["captureError"]=true;emit changed();};
    connect(&screen,&QScreenCapture::errorOccurred,this,error);
    connect(&window,&QWindowCapture::errorOccurred,this,error);
    session.setVideoSink(&sink);
    host->moveToThread(&thread);
    connect(&thread,&QThread::started,host,&Host::init);
    connect(&thread,&QThread::finished,host,&QObject::deleteLater);
    connect(host,&Host::gameRequested,this,[this](const QString &peer){
        if(peer.isEmpty())return;
        set("ip",peer);
        data["autoAddress"]=true;prefs.setValue("autoAddress",true);
        emit changed();
        emit gameRequested();
    });
    connect(host,&Host::viewRequested,this,[this](int command){
        if(!status["active"].toBool() || !data["video"].toBool())return;
        adjustView(command);
    });
    connect(host,&Host::profile,this,[this](int i){set("profile",i);});
    connect(host,&Host::emergency,this,[this]{set("input",false);emit panic();});
    connect(host,&Host::report,this,[this](QVariantMap v){
        bool reload=(status.value("busy").toBool()&&!v["busy"].toBool())||
                    status.value("revision").toULongLong()!=v["revision"].toULongLong();
        bool lost=status.value("active").toBool()&&!v["active"].toBool();
        if(v.value("active").toBool()&&!status.value("active").toBool()){
            const QStringList ids={"3DS","3DS XL","2DS","New 3DS","New 3DS XL","New 2DS XL"};
            const int model=int(ids.indexOf(v["device"].toString()));
            const auto peer=v["peer"].toString();
            if(model>=0&&bool(v["flags"].toInt()&1)==(model>=3)){
                QVariantMap known=data["knownDevices"].toMap();
                if(known.size()>=24&&!known.contains(peer))known.erase(known.begin());
                known[peer]=model;
                if(data["ip"].toString().isEmpty()||data["autoAddress"].toBool()){
                    data["ip"]=peer;data["autoAddress"]=true;
                    prefs.setValue("ip",peer);prefs.setValue("autoAddress",true);
                }
                data["lastDevice"]=model;data["knownDevices"]=known;
                prefs.setValue("lastDevice",model);prefs.setValue("knownDevices",known);
                storeDevice();
                emit changed();
            }
        }
        if (v.value("remote")!=resources.value("sdNames") || v.value("remoteSizes")!=resources.value("sdSizes")) {
            resources["sdNames"]=v.value("remote");
            resources["sdSizes"]=v.value("remoteSizes");
            emit changed();
        }
        if(v!=status){status=std::move(v);emit updated();}
        if(reload)files();
        if(lost){
            data["switchScreens"]=data["input"]=data["audio"]=false;
            data["video"]=data["source"].toInt()>=0;
            sync();
        }
        capture(status["active"].toBool()&&status["codec"].toInt()!=0&&data["video"].toBool());
    });
    thread.start();
    openDevices();
    refresh();
    connect(qGuiApp,&QGuiApplication::screenAdded,this,&Hub::refresh);
    connect(qGuiApp,&QGuiApplication::screenRemoved,this,&Hub::refresh);
    auto timer=new QTimer(this);
    auto cursorTimer=new QTimer(this);
    cursorTimer->setTimerType(Qt::PreciseTimer);
    connect(timer,&QTimer::timeout,this,[this,cursorTimer]{
        if(sharing){
            const int interval=data["lowLatency"].toBool()?12:32;
            if(!cursorTimer->isActive()||cursorTimer->interval()!=interval)cursorTimer->start(interval);
        }else if(cursorTimer->isActive())cursorTimer->stop();
        if(!status["active"].toBool())return;
        if(data["input"].toBool()){
            auto app=Native::foreground();
            for(int i=0;i<3;++i){
                if(!app.isEmpty()&&i!=profile&&app.compare(data["app"+QString::number(i)].toString(),Qt::CaseInsensitive)==0){set("profile",i);break;}
            }
        }
    });timer->start(55);
    connect(cursorTimer,&QTimer::timeout,this,[this]{
        if(sharing){
            QPointF rel(-1,-1);
            int index=data["source"].toInt();
            if(index>=0&&index<screens.size()&&screens[index]){
                auto rect=screens[index]->geometry();auto pos=QCursor::pos()-rect.topLeft();
                rel=QPointF(double(pos.x())/rect.width(),double(pos.y())/rect.height());
            }
            QMetaObject::invokeMethod(host,[h=host,rel]{h->cursor(rel);});
        }
    });
}
Hub::~Hub(){
    capture(false);
    QMetaObject::invokeMethod(host,&Host::stop,Qt::BlockingQueuedConnection);
    thread.quit();thread.wait();
}
void Hub::capture(bool on){
    if(data["source"].toInt()<0)on=false;
    if(on==sharing)return;
    sharing=on;
    if(!on){
        screen.stop();window.stop();session.setScreenCapture(nullptr);session.setWindowCapture(nullptr);mailbox.clear();return;
    }
    resources["captureError"]=false;
    int i=data["source"].toInt();
    if(i>=0&&i<screens.size()&&screens[i]){
        session.setScreenCapture(&screen);screen.setScreen(screens[i]);screen.start();
    }else if(i>=screens.size()&&i-screens.size()<windows.size()){
        session.setWindowCapture(&window);window.setWindow(windows[i-screens.size()]);window.start();
    }else resources["captureError"]=true;
    emit changed();
}
QString Hub::refreshNetworks(){
    QStringList names,ips;
    int best=-1,bestScore=-1000;
    const QHostAddress peer(data["ip"].toString());
    const QRegularExpression virtualName("virtual|vmware|vEthernet|vpn|tailscale|wireguard|docker|hyper-v|vbox|loopback|zerotier|wsl|bridge|utun",QRegularExpression::CaseInsensitiveOption);
    for(auto nic:QNetworkInterface::allInterfaces()){
        if(!nic.flags().testFlag(QNetworkInterface::IsUp))continue;
        for(auto e:nic.addressEntries())if(e.ip().protocol()==QAbstractSocket::IPv4Protocol&&e.ip().isPrivateUse()){
            ips<<e.ip().toString();names<<nic.humanReadableName()+"   "+ips.back();
            int score=nic.flags().testFlag(QNetworkInterface::IsRunning)?20:0;
            if(nic.type()==QNetworkInterface::Ethernet||nic.type()==QNetworkInterface::Wifi)score+=10;
            if(nic.flags().testFlag(QNetworkInterface::IsPointToPoint)||
               (nic.humanReadableName()+" "+nic.name()).contains(virtualName))score-=60;
            if(e.prefixLength()>0&&peer.isInSubnet(e.ip(),e.prefixLength()))score+=100;
            if(score>bestScore){bestScore=score;best=int(ips.size()-1);}
        }
    }
    ips<<"127.0.0.1";names<<"Loopback   127.0.0.1";
    if(resources["review"].toBool()){
        names={"LAN"};
        ips={"192.0.2.1"};
    }
    if(resources["names"]!=names || resources["ips"]!=ips){
        resources["names"]=names;
        resources["ips"]=ips;
        emit changed();
    }
    const QString local=data["local"].toString();
    const bool automaticLoopback=local=="127.0.0.1" && prefs.value("local").toString()!=local;
    if(ips.contains(local) && !automaticLoopback)return local;
    return ips.value(best,ips.first());
}
void Hub::refresh(){
    capture(false);
    const int previous=data["source"].toInt();
    const auto previousScreen=screens.value(previous);
    const auto previousWindow=windows.value(previous-int(screens.size()));
    const bool firstScan=!resources.contains("sources");
    data["audio"]=false;
    data["output"]=0;
    QStringList drives;
    for(const auto &drive:QDir::drives())drives<<drive.absoluteFilePath();
    resources["drives"]=drives;
    data["local"]=refreshNetworks();
    QStringList src;
    screens.clear();
    for(auto s:QGuiApplication::screens()){
        screens<<s;src<<QString("%1   %2 × %3").arg(s->name()).arg(s->size().width()).arg(s->size().height());
    }
    windows.clear();
    if(!resources["review"].toBool()&&data["windows"].toBool()){
        windows=QWindowCapture::capturableWindows();
        for(auto w:windows)src<<w.description();
    }
    if(resources["review"].toBool())src={"Display 1"};
    // Indices change when displays are added or removed. Only a fresh launch
    // may default to the first screen.
    int index=-1;
    if(firstScan && !screens.isEmpty())index=0;
    else if(previousScreen)index=int(screens.indexOf(previousScreen));
    else if(previousWindow.isValid()){
        const auto windowIndex=windows.indexOf(previousWindow);
        if(windowIndex>=0)index=int(screens.size()+windowIndex);
    }
    if(status["active"].toBool() || index<0)data["video"]=false;
    data["source"]=index;
    data["switchScreens"]=false;
    resources["screenCount"]=screens.size();
    resources["sources"]=src;
    resources["outputs"]=Loopback::devices();resources["outputs"]=resources["review"].toBool()?QStringList{"Default"}:resources["outputs"];
    files();sync();
}
void Hub::files(){
    Transfer t;t.setRoot(data["share"].toString());
    auto names=t.inventory();
    resources["files"]=names;resources["fileSizes"]=t.sizes(names);
    resources["folderReady"]=t.available();
    emit changed();
}
void Hub::sync(){
    emit changed();
    auto options=data;
    options["screenCount"]=screens.size();
    QMetaObject::invokeMethod(host,[h=host,options]{h->configure(options);});
}
bool Hub::validAddress(const QString &address) const{
    const QHostAddress ip(address.trimmed());
    return ip.protocol()==QAbstractSocket::IPv4Protocol && ip.isPrivateUse()
        && !ip.isLoopback() && !QNetworkInterface::allAddresses().contains(ip);
}
void Hub::adjustView(int command){
    using V=ViewCommand;
    const auto cmd=V(command);
    const int i=data["source"].toInt();
    switch(cmd){
    case V::Previous: case V::Next:{
        const int n=int(screens.size());
        if(!data["switchScreens"].toBool() || !sharing || data["region"].toBool() ||
           i<0 || i>=n || n<2)return;
        const int next=(i+n+(cmd==V::Next?1:-1))%n;
        if(!screens[next])return;
        capture(false);
        data["source"]=next;
        if(data["input"].toBool() && data["focus"].toString().trimmed().isEmpty())
            QCursor::setPos(screens[next]->geometry().center());
        data["panX"]=data["panY"]=50;
        capture(true);
        break;
    }
    case V::Fit: case V::Fill:
        data["fillScreen"]=cmd==V::Fill;
        data["zoom"]=1.;
        data["follow"]=cmd==V::Fill;
        data["panX"]=data["panY"]=50;
        break;
    case V::Smaller: case V::Larger:
        if(cmd==V::Larger && data["zoom"].toDouble()==1.)data["follow"]=true;
        data["zoom"]=qBound(1.,data["zoom"].toDouble()+(cmd==V::Larger ? .5 : -.5),8.);
        break;
    case V::Follow:
        data["follow"]=!data["follow"].toBool();
        break;
    case V::Left: case V::Right: case V::Up: case V::Down:{
        const auto axis=(cmd==V::Up || cmd==V::Down)?"panY":"panX";
        data["follow"]=false;
        data[axis]=qBound(0,data[axis].toInt()+(cmd==V::Left||cmd==V::Up?-10:10),100);
        break;
    }
    default:return;
    }
    for(auto key:{"zoom","follow","panX","panY","fillScreen"})prefs.setValue(key,data[key]);
    sync();
}
void Hub::set(QString key,QVariant value){
    if(!data.contains(key)&&key!="windows")return;
    if(key=="lastDevice"||key=="knownDevices")return;
    if(key.startsWith("shell")||key.startsWith("inside")){
        QColor c(value.toString());
        if(!c.isValid())return;
        value=c.name();
    }
    if(key=="language")value=qBound(0,value.toInt(),6);
    if(key=="profile"){loadProfile(value.toInt());value=profile;}
    if(key=="video" && value.toBool() && data["source"].toInt()<0)return;
    if(key=="region"||key=="source"||key=="windows"||(key=="video"&&!value.toBool()))data["switchScreens"]=false;
    if(key=="source"){
        const int index=value.toInt();
        if(index<0 || index>=screens.size()+windows.size())return;
        capture(false);
        if(data["source"].toInt()<0 && !status["active"].toBool())data["video"]=true;
    }
    if(key=="windows"){data[key]=value;refresh();return;}
    if(key=="local")run("stop");
    if(key=="share"&&status["busy"].toBool())return;
    if(key=="ip"){
        QHostAddress ip(value.toString().trimmed());
        if(ip.protocol()!=QAbstractSocket::IPv4Protocol||!ip.isPrivateUse()||ip.isLoopback())value="";
        else value=ip.toString();
        if(value!=data["ip"]){
            data["autoAddress"]=false;
            prefs.setValue("autoAddress",false);
        }
        if(!value.toString().isEmpty()){
            auto recent=data["recent"].toStringList();recent.removeAll(value.toString());recent.prepend(value.toString());
            data["recent"]=recent.mid(0,6);prefs.setValue("recent",data["recent"]);
        }
    }
    data[key]=value;
    auto path=key;
    if((key.startsWith("mode")&&key!="model")||key.startsWith("key"))path=QString("profiles/%1/").arg(profile)+key;
    if(key!="switchScreens"&&key!="video"&&key!="audio"&&key!="input"&&key!="source")prefs.setValue(path,value);
    if(deviceFields.contains(key))storeDevice();
    if(key=="share"){
        resources["sdNames"]=QStringList{};
        resources["sdSizes"]=QVariantMap{};
        files();
    }
    sync();
}
void Hub::run(QString op,QString arg){
    if(op=="forget"){removeDevice();return;}
    if(op=="retrySave" && !resources.value("saveFailed").toBool())return;
    if(op=="pair" || op=="listen"){
        const auto local=refreshNetworks();
        if(local!=data["local"].toString()){
            data["local"]=local;
            sync();
        }
    }
    if(op=="licenses"){
        auto root=QCoreApplication::applicationDirPath();
        for(auto path:{root+"/licenses",root+"/../licenses",root+"/../../../licenses"}){
            if(QDir(path).exists()){QDesktopServices::openUrl(QUrl::fromLocalFile(path));return;}
        }
        QDesktopServices::openUrl(QUrl("https://github.com/DualinkHQ/Dualink/tree/main/licenses"));return;
    }
    if(op=="list")files();
    QMetaObject::invokeMethod(host,[h=host,op,arg]{h->command(op,arg);});
}
void Hub::choose(QString k,QUrl url){
    if(!url.isLocalFile())return;
    const QFileInfo file(url.toLocalFile());
    if(k=="share" && file.isDir() && !file.isRoot())set(k,file.canonicalFilePath());
    else if(k.startsWith("value") && file.isFile() && file.isExecutable())set(k,file.absoluteFilePath());
}
void Hub::setDefaultLabels(const QStringList &labels){
    if(labels.size()!=12)return;
    bool different=false;
    for(int i=0;i<labels.size();++i){
        const auto key="label"+QString::number(i);
        // Saving a label explicitly (including an empty one) makes it user data.
        if(prefs.contains(key)||data[key].toString()==labels[i])continue;
        data[key]=labels[i];
        different=true;
    }
    if(different)sync();
}
void Hub::swapSlots(int a,int b){
    if(a<0||a>11||b<0||b>11)return;
    for(auto key:QStringList{"label","kind","value","icon"}){
        auto x=key+QString::number(a),y=key+QString::number(b);
        data[x].swap(data[y]);prefs.setValue(x,data[x]);prefs.setValue(y,data[y]);
    }
    sync();
}
