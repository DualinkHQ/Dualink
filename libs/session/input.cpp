#include "input.hpp"
#include "protocol/wire.hpp"
#include <QProcess>
#include <QFileInfo>
#include <cmath>
namespace dl {
void Input::release(){
    for(auto &k:active)Native::key(k,false);
    active.clear();previous=toggled=0;pad.stop();padActive=false;age.invalidate();
}
bool Input::permitted() const {
    auto target=cfg["focus"].toString().trimmed();
    return cfg["input"].toBool()&&(target.isEmpty()||target.compare(Native::foreground(),Qt::CaseInsensitive)==0);
}
void Input::frame(QByteArrayView b,bool newModel,qint64 now){
    if(b.size()!=24||!permitted()){release();return;}
    auto d=reinterpret_cast<const Byte*>(b.data());
    auto at=[d](int i){return int(qint16(get16(d+i)));};
    int dead=cfg.value("dead",25).toInt();
    auto axis=[dead](int i){auto n=qBound(-156,i,156);return std::abs(n)<dead?0:n;};
    auto mask=get32(d)&(newModel?0xcfffU:0xfffU);
    auto cx=axis(at(4)),cy=axis(at(6)),rx=newModel?axis(at(8)):0,ry=newModel?axis(at(10)):0;
    auto directions=[&](int x,int y,int base){
        if(x>0)mask|=1u<<base;
        if(x<0)mask|=2u<<base;
        if(y>0)mask|=4u<<base;
        if(y<0)mask|=8u<<base;
    };
    directions(cx,cy,16);directions(rx,ry,20);
    if(cfg["virtual"].toBool())padActive=pad.update(mask,cx,cy,rx,ry);
    else if(padActive){pad.stop();padActive=false;}
    QSet<QString> next;
    for(int i=0;i<24;i++){
        auto bit=1u<<i;
        const auto id=QString::number(i);
        int mode=cfg.value("mode"+id).toInt();
        if((mask&bit)&&!(previous&bit)){
            press[i]=now;
            if(mode==2)toggled^=bit;
        }
        bool on=mode==2?(toggled&bit):((mask&bit)&&(mode!=1||now-press[i]>=450));
        QString key=cfg["key"+id].toString();
        if(on&&!key.isEmpty()&&key!="-")next.insert(key);
    }
    for(int i=0;i<3;i++)if(d[22]&(1<<i))next.insert("Mouse"+QString::number(i+1));
    for(auto &key:active-next)Native::key(key,false);
    for(auto &key:next-active)if(!Native::key(key,true))error="Permission";
    previous=mask;active=next;age.start();
    double sens=cfg.value("speed",1.).toDouble();
    double x=at(16),y=at(18);
    if(d[23]&&cfg["gyro"].toBool()){
        if(calibrate){zeroX=at(12);zeroY=at(14);calibrate=false;}
        x+=(at(14)-zeroY)/160.;y+=(at(12)-zeroX)/160.;
    }
    Native::move(qBound(-500,qRound(x*sens),500),qBound(-500,qRound(y*sens)*(cfg["invert"].toBool()?-1:1),500),qBound(-8,at(20),8));
}
void Input::text(const QString &s){
    if(permitted()&&!s.contains(QChar(0))&&!Native::text(s))error="Permission";
}
void Input::action(int slot){
    if(!permitted()||slot<0||slot>=12)return;
    auto id=QString::number(slot);
    auto value=cfg["value"+id].toString();
    if(value.isEmpty())return;
    switch(cfg["kind"+id].toInt()){
    case 0:{
        QStringList held;
        for(auto k:value.split(QLatin1Char(','))){
            k=k.trimmed();
            if(!active.contains(k)&&Native::key(k,true))held.prepend(k);
        }
        for(auto &key:held)Native::key(key,false);
        break;}
    case 1:text(value);break;
    case 2:{
        QFileInfo app(value);
        if(app.isAbsolute()&&app.isFile()&&app.isExecutable()&&!value.startsWith("//")&&!value.startsWith("\\\\"))
            QProcess::startDetached(app.absoluteFilePath(),QStringList{});
        break;}
    }
}
}
