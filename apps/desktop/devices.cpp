#include "hub.h"
#include <QRegularExpression>
#include <QSaveFile>
#include <QUuid>
#include <QStandardPaths>
#include <QSet>

using namespace dl;
QString Hub::deviceAccount() const{
    const auto id=devices.value(selected).toMap()["id"].toString();
    return id=="legacy"?QString{}:id;
}
QString Hub::deviceFile() const{
    const auto account=deviceAccount();
    return deviceDir+(account.isEmpty()?"/device.bin":"/device-"+account+".bin");
}
QString Hub::uniqueName(QString base,int except) const{
    base=base.simplified().left(32);
    if(base.isEmpty())base="3DS";
    auto name=base;
    for(int suffix=2;;++suffix){
        bool exists=false;
        for(int i=0;i<devices.size();++i)
            if(i!=except&&devices[i].toMap()["name"].toString().compare(name,Qt::CaseInsensitive)==0){exists=true;break;}
        if(!exists)return name;
        name=base.left(26)+" ("+QString::number(suffix)+")";
    }
}
void Hub::openDevices(){
    deviceDir=resources["review"].toBool()?QFileInfo(prefs.fileName()).absolutePath()
        :QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(deviceDir);
    static const QRegularExpression allowed("^(legacy|[a-f0-9]{32})$");
    QSet<QString> seen;
    for(auto item:prefs.value("consoles/v1").toList()){
        const auto id=item.toMap()["id"].toString();
        if(!allowed.match(id).hasMatch()||seen.contains(id))continue;
        seen.insert(id);devices.push_back(item);
    }
    if(devices.isEmpty()&&!prefs.contains("consoles/v1")&&
       (QFileInfo::exists(deviceDir+"/device.bin")||!data["ip"].toString().isEmpty())){
        const QStringList models={"3DS","3DS XL","2DS","New 3DS","New 3DS XL","New 2DS XL"};
        devices<<QVariantMap{{"id","legacy"},{"name",models.value(data["lastDevice"].toInt(),"3DS")}};
        selected=0;
        storeDevice();
    }
    if(!devices.isEmpty())
        loadDevice(qBound(0,prefs.value("consoles/selected",0).toInt(),int(devices.size())-1));
    else {
        watchPairing();
        storeDevice();
    }
}
void Hub::watchPairing(){
    // Retire queued save and retry callbacks with the selected device.
    pairingContext=std::make_unique<QObject>();
    connect(host,&Host::keyChanged,pairingContext.get(),[this](const QByteArray &key){saveKey(key);});
}
void Hub::storeDevice(QSettings *destination){
    if(selected>=0&&selected<devices.size()){
        QVariantMap item=devices[selected].toMap();
        for(const auto &field:deviceFields)item[field]=data.value(field);
        devices[selected]=item;
    }
    auto &store=destination ? *destination : prefs;
    if(!devices.isEmpty()||store.contains("consoles/v1")){
        store.setValue("consoles/v1",devices);
        store.setValue("consoles/selected",selected);
    }
    QVariantList summary;
    QStringList names;
    for(const auto &entry:devices){
        auto item=entry.toMap();
        names<<item["name"].toString();
        summary<<QVariantMap{{"name",item["name"]},{"ip",item["ip"]},{"type",item["lastDevice"]}};
    }
    resources["devices"]=summary;
    resources["deviceNames"]=names;
    resources["selected"]=selected;
    resources["deviceName"]=names.value(selected);
}
void Hub::loadDevice(int index){
    selected=index;
    auto item=devices.value(index).toMap();
    for(const auto &field:deviceFields)data[field]=item.value(field,initialDevice.value(field));
    data["switchScreens"]=data["input"]=data["audio"]=false;
    data["video"]=data["source"].toInt()>=0;
    capture(false);
    QByteArray key;
    if(index>=0){
        QFile f(deviceFile());
        if(f.open(QFile::ReadOnly)&&f.size()<4096)key=Native::protect(f.readAll(),false,deviceAccount());
    }
    if(key.size()!=32)key.clear();
    status["paired"]=!key.isEmpty();
    status["active"]=false;
    status["state"]="idle";
    status["detail"]="";
    status["peer"]="";
    status["code"]="";
    resources["saveFailed"]=false;
    resources["sdNames"]=QStringList{};
    resources["sdSizes"]=QVariantMap{};
    QMetaObject::invokeMethod(host,[h=host,key]{
        h->stop();
        h->command("restore",QString::fromLatin1(key.toBase64()));
    },Qt::BlockingQueuedConnection);
    watchPairing();
    storeDevice();
    files();
    sync();
    emit updated();
}
bool Hub::selectDevice(int index){
    if(index<0||index>=devices.size()||status["busy"].toBool()||status["state"]=="confirm")return false;
    if(index==selected)return true;
    storeDevice();
    loadDevice(index);
    return true;
}
bool Hub::addDevice(QString name,QString address){
    address=address.trimmed();
    if((!address.isEmpty()&&!validAddress(address))||status["busy"].toBool()||status["state"]=="confirm")return false;
    storeDevice();
    devices<<QVariantMap{{"id",QUuid::createUuid().toString(QUuid::Id128)},
        {"name",uniqueName(name)},{"ip",address},{"autoAddress",address.isEmpty()}};
    loadDevice(int(devices.size())-1);
    return true;
}
bool Hub::renameDevice(QString name){
    if(selected<0||name.simplified().isEmpty())return false;
    auto item=devices[selected].toMap();
    item["name"]=uniqueName(name,selected);devices[selected]=item;
    storeDevice();emit changed();return true;
}
bool Hub::removeDevice(){
    if(selected<0||status["busy"].toBool()||status["state"]=="confirm")return false;
    const auto path=deviceFile();
    if(QFileInfo::exists(path)&&!QFile::remove(path))return false;
    Native::protect({},true,deviceAccount());
    devices.removeAt(selected);
    prefs.setValue("consoles/v1",devices);
    for(const auto &field:deviceFields)prefs.remove(field);
    loadDevice(qMin(selected,int(devices.size())-1));
    return true;
}
void Hub::saveKey(const QByteArray &key){
    if(key.size()!=32)return;
    if(selected<0){
        devices<<QVariantMap{{"id",QUuid::createUuid().toString(QUuid::Id128)},
            {"name",uniqueName(status["device"].toString())}};
        selected=int(devices.size())-1;
    }
    // QSettings retains the first error. Each retry needs a fresh status.
    QSettings pairingSettings;
    storeDevice(&pairingSettings);
    pairingSettings.sync();
    QSaveFile file(deviceFile());
    bool saved=false;
    if(pairingSettings.status()==QSettings::NoError && QDir().mkpath(deviceDir) && file.open(QFile::WriteOnly)){
        file.setPermissions(QFile::ReadOwner|QFile::WriteOwner);
        const auto blob=Native::protect(key,true,deviceAccount());
        saved=!blob.isEmpty() && file.write(blob)==blob.size() && file.commit();
    }
    resources["saveFailed"]=!saved;
    emit changed();
}
