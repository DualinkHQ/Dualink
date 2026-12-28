#include "protocol/release.hpp"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QDebug>
using namespace dl;
using namespace dl::release;

// Verify the exact distribution with the same verifier as the two apps.
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    const auto args=app.arguments();
    if(args.size()!=2)return 2;
    QDir root(args.at(1));
    QFile file(root.filePath("Dualink.update"));
    if(!file.open(QIODevice::ReadOnly) || file.size()!=manifestSize)return 3;
    auto blob=file.readAll();
    auto *data=reinterpret_cast<Byte *>(blob.data());
    Asset asset;
    if(!authentic(data,manifestSize) || authentic(data,manifestSize-1))return 4;
    for(size_t i:{size_t(0),size_t(6),size_t(14),size_t(56),size_t(98),signedSize}){
        data[i]^=1;
        if(authentic(data,manifestSize))return 5;
        data[i]^=1;
    }
    for(auto target:{Target::Windows,Target::Cia,Target::Homebrew}){
        if(check(data,manifestSize,target,asset)!=Check::Current ||
           check(data,manifestSize,target,asset,0)!=Check::Newer ||
           asset.version!=DUALINK_VERSION)return 6;
        const auto url=QString::fromStdString(asset.url);
        QFile binary(root.filePath(url.section('/',-1)));
        if(!binary.open(QIODevice::ReadOnly) || binary.size()!=asset.size)return 7;
        QCryptographicHash digest(QCryptographicHash::Sha256);
        if(!digest.addData(&binary) || digest.result()!=QByteArray(reinterpret_cast<const char*>(asset.hash.data()),32))return 8;
        qInfo()<<url<<asset.size;
    }
    qInfo()<<"Verified release signature, version gates, all three file digests and tamper rejection";
    return 0;
}
