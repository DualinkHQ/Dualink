#include "transfer.hpp"
#include <QRegularExpression>
#include <QStorageInfo>
#include <QDirIterator>
#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace dl {
bool Transfer::safeName(const QByteArray &name){
    const QString s=QString::fromUtf8(name);
    static const QRegularExpression invalid(
        R"rx([<>:"/\\|?*\x00-\x1f]|^[. ]|[. ]$|^(con|prn|aux|nul|com[0-9¹²³]|lpt[0-9¹²³]|conin\$|conout\$) *(?:\.|$))rx",
        QRegularExpression::CaseInsensitiveOption);
    return !name.isEmpty()&&name.size()<=120&&s.toUtf8()==name&&!s.contains(invalid);
}
static bool regular(const QFileInfo &f){
#ifdef Q_OS_WIN
    auto attr=GetFileAttributesW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(f.absoluteFilePath()).utf16()));
    if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT)) return false;
#endif
    return !f.isSymbolicLink()&&!f.isJunction()&&f.isFile()&&f.size()<=MaxFile;
}
void Transfer::setRoot(QString directory, bool connected){
    reset();
    needsFreshList=connected;
    path=directory.isEmpty()?QString():QDir(directory).canonicalPath();
    root=QDir(path);
}
void Transfer::reset(){
    clear();
    needsFreshList=false;
    status.clear();filename.clear();remote.clear();remoteSizes.clear();
    listWait.invalidate();
}
QVariantMap Transfer::sizes(const QStringList &names) const {
    QVariantMap result;
    if(validRoot())for(const auto &name:names){
        const QFileInfo file(root.filePath(name));
        if(safeName(name.toUtf8())&&regular(file))result.insert(name,file.size());
    }
    return result;
}
bool Transfer::validRoot() const {
    return !path.isEmpty()&&!root.isRoot()&&QDir(path).canonicalPath()==path;
}
QStringList Transfer::inventory() const {
    QStringList list;
    if(validRoot()){
        QDirIterator it(path,QDir::Files|QDir::NoSymLinks|QDir::Readable);
        while(it.hasNext()&&list.size()<100){
            const auto info=it.nextFileInfo();
            if(safeName(info.fileName().toUtf8())&&regular(info)) list<<info.fileName();
        }
    }
    list.sort(Qt::CaseInsensitive);
    return list;
}
void Transfer::clear(){
    source.close();dest.reset();hash.reset();size=count=0;phase=Idle;requested.clear();
}
void Transfer::cancel(Transport &peer,QString why){
    peer.send(Type::Cancel,why.toUtf8().left(128));
    listWait.invalidate();
    clear();status=why;
}
void Transfer::command(Transport &peer,QString cmd,QString name){
    if(cmd=="cancel"){cancel(peer,"Cancelled");return;}
    if(!validRoot()){cancel(peer,"Select a shared subfolder");return;}
    if(cmd=="list"){
        if(!busy()&&!listing()){
            remote.clear();remoteSizes.clear();
            if(peer.send(Type::List))listWait.start();
            if(status=="List timeout")status.clear();
        }
        return;
    }
    if(busy()||!safeName(name.toUtf8())){cancel(peer,"Busy or invalid name");return;}
    last.start();filename=name;toSD=cmd=="push";status.clear();
    if(cmd=="pull"){
        if(QFileInfo::exists(root.filePath(name))){cancel(peer,"Already exists");return;}
        requested=name;
        peer.send(Type::Get,name.toUtf8());phase=WaitBegin;
    }else if(cmd=="push"){
        QFileInfo file(root.filePath(name));
        if(!regular(file)||file.canonicalPath()!=path){cancel(peer,"Outside share or too large");return;}
        source.setFileName(file.filePath());
#ifdef Q_OS_WIN
        if(!source.open(QFile::ReadOnly)||!regular(QFileInfo(source))||QFileInfo(source).canonicalPath()!=path)
#else
        auto fd=::open(QFile::encodeName(file.filePath()),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
        struct stat st{};
        if(fd<0||fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_nlink>1||!source.open(fd,QFile::ReadOnly,QFileDevice::AutoCloseHandle))
#endif
        {
#ifndef Q_OS_WIN
            if(fd>=0) ::close(fd);
#endif
            cancel(peer,"Cannot open");return;
        }
        if(source.size()<0||source.size()>MaxFile){cancel(peer,"Too large");return;}
        size=quint32(source.size());
        peer.send(Type::Begin,number(size)+name.toUtf8());phase=WaitReady;
    }
}
void Transfer::receive(Transport &peer,const Message &m){
    auto &b=m.body;
    if(m.type==Type::Cancel){listWait.invalidate();clear();status="Peer cancelled";return;}
    if(!validRoot()){cancel(peer,"Share disabled");return;}
    last.start();
    switch(m.type){
    case Type::List:
        for(auto &name:inventory()) peer.send(Type::Entry,number(quint32(QFileInfo(root.filePath(name)).size()))+name.toUtf8());
        if(peer.send(Type::EndList))needsFreshList=false;
        return;
    case Type::Entry:
        if(listing()&&remote.size()<100&&safeName(b.mid(4))&&unpack(b)<=MaxFile){
            auto name=QString::fromUtf8(b.mid(4));
            if(!remoteSizes.contains(name))remote<<name;
            remoteSizes.insert(name,unpack(b));
        }
        return;
    case Type::EndList:listWait.invalidate();remote.sort(Qt::CaseInsensitive);return;
    case Type::Get:
        // Get carries only a basename. A selection from the old folder must expire.
        if(needsFreshList){peer.send(Type::Cancel,"Refresh file list");return;}
        if(safeName(b)) {command(peer,"push",QString::fromUtf8(b));return;}
        break;
    case Type::Begin:
        if((phase==Idle||phase==WaitBegin)&&safeName(b.mid(4))&&unpack(b)<=MaxFile){
            const QString name=QString::fromUtf8(b.mid(4));
            if(phase==WaitBegin&&name!=requested) break;
            filename=name;toSD=false;status.clear();
            size=unpack(b); requested=name;
            if(QFileInfo::exists(root.filePath(name))||QFileInfo(root.filePath(name)).isSymbolicLink()){
                cancel(peer,"Already exists");return;
            }
            if(QStorageInfo(path).bytesAvailable()<qint64(size)+4096){cancel(peer,"No space");return;}
            dest=std::make_unique<QTemporaryFile>(root.filePath(".dualink-XXXXXX"));
            if(!dest->open()){cancel(peer,"No write permission");return;}
            phase=Receiving;peer.send(Type::Ready);return;
        }
        break;
    case Type::Ready:if(phase==WaitReady){phase=Sending;return;}break;
    case Type::Data:
        if(phase==Receiving&&count+b.size()<=size&&dest->write(b)==b.size()){
            hash.addData(b);count+=quint32(b.size());return;
        }
        break;
    case Type::Digest:
        if(phase==Receiving&&count==size&&hash.result()==b&&dest->flush()){
            dest->close();
            if(!dest->rename(root.filePath(requested))) {cancel(peer,"Cannot commit");return;}
            dest->setAutoRemove(false);clear();status="OK";++revision;peer.send(Type::Done);return;
        }
        break;
    case Type::Done:
        if(phase==WaitDone){
            clear();status="OK";++revision;
            if(!listing())command(peer,"list","");
            return;
        }
        break;
    default:break;
    }
    cancel(peer,"Invalid transfer or digest");
}
void Transfer::tick(Transport &peer){
    if(listing()&&listWait.elapsed()>10000){
        listWait.invalidate();
        if(!busy())status="List timeout";
    }
    if(!busy()) return;
    if(last.elapsed()>15000||!validRoot()){cancel(peer,"Transfer expired");return;}
    if(phase!=Sending||peer.backlog()>16384||last.elapsed()<16) return;
    last.restart();
    if(count==size){peer.send(Type::Digest,hash.result());phase=WaitDone;return;}
    auto data=source.read(qMin<qint64>(Chunk,size-count));
    if(data.isEmpty()){cancel(peer,"Read failed");return;}
    hash.addData(data);count+=quint32(data.size());peer.send(Type::Data,data);
}
}
