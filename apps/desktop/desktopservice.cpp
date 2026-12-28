#include "desktopservice.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QNetworkReply>
#include <QProcess>
#include <QQuickWindow>
#include <QSaveFile>
#include <QStandardPaths>
#ifdef Q_OS_WIN
#include <QApplication>
#include <QMenu>
#include <QSystemTrayIcon>
#include <QAction>
#endif

namespace {
const auto runPath=QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
QString loginCommand(){
    return QStringLiteral("\"%1\" --background").arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
}
QString desktopLink(){
    return QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+"/Dualink.lnk";
}
bool approved(const QUrl &url){
    return url.scheme()=="https" && url.port(443)==443 && url.userInfo().isEmpty()
        && (url.host()=="github.com" || url.host()=="release-assets.githubusercontent.com"
            || url.host()=="objects.githubusercontent.com");
}
bool validInstaller(const QString &path,const dl::release::Asset &asset){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly) || file.size()!=asset.size || file.peek(2)!="MZ")return false;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return hash.addData(&file) && hash.result()==QByteArray(reinterpret_cast<const char*>(asset.hash.data()),32);
}
}

DesktopService::DesktopService(QObject *parent):QObject(parent){
    review=QCoreApplication::arguments().contains("--review");
    automatic=prefs.value("desktop/autoUpdate",true).toBool();
    minimize=prefs.value("desktop/closeToTray",true).toBool();
    timer.setSingleShot(true);
    connect(&timer,&QTimer::timeout,this,[this]{
        if(!automatic || setupNeeded())return;
        check();
        timer.start(6*60*60*1000);
    });
}
DesktopService::~DesktopService(){
    if(reply){reply->disconnect(this);reply->abort();}
#ifdef Q_OS_WIN
    delete tray;
    delete menu;
#endif
}
bool DesktopService::setupNeeded() const {
#ifdef Q_OS_WIN
    return !review && !prefs.value("desktop/setupComplete",false).toBool();
#else
    return false;
#endif
}
bool DesktopService::startup() const {
    return !review && QSettings(runPath,QSettings::NativeFormat).value("Dualink").toString()==loginCommand();
}
bool DesktopService::shortcut() const {
    return !review && QFileInfo(QFileInfo(desktopLink()).symLinkTarget())==QFileInfo(QCoreApplication::applicationFilePath());
}
void DesktopService::removeIntegrations(){
#ifdef Q_OS_WIN
    if(startup())QSettings(runPath,QSettings::NativeFormat).remove("Dualink");
    if(shortcut())QFile::remove(desktopLink());
#endif
}
bool DesktopService::trayAvailable() const {
#ifdef Q_OS_WIN
    return tray && tray->isVisible() && QSystemTrayIcon::isSystemTrayAvailable();
#else
    return false;
#endif
}
void DesktopService::schedule(){
    timer.stop();
    if(automatic && !review && !setupNeeded())timer.start(4000);
}
void DesktopService::attach(QQuickWindow *host){
    window=host;
#ifdef Q_OS_WIN
    if(review)return;
    if(QSystemTrayIcon::isSystemTrayAvailable()){
        menu=new QMenu;
        showAction=menu->addAction("Dualink",this,[this]{restore();});
        stopAction=menu->addAction("Stop",this,&DesktopService::stopRequested);
        menu->addSeparator();
        quitAction=menu->addAction("Quit",this,&DesktopService::exitRequested);
        tray=new QSystemTrayIcon(QGuiApplication::windowIcon());
        tray->setContextMenu(menu);
        connect(tray,&QSystemTrayIcon::activated,this,[this](QSystemTrayIcon::ActivationReason r){
            if(r==QSystemTrayIcon::Trigger || r==QSystemTrayIcon::DoubleClick)restore();
        });
        setTrayLabels(captions);
        tray->show();
        emit preferencesChanged();
    }
    const auto args=QCoreApplication::arguments();
    if(setupNeeded() || args.contains("--setup"))restore(true);
    else if(args.contains("--background") && trayAvailable())window->hide();
    schedule();
#endif
}
void DesktopService::restore(bool setup){
    if(!window)return;
    if(window->visibility()==QWindow::Minimized)window->showNormal();
    else window->show();
    window->raise();
    window->requestActivate();
    if(setup)emit setupRequested();
}
bool DesktopService::minimizeToTray(){
    if(!minimize || !trayAvailable() || !window || qGuiApp->isSavingSession())return false;
    window->hide();
    return true;
}
void DesktopService::setTrayLabels(const QStringList &labels){
    captions=labels;
#ifdef Q_OS_WIN
    if(!tray || labels.size()<4)return;
    tray->setToolTip("Dualink · "+labels[0]);
    showAction->setText(labels[1]);
    stopAction->setText(labels[2]);
    quitAction->setText(labels[3]);
#endif
}
bool DesktopService::configure(bool updates,bool onLogin,bool link,bool toTray){
#ifdef Q_OS_WIN
    if(review)return false;
    failed=false;
    if(link!=shortcut()){
        const QString path=desktopLink();
        // Never replace or delete another program's shortcut.
        if(link)failed=QFileInfo::exists(path) || !QFile::link(QCoreApplication::applicationFilePath(),path);
        else failed=!QFile::remove(path);
    }
    if(!failed && onLogin!=startup()){
        QSettings run(runPath,QSettings::NativeFormat);
        if(onLogin)run.setValue("Dualink",loginCommand());
        else run.remove("Dualink");
        run.sync();
        failed=run.status()!=QSettings::NoError || onLogin!=startup();
    }
    if(!failed){
        bool startCheck=setupNeeded() || automatic!=updates;
        automatic=updates;
        minimize=toTray;
        prefs.setValue("desktop/autoUpdate",automatic);
        prefs.setValue("desktop/closeToTray",minimize);
        prefs.setValue("desktop/setupComplete",true);
        prefs.sync();
        failed=prefs.status()!=QSettings::NoError;
        if(!automatic && reply)reply->abort();
        if(startCheck)schedule();
    }
    emit preferencesChanged();
    return !failed;
#else
    return false;
#endif
}
void DesktopService::status(const QString &value){
    state=value;
    emit updateChanged();
}
void DesktopService::check(){
#ifdef Q_OS_WIN
    if(review || reply || state=="ready" || state=="installing")return;
    percent=0;
    asset={};
    request(true);
#endif
}
void DesktopService::request(bool manifest){
    const auto url=manifest?QUrl(QString::fromLatin1(dl::release::manifestUrl)):QUrl(QString::fromStdString(asset.url));
    if(!approved(url)){status("invalid");return;}
    QNetworkRequest get(url);
    get.setRawHeader("User-Agent","Dualink/" DUALINK_VERSION);
    get.setRawHeader("Accept-Encoding","identity");
    get.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::UserVerifiedRedirectPolicy);
    get.setMaximumRedirectsAllowed(5);
    get.setTransferTimeout(30000);
    auto *r=network.get(get);
    reply=r;
    const qint64 limit=manifest?dl::release::manifestSize:asset.size;
    r->setReadBufferSize(256*1024);
    auto body=std::make_shared<QByteArray>();
    connect(r,&QNetworkReply::redirected,this,[r](const QUrl &destination){
        if(approved(r->url().resolved(destination)))r->redirectAllowed();
        else r->abort();
    });
    auto read=[this,r,body,manifest,limit]{
        const int code=r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if(code!=200){r->readAll();return;}
        if(body->size()+r->bytesAvailable()>limit){r->abort();return;}
        body->append(r->readAll());
        if(!manifest){
            const int value=int(100LL*body->size()/limit);
            if(value!=percent){percent=value;emit updateChanged();}
        }
    };
    connect(r,&QNetworkReply::readyRead,this,read);
    connect(r,&QNetworkReply::finished,this,[this,r,read,manifest,body,limit]{
        reply=nullptr;
        r->deleteLater();
        const int code=r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if(manifest && code==404){status("empty");return;}
        if(code!=200 || r->error()!=QNetworkReply::NoError || !approved(r->url())){status("offline");return;}
        if(r->bytesAvailable())read();
        if(body->size()!=limit){status("invalid");return;}
        if(manifest){
            const auto result=dl::release::check(reinterpret_cast<const dl::Byte*>(body->constData()),body->size(),
                                                  dl::release::Target::Windows,asset);
            if(result==dl::release::Check::Newer)request(false);
            else status(result==dl::release::Check::Current?"current":"invalid");
            return;
        }
        const auto folder=QStandardPaths::writableLocation(QStandardPaths::CacheLocation)+"/updates";
        if(!QDir().mkpath(folder)){status("failed");return;}
        installer=folder+"/Dualink-"+newVersion()+"-Setup.exe";
        QSaveFile output(installer);
        if(!output.open(QIODevice::WriteOnly) || output.write(*body)!=limit || !output.commit()){
            status("failed");return;
        }
        if(!validInstaller(installer,asset)){QFile::remove(installer);status("invalid");return;}
        status("ready");
    });
    status(manifest?"checking":"downloading");
}
bool DesktopService::install(bool restart){
#ifdef Q_OS_WIN
    if(state!="ready" || review)return false;
    if(!validInstaller(installer,asset)){status("invalid");return false;}
    QDir dir(QCoreApplication::applicationDirPath());
    if(dir.dirName().compare("bin",Qt::CaseInsensitive)!=0 || !dir.cdUp() || dir.isRoot() ||
       !dir.exists("bin/Qt6Core.dll")){status("failed");return false;}
    QStringList args{"/VERYSILENT","/SUPPRESSMSGBOXES","/NORESTART","/UPDATE=1",
                     "/DIR="+QDir::toNativeSeparators(dir.absolutePath())};
    if(restart)args<<"/REOPEN=1";
    if(!dir.exists("unins000.exe"))args<<"/PORTABLE=1";
    if(!QProcess::startDetached(installer,args)){status("failed");return false;}
    status("installing");
    return true;
#else
    return false;
#endif
}
