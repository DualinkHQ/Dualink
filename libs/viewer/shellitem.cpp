#include "shellitem.h"
#include <QSGImageNode>
#include <QSGTransformNode>
#include <QQuickWindow>
#include <QPainter>
#include <QSvgRenderer>
#include <QFile>
#include <QtConcurrent/QtConcurrentRun>

ShellItem::ShellItem(QQuickItem *p):QQuickItem(p){
    setFlag(ItemHasContents);
    settle.setSingleShot(true);settle.setInterval(165);
    coalesce.setSingleShot(true);coalesce.setInterval(7);
    connect(this,&ShellItem::poseChanged,this,&ShellItem::queue);
    connect(this,&ShellItem::labelChanged,this,&ShellItem::update);
    connect(this,&QQuickItem::smoothChanged,this,&ShellItem::update);
    connect(this,&QQuickItem::widthChanged,this,&ShellItem::queue);
    connect(this,&QQuickItem::heightChanged,this,&ShellItem::queue);
    connect(this,&QQuickItem::visibleChanged,this,&ShellItem::queue);
    connect(this,&QQuickItem::windowChanged,this,&ShellItem::queue);
    connect(&settle,&QTimer::timeout,this,[this]{pending=true;launch();});
    connect(&coalesce,&QTimer::timeout,this,&ShellItem::launch);
    connect(&worker,&QFutureWatcher<Result>::finished,this,[this]{
        busy=false;
        frame=worker.result();emit rendered();update();
        if(pending)launch();
    });
}
void ShellItem::setMonitor(GameMonitor *m){
    if(owner==m)return;
    if(owner)disconnect(owner,nullptr,this,nullptr);
    owner=m;
    if(m){
        connect(m,&GameMonitor::frameChanged,this,&ShellItem::update);
        connect(m,&QObject::destroyed,this,&ShellItem::update);
    }
    emit monitorChanged();update();
}
void ShellItem::queue(){
    pending=true;
    settle.start();
    if(!coalesce.isActive())coalesce.start();
}
void ShellItem::launch(){
    if(busy||!pending||!window()||!isVisible()||width()<2||height()<2)return;
    busy=true;pending=false;
    dl::console::Spec spec;
    spec.model=modelIndex;spec.shell=shell;spec.inner=interior;spec.angle=angle;
    spec.yaw=yaw;spec.pitch=pitch;spec.zoom=zoom;spec.mapping=mapping;
    spec.fitWindow=fitWindow;
    const auto dp=window()->effectiveDevicePixelRatio();
    spec.width=qMax(2,qRound(width()*dp));spec.height=qMax(2,qRound(height()*dp));
    spec.preview=settle.isActive();
    worker.setFuture(QtConcurrent::run([spec]{return dl::console::render(spec);}));
}
int ShellItem::hitAt(double x,double y) const{
    return frame&&width()>0&&height()>0?frame->hit({x/width(),y/height()}):-1;
}
QPointF ShellItem::touch(double x,double y) const{
    return frame&&width()>0&&height()>0?frame->touch({x/width(),y/height()}):QPointF{};
}
namespace {
class Rig : public QSGNode {
public:
    std::array<QImage,2> scaled;
    std::array<qint64,2> sourceId{};
    std::shared_ptr<dl::console::Frame> cached;
    QSGNode *panels=new QSGNode;
    QSGImageNode *body=nullptr;
    Rig(){appendChildNode(panels);}
};
// Half-phase Catmull-Rom reconstruction at quarter-pixel sample centres.
// Limit overshoot around dark text and small high-contrast HUD elements.
inline QRgb quarter(QRgb a, QRgb b, QRgb c, QRgb d){
    const auto channel=[](int p,int q,int r,int s){
        int v=(-9*p+111*q+29*r-3*s+64)>>7;
        return std::clamp(v,std::max(0,std::min(q,r)-4),std::min(255,std::max(q,r)+4));
    };
    return qRgb(channel(qRed(a),qRed(b),qRed(c),qRed(d)),
                channel(qGreen(a),qGreen(b),qGreen(c),qGreen(d)),
                channel(qBlue(a),qBlue(b),qBlue(c),qBlue(d)));
}
QImage enlarge(const QImage &input){
    const auto src=input.convertToFormat(QImage::Format_RGB32);
    int w=src.width(),h=src.height();
    QImage tmp(w*2,h,QImage::Format_RGB32),out(w*2,h*2,QImage::Format_RGB32);
    if(tmp.isNull()||out.isNull())return input;
    for(int y=0;y<h;y++){
        auto line=reinterpret_cast<const QRgb*>(src.constScanLine(y));
        auto dst=reinterpret_cast<QRgb*>(tmp.scanLine(y));
        for(int x=0;x<w;x++){
            auto l=line[std::max(0,x-1)],r=line[std::min(w-1,x+1)];
            dst[2*x]=quarter(r,line[x],l,line[std::max(0,x-2)]);
            dst[2*x+1]=quarter(l,line[x],r,line[std::min(w-1,x+2)]);
        }
    }
    for(int y=0;y<h*2;y++){
        auto row=[&](int n){return reinterpret_cast<const QRgb*>(tmp.constScanLine(std::clamp(y/2+n,0,h-1)));};
        const int direction=y%2?1:-1;
        auto a=row(-direction),b=row(0),c=row(direction),d=row(2*direction);
        auto dst=reinterpret_cast<QRgb*>(out.scanLine(y));
        for(int x=0;x<2*w;x++)dst[x]=quarter(a[x],b[x],c[x],d[x]);
    }
    return out;
}
// Standby artwork is shared between the idle home and device previews.
// Build it once instead of rasterizing SVGs during every orbit or resize.
QImage splash(){
    QImage img(400,240,QImage::Format_RGB32);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient sky(0,0,0,240);
    sky.setColorAt(0,QColor("#0b5eda"));
    sky.setColorAt(0.68,QColor("#00b4ed"));
    sky.setColorAt(1,QColor("#75f2ff"));
    p.fillRect(img.rect(),sky);
    QSvgRenderer air(QStringLiteral(":/qt/qml/Dualink/Viewer/air.svg"));
    air.render(&p,QRectF(img.rect()));
    QFont title;
    title.setPixelSize(62);
    title.setWeight(QFont::Bold);
    p.setFont(title);
    p.setPen(QColor("#137bb7"));
    p.drawText(img.rect().translated(0,4),Qt::AlignCenter,QStringLiteral("Dualink"));
    p.setPen(Qt::white);
    p.drawText(img.rect(),Qt::AlignCenter,QStringLiteral("Dualink"));
    return img;
}
QImage menuPreview(){
    QImage img(320,240,QImage::Format_RGB32);
    QPainter p(&img);
    p.fillRect(img.rect(),QColor("#e9f4fc"));
    p.setPen(QColor("#c1dbea"));
    for(int x=0;x<320;x+=16)p.drawLine(x,0,x,240);
    for(int y=0;y<240;y+=16)p.drawLine(0,y,320,y);
    p.setRenderHint(QPainter::Antialiasing);
    const char *symbols[]={"monitor-play","mouse-pointer-2","gamepad-2","layout-grid","folder","settings"};
    const char *colors[]={"#158edd","#40bf5b","#ff6055","#a360ef","#f9ac21","#6383a8"};
    for(int i=0;i<6;++i){
        const QRectF tile(36+88*(i%3),39+88*(i/3),72,72);
        p.setPen(QPen(i ? QColor("#acc7dc") : QColor("#00c895"),i ? 2 : 5));
        p.setBrush(Qt::white);
        p.drawRoundedRect(tile,16,16);
        QFile file(QStringLiteral(":/qt/qml/Dualink/Viewer/lucide/")+QLatin1String(symbols[i])+".svg");
        if(file.open(QFile::ReadOnly)){
            QSvgRenderer icon(file.readAll().replace("currentColor",colors[i]));
            icon.render(&p,tile.adjusted(10,10,-10,-10));
        }
    }
    return img;
}
QImage standby(int panel,const QString &assignment,bool preview){
    if(preview && assignment.isEmpty()){
        static const QImage top=splash(), bottom=menuPreview();
        return panel ? bottom : top;
    }
    QImage img(panel?320:400,240,QImage::Format_RGB32);
    QPainter p(&img);
    QLinearGradient grad(0,0,img.width(),240);
    grad.setColorAt(0,QColor("#19202d"));grad.setColorAt(1,QColor("#05070d"));p.fillRect(img.rect(),grad);
    if(!panel){
        p.setPen(QColor("#dee8fc"));
        QFont f;f.setPixelSize(30);f.setWeight(QFont::DemiBold);p.setFont(f);
        p.drawText(img.rect(),Qt::AlignCenter,"Dualink");
    }else{
        p.setPen(QPen(QColor("#273244"),1));
        for(int x=16;x<img.width();x+=16)for(int y=16;y<240;y+=16)p.drawPoint(x,y);
        if(!assignment.isEmpty()){
            p.setPen(Qt::NoPen);p.setBrush(QColor("#21467e"));p.drawRoundedRect(105,40,110,48,12,12);
            QFont f;f.setPixelSize(25);f.setWeight(QFont::DemiBold);p.setFont(f);
            p.setPen(QColor("#b8d7ff"));p.drawText(QRect(0,40,320,48),Qt::AlignCenter,assignment.section('\n',0,0));
            p.setPen(QColor("#859bc1"));p.drawText(QRect(0,92,320,43),Qt::AlignCenter,QStringLiteral("↓"));
            f.setPixelSize(32);p.setFont(f);p.setPen(QColor("#f1f5ff"));
            p.drawText(QRect(0,140,320,54),Qt::AlignCenter,assignment.section('\n',1,1));
        }
    }
    return img;
}
}
QSGNode *ShellItem::updatePaintNode(QSGNode *old,UpdatePaintNodeData *){
    if(!frame||!window()){delete old;return nullptr;}
    auto *rig=old?static_cast<Rig*>(old):new Rig;
    auto texture=[this](const QImage &image){
        auto node=window()->createImageNode();
        node->setOwnsTexture(true);node->setTexture(window()->createTextureFromImage(image));
        node->setFiltering(QSGTexture::Linear);
        return node;
    };
    if(rig->cached!=frame){
        rig->cached=frame;
        if(rig->body){rig->removeChildNode(rig->body);delete rig->body;}
        rig->body=texture(frame->housing);
        rig->appendChildNode(rig->body);
    }
    rig->body->setRect(boundingRect());
    while(auto n=rig->panels->firstChild()){rig->panels->removeChildNode(n);delete n;}
    for(int i:{1,0}){
        if(!frame->visible[i])continue;
        auto img=owner?owner->image(i):QImage{};
        if(img.isNull())img=standby(i,assignment,!owner || !owner->ready());
        else if(smooth()&&img.width()<=800&&img.height()<=480){
            const auto &plane=frame->plane[i];
            const auto extent=plane.map(QPointF(0,1))-plane.map(QPointF(0,0));
            if(std::hypot(extent.x()*width(),extent.y()*height())*window()->effectiveDevicePixelRatio()>img.height()*1.08){
                if(rig->sourceId[i]!=img.cacheKey()){
                    rig->scaled[i]=enlarge(img);
                    rig->sourceId[i]=img.cacheKey();
                }
                img=rig->scaled[i];
            }
        }
        auto *surface=texture(img);
        surface->setFiltering(smooth()?QSGTexture::Linear:QSGTexture::Nearest);
        // Let the physical bezel cover the very edge of each panel.
        surface->setRect(-.0015,-.002,1.003,1.004);
        auto *tr=new QSGTransformNode;
        const QTransform toItem=frame->plane[i]*QTransform::fromScale(width(),height());
        tr->setMatrix(QMatrix4x4(toItem));
        tr->appendChildNode(surface);
        rig->panels->appendChildNode(tr);
    }
    return rig;
}
