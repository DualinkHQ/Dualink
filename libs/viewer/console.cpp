#include "console.hpp"
#include <QVector3D>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QVector2D>
#include <QPolygonF>
#include <QtMath>
#include <cmath>
#include <algorithm>
#include <vector>

namespace dl::console {
using Point=QVector3D;
constexpr float Pi=3.14159265359f;
// The hinge is above the inner faces, leaving room for the controls.
constexpr float hingeOffset=1.45f;
constexpr float rimHeight=1.15f;
struct Dim {
    // Nintendo's closed case dimensions and active LCD rectangles, in mm.
    float width,depth,thick,upper,lower,lcd;
    // Approximated from product photographs, including the raised perimeter.
    float lidThickness,barrelRadius;
    constexpr float reach() const { return depth-barrelRadius; }
    constexpr float lidDepth() const { return lidThickness-rimHeight; }
    constexpr float baseDepth() const {
        return barrelRadius>0 ? thick-2*hingeOffset-lidDepth() : thick-1.f;
    }
};
static constexpr Dim models[]={
    {134,74,21,76.8f,61.44f,46.08f,6.65f,4.7f},
    {156,93,22,106.2f,84.96f,63.72f,6.60f,5.5f},
    {144,127,20.3f,76.8f,61.44f,46.08f,0,0},
    {142,80.6f,21.6f,84.6f,67.68f,50.76f,6.90f,5.25f},
    {160,93.5f,21.5f,106.2f,84.96f,63.72f,6.75f,5.55f},
    {159.36f,86.36f,20.8f,106.2f,84.96f,63.72f,5.05f,5.3f}
};
// Centre positions in mm estimated from the front views of each device.
struct Layout {
    float upper,lower,padX,padY,crossX,crossY,abX,abY,keySize,gap,cX,cY,stX,stY,home;
};
static constexpr Layout layout[]={
    {-32.f,32.8f,-46.7f,20.4f,-46.7f,42.3f,46.7f,26.4f,7.2f,8.1f,0,0,19.4f,64.f,64.f},
    {-41.6f,42.1f,-60.f,22.8f,-60,48.6f,59.7f,31.4f,8.2f,9.4f,0,0,25.6f,81.7f,81.7f},
    {-31.7f,23.6f,-52.9f,-26.8f,-52.9f,2,52.6f,-23.f,8.1f,9.4f,0,0,39.2f,1.8f,54},
    {-34.9f,36.1f,-53.4f,22.1f,-53.4f,45.2f,53.9f,37.8f,8.15f,9.25f,49.5f,15.8f,43.6f,58.9f,68.9f},
    {-40.9f,42.7f,-63.2f,22.f,-61.8f,50.2f,61.2f,41.6f,8.3f,9.4f,57.7f,19.3f,51.3f,64.f,82.6f},
    {-43.7f,43.6f,-62.3f,23.1f,-60.1f,53.1f,61.1f,34.6f,8.4f,9.35f,57.5f,14.4f,50.5f,59.6f,66.f}
};
static float sat(float v){return std::clamp(v,0.f,1.f);}
static QColor mix(QColor a,QColor b,float f){
    return QColor::fromRgbF(a.redF()+(b.redF()-a.redF())*f,a.greenF()+(b.greenF()-a.greenF())*f,a.blueF()+(b.blueF()-a.blueF())*f);
}
enum Material { Satin, Metallic, Rubber, Glass, Chrome, Screen, Lamp };
struct Vertex {
    float x,y,iz,u,v,light,spec;
};
struct Coating {
    QColor base;
    Material mat=Satin;
    int id=-1;
    const QImage *print=nullptr;
};
struct Body {
    float x,y,z,w,h,depth,r,bevel;
    float hingeCorner=-1, backBevel=-1;
};
struct Picker {
    int id; QPointF center; float w,h,tilt;
};

class Raster {
public:
    Spec spec;
    const Dim d;
    std::shared_ptr<Frame> result=std::make_shared<Frame>();
    std::vector<float> buffer;
    std::vector<Picker> picks;
    QImage image;
    float scale=1,ox=0,oy=0,ca,sa,cp,sp,cy,sy;
    int width,height;
    bool top=false;
    static constexpr float eye=610;
    explicit Raster(Spec s):spec(s),d(models[s.model]){
        // Supersample the cached housing at rest. A wide monitor should not
        // force the model to render below the panel's physical pixel density.
        const double samples=s.preview?620000.:12500000.;
        float f=float(std::min({s.preview?1.:3.,std::sqrt(samples/(double(s.width)*s.height)),
                                7800./std::max(s.width,s.height)}));
        width=qMax(2,qRound(s.width*f));height=qMax(2,qRound(s.height*f));
        const float a=(float(s.angle)-180)*Pi/180;
        ca=std::cos(a);sa=std::sin(a);
        cp=std::cos(float(s.pitch)*Pi/180);sp=std::sin(float(s.pitch)*Pi/180);
        cy=std::cos(float(s.yaw)*Pi/180);sy=std::sin(float(s.yaw)*Pi/180);
        image=QImage(width,height,QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
        result->ids=QImage(width,height,QImage::Format_Grayscale8);result->ids.fill(255);
        buffer.resize(size_t(width)*height);
        // In device-only mode reserve enough room for the entire orbit.
        // Keep one magnification for a given window, model and hinge angle.
        const float span = s.model == 2 || s.mapping ? d.depth : 2.f * d.reach();
        scale = float(s.zoom) * .92f * std::min(width / d.width, height / span);
        if (s.fitWindow) {
            const float baseScale = scale;
            const float originalPitchCos = cp, originalPitchSin = sp;
            const float originalYawCos = cy, originalYawSin = sy;
            scale = 1;
            float maxWidth = 0, maxHeight = 0;
            // The case is symmetric about the centreline. The margin covers
            // protruding controls and intermediate angles between samples.
            for (int yaw = 0; yaw <= 180; yaw += 6) {
                cy = std::cos(yaw * Pi / 180);
                sy = std::sin(yaw * Pi / 180);
                for (int pitch = -42; pitch <= 78; pitch += 6) {
                    cp = std::cos(pitch * Pi / 180);
                    sp = std::sin(pitch * Pi / 180);
                    const auto box = projectedBounds();
                    maxWidth = std::max(maxWidth, float(box.width()));
                    maxHeight = std::max(maxHeight, float(box.height()));
                }
            }
            cp = originalPitchCos;
            sp = originalPitchSin;
            cy = originalYawCos;
            sy = originalYawSin;
            scale = std::min(baseScale, .96f * std::min(width / maxWidth, height / maxHeight));
        }
        const QPointF center = projectedBounds().center();
        ox = width * .5f - center.x();
        oy = height * .5f - center.y();
    }
    QRectF projectedBounds() {
        const auto &s = spec;
        float minx=9999,miny=9999,maxx=-9999,maxy=-9999;
        // Include the fixed barrel and rear shoulders in the envelope even
        // when the upper shell has folded over the touch display.
        for(int part=0;part<(s.model==2||s.mapping?1:2);++part){
            top=part==1;
            const float y0=s.model==2?-d.depth*.5f:top?-d.reach():-d.barrelRadius;
            const float y1=s.model==2?d.depth*.5f:top?0.f:d.reach();
            const float front=top?rimHeight:std::max(3.f,hingeOffset+d.barrelRadius+.8f);
            const float back=top?d.lidDepth()+.95f:d.baseDepth();
            for(float x:{-d.width*.5f,d.width*.5f})
                for(float y:{y0,y1})
                    for(float z:{front,-back}){
                        auto p=project(Point(x,y,z));
                        minx=qMin(minx,p.x());miny=qMin(miny,p.y());
                        maxx=qMax(maxx,p.x());maxy=qMax(maxy,p.y());
                    }
        }
        top=false;
        return QRectF(QPointF(minx,miny), QPointF(maxx,maxy));
    }
    Point rotate(Point v) const {
        float y=v.y(),z=v.z();
        if(top){v.setY(y*ca-z*sa);v.setZ(y*sa+z*ca);}
        const float depth=v.z()*cy+v.x()*sy;
        return {v.x()*cy-v.z()*sy,v.y()*cp-depth*sp,v.y()*sp+depth*cp};
    }
    Point project(Point v) const {
        if(spec.model==2&&v.z()<0)v.setZ(v.z()*(1.f-.42f*sat(v.y()/d.depth+.5f)));
        if(top)v.setZ(v.z()-hingeOffset);
        v=rotate(v);
        if(top)v+=Point(-sy*hingeOffset,-sp*cy*hingeOffset,cp*cy*hingeOffset);
        const float iz=eye/(eye-v.z());
        return {ox+scale*v.x()*iz,oy+scale*v.y()*iz,iz};
    }
    Vertex value(Point pos,Point normal,float u,float v,Material mat) const{
        const Point p=project(pos),n=rotate(normal);
        float light=.70f+.38f*sat(n.z()*.86f-n.x()*.36f-n.y()*.4f);
        float highlight=0.f;
        if(mat!=Lamp && mat!=Screen){
            const Point ray=Point((width*.5f-p.x())/scale/eye,(height*.5f-p.y())/scale/eye,1).normalized();
            const float ndv=sat(Point::dotProduct(n,ray));
            const Point ref=n*(2*ndv)-ray;
            const float k=ref.x()*.85f+ref.y()*.38f;
            const float box=sat(1.0f-std::abs(k+.54f)*4.1f)*sat(1.3f-ref.y());
            const float wide=sat(1.0f-std::abs(ref.y()+.50f)*3.6f);
            const float edge=(1-ndv)*(1-ndv);
            const float gain=mat==Rubber?.15f:mat==Metallic?.86f:mat==Chrome?1.75f:mat==Glass?1.1f:.48f;
            highlight=gain*(box*63+wide*28+edge*88+sat(1-std::abs(k-.51f)*11)*34);
            light+=gain*(ref.x()*-.09f+ref.y()*-.12f);
            if(mat==Chrome)light+=.29f*std::sin(11*ref.y());
        } else light=1;
        return {p.x(),p.y(),p.z(),u*p.z(),v*p.z(),light,highlight};
    }
    void tri(Vertex a,Vertex b,Vertex c,const Coating &coat){
        float e1=b.x-a.x,e2=b.y-a.y,e3=c.x-a.x,e4=c.y-a.y;
        float det=e1*e4-e2*e3;
        if(std::abs(det)<.0001f)return;
        int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x}))));
        int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y}))));
        int x1=std::min(width-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
        int y1=std::min(height-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
        if(x1<x0||y1<y0)return;
        e1/=det;e2/=det;e3/=det;e4/=det;
        const QRgb base=coat.base.rgb();
        const int tx=coat.print?coat.print->width():0,ty=coat.print?coat.print->height():0;
        const float grain=spec.preview?0.f:coat.mat==Metallic?9.f:coat.mat==Satin?4.f:coat.mat==Rubber?5.f:0.f;
        for(int y=y0;y<=y1;y++){
            auto scan=reinterpret_cast<QRgb*>(image.scanLine(y));
            auto ids=result->ids.scanLine(y);
            auto zs=buffer.data()+size_t(y)*width;
            const float dy=y+.5f-a.y;
            // Intersect each scanline with all three edges before shading.
            float left=1e6f,right=-1e6f;
            auto line=[&](const Vertex &v0,const Vertex &v1){
                const float py=y+.5f;
                if((v0.y<=py&&py<v1.y)||(v1.y<=py&&py<v0.y)){
                    float x=v0.x+(v1.x-v0.x)*(py-v0.y)/(v1.y-v0.y);
                    left=std::min(left,x);right=std::max(right,x);
                }
            };
            line(a,b);line(b,c);line(c,a);
            int first=std::max(x0,int(std::ceil(left-.501f))),last=std::min(x1,int(std::floor(right-.499f)));
            for(int x=first;x<=last;++x){
                float dx=x+.5f-a.x;
                float f=dx*e4-dy*e3,g=dy*e1-dx*e2,h=1-f-g;
                float z=a.iz*h+b.iz*f+c.iz*g;
                if(z<zs[x])continue;
                zs[x]=z;
                ids[x]=uchar(coat.id<0?255:coat.id);
                if(coat.mat==Screen){
                    float u=(a.u*h+b.u*f+c.u*g)/z, v=(a.v*h+b.v*f+c.v*g)/z;
                    float edge=sat(1-std::min({u,1-u,v,1-v})*55);
                    int alpha=int(3+sat(.90f-u*.7f-v)*15+edge*8);
                    scan[x]=qRgba(alpha*8/10,alpha*9/10,alpha,alpha);
                    continue;
                }
                QRgb color=base;
                if(coat.print){
                    int ix=std::clamp(int(tx*(a.u*h+b.u*f+c.u*g)/z),0,tx-1);
                    int iy=std::clamp(int(ty*(a.v*h+b.v*f+c.v*g)/z),0,ty-1);
                    color=reinterpret_cast<const QRgb*>(coat.print->constScanLine(iy))[ix];
                }
                const float light=a.light*h+b.light*f+c.light*g;
                float glint=a.spec*h+b.spec*f+c.spec*g;
                if(grain){
                    unsigned seed=unsigned(x)*0x6c8e9cf5u+unsigned(y)*0x2d2d4b27u;
                    seed=(seed^(seed>>15))*0x27d4eb2du;
                    glint+=grain*(float((seed>>22)&1023)/1023.f-.5f);
                }
                auto comp=[&](int channel,float tint){return std::clamp(int(channel*light+glint*tint+.5f),0,255);};
                scan[x]=qRgb(comp(qRed(color),.92f),comp(qGreen(color),.96f),comp(qBlue(color),1.f));
            }
        }
    }
    void block(Body body,Coating material,const QImage *reverse=nullptr){
        const auto [cx,cy0,z,w,h,depth,r0,b0,rootRadius,backRadius]=body;
        float r=std::min({r0,w*.5f,h*.5f});
        float b=std::min({b0,depth*.48f,r*.95f});
        const float root=rootRadius<0?r:std::min(rootRadius,r);
        const float backB=backRadius<0?b:std::min({backRadius,depth-b-.05f,root*.98f});
        const int steps=spec.preview?6:(r>=4?23:11);
        std::vector<Vertex> last,row;
        const int count=4*(steps+1);
        last.reserve(count);row.reserve(count);
        auto shell=material;shell.print=nullptr;
        auto ring=[&](float t,float height0,bool front){
            row.clear();
            const float expand=std::cos(t), inset=(t<0?backB:b)*(1-expand);
            for(int quadrant=0;quadrant<4;quadrant++){
                float signX=quadrant==0||quadrant==3?1.f:-1.f;
                float signY=quadrant<2?1.f:-1.f;
                const float radius=(quadrant<2)==top?root:r;
                for(int i=0;i<=steps;i++){
                    const float at=(quadrant+float(i)/steps)*Pi*.5f;
                    const float nx=std::cos(at),ny=std::sin(at);
                    const float x=(w*.5f-radius)*signX+(radius-inset)*nx;
                    const float y=(h*.5f-radius)*signY+(radius-inset)*ny;
                    const auto normal=Point(nx*expand,ny*expand,std::sin(t));
                    row.push_back(value({cx+x,cy0+y,height0},normal,x/w+.5f,y/h+.5f,material.mat));
                }
            }
            if(!last.empty())for(int i=0;i<count;i++){
                int j=(i+1)%count;
                tri(last[i],row[i],row[j],shell);tri(last[i],row[j],last[j],shell);
            }
            if(front||last.empty()){
                auto center=value({cx,cy0,height0},{0,0,front?1.f:-1.f},.5f,.5f,material.mat);
                auto back=shell;back.print=reverse;
                for(int i=0;i<count;i++)tri(center,row[i],row[(i+1)%count],front?material:back);
            }
            std::swap(last,row);
        };
        const int rings=spec.preview?3:8;
        for(int i=0;i<=rings;i++){
            float t=Pi*.5f*(float(i)/rings-1.f);
            ring(t,z-depth+backB+backB*std::sin(t),false);
        }
        for(int i=0;i<=rings;i++){
            float t=Pi*.5f*i/rings;
            ring(t,z-b+b*std::sin(t),i==rings);
        }
    }
    // Sweep a rounded raised lip around the controls. Only this perimeter
    // comes close to its mate when shut, leaving the two LCD planes recessed.
    void rim(float radius,float root,Coating coat){
        struct Profile {float inset,z,angle;};
        const Profile shape[]={{.34f,-1.24f,-.35f},{.08f,-.62f,-.12f},{0,.36f,0},
            {.07f,.83f,.4f},{.29f,1.07f,1.08f},{.56f,rimHeight,1.57f},
            {.85f,1.07f,2.08f},{1.06f,.8f,2.72f},{1.24f,-.22f,3.14f}};
        std::vector<Vertex> previous,row;
        const int steps=spec.preview?6:22;
        for(const auto &p:shape){
            row.clear();
            for(int q=0;q<4;++q){
                const float side=q==0||q==3?1.f:-1.f;
                const bool nearHinge=(q<2)==top;
                const float rad=nearHinge?root:radius;
                const float cy0=(nearHinge?rad:d.reach()-rad)*(top?-1.f:1.f);
                for(int i=0;i<=steps;++i){
                    const float theta=(q+float(i)/steps)*Pi*.5f;
                    const float u=std::cos(theta),v=std::sin(theta);
                    const float length=rad-p.inset;
                    const float x=(d.width*.5f-rad)*side+length*u;
                    row.push_back(value({x,cy0+length*v,p.z},
                        {u*std::cos(p.angle),v*std::cos(p.angle),std::sin(p.angle)},0,0,coat.mat));
                }
            }
            if(!previous.empty())for(size_t i=0;i<row.size();++i){
                const auto j=(i+1)%row.size();
                tri(previous[i],row[i],row[j],coat);tri(previous[i],row[j],previous[j],coat);
            }
            previous.swap(row);
        }
    }
    void barrel(float left,float right,float radius,float fillet,Coating coat){
        const int arcs=spec.preview?20:56;
        auto vertex=[&](float x,float rad,float a,float tilt){
            const float c=std::cos(a),z=std::sin(a),slope=std::cos(tilt);
            return value({x,rad*c,hingeOffset+rad*z},{std::sin(tilt),c*slope,z*slope},0,0,coat.mat);
        };
        // Round both ends, including the exposed axle caps seen edge-on.
        for(int i=0;i<arcs;++i){
            const float a=i*2*Pi/arcs,b=(i+1)*2*Pi/arcs;
            Vertex u=vertex(left,0,a,-Pi*.5f),v=u;
            auto bridge=[&](float x,float rad,float tilt){
                const auto p=vertex(x,rad,a,tilt),q=vertex(x,rad,b,tilt);
                tri(u,v,p,coat);tri(v,q,p,coat);
                u=p;v=q;
            };
            for(int sign:{-1,1})for(int n=0;n<=5;++n){
                const float t=((sign<0?n-5:n)*Pi)/10;
                const float x=sign<0?left+fillet:right-fillet;
                bridge(x+std::sin(t)*fillet,radius-fillet+fillet*std::cos(t),t);
            }
            bridge(right,0,Pi*.5f);
        }
    }
    void hotspot(int id,float x,float y,float z,float w,float h){
        const auto p=project({x,y,z}),right=project({x+w,y,z}),bottom=project({x,y+h,z});
        auto dst=QPointF(p.x()/width,p.y()/height);
        const float pw=std::hypot(right.x()-p.x(),right.y()-p.y());
        const float ph=std::hypot(bottom.x()-p.x(),bottom.y()-p.y());
        picks.push_back({id,dst,pw/width,ph/height,std::atan2(right.y()-p.y(),right.x()-p.x())*180/Pi});
    }
    void screen(int id,float cx,float centerY,float z,float w,float h){
        std::array<Vertex,4> v{};
        QPolygonF xy;
        for(int i=0;i<4;i++){
            const int u=(i==1||i==2),t=i>1;
            auto p=value({cx+(u-.5f)*w,centerY+(t-.5f)*h,z},{0,0,1},float(u),float(t),Screen);
            xy<<QPointF(p.x/width,p.y/height);v[i]=p;
        }
        if((v[1].x-v[0].x)*(v[3].y-v[0].y)<=(v[1].y-v[0].y)*(v[3].x-v[0].x))return;
        const QPolygonF unit{{0,0},{1,0},{1,1},{0,1}};
        result->visible[id]=QTransform::quadToQuad(unit,xy,result->plane[id]);
        const Coating lcd{Qt::black,Screen,id?24:25};
        tri(v[0],v[1],v[2],lcd);tri(v[0],v[2],v[3],lcd);
    }
    std::shared_ptr<Frame> finish(){
        for(const auto &k:picks){
            int x=qRound(k.center.x()*width),y=qRound(k.center.y()*height);
            if(x<0||y<0||x>=width||y>=height)continue;
            const int id=result->ids.constScanLine(y)[x];
            if(id==255||id>=24)continue;
            result->targets.push_back(QVariantMap{{"id",k.id},{"x",k.center.x()},{"y",k.center.y()},
                {"w",k.w},{"h",k.h},{"tilt",k.tilt}});
        }
        if(width>spec.width)result->housing=image.scaled(spec.width,spec.height,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        else result->housing=image;
        return result;
    }
};

int Frame::hit(QPointF p) const {
    const int x=int(p.x()*ids.width()),y=int(p.y()*ids.height());
    if(!ids.valid(x,y))return -1;
    int value=ids.constScanLine(y)[x];
    if(value==24)return 24;
    if(value==25)return -1;
    qreal best=value>=16&&value<=23?3.0:.53;
    int found=value<24?value:-1;
    for(const auto &item:targets){
        const auto k=item.toMap();int id=k["id"].toInt();
        if(value<16&&value!=id)continue;
        qreal dx=(p.x()-k["x"].toDouble())/std::max(.012,k["w"].toDouble());
        qreal dy=(p.y()-k["y"].toDouble())/std::max(.012,k["h"].toDouble());
        if(dx*dx+dy*dy<best){best=dx*dx+dy*dy;found=id;}
    }
    return found;
}
QPointF Frame::touch(QPointF p) const {
    auto v=plane[1].inverted().map(p);
    return {std::clamp(v.x()*320.,0.,319.999),std::clamp(v.y()*240.,0.,239.999)};
}

namespace {
const QColor black("#080b10");
const QColor rubber("#23262d");
const QColor steel("#929ba4");
const QColor grey("#575f65");
const QColor pearl("#f5f7fa");
struct Paint {
    QImage texture;
    QPainter p;
    float factor;
    Paint(float w,float h,QColor color,float scale,float y=0,float x=0):
        texture(int(w*scale+.5f),int(h*scale+.5f),QImage::Format_RGB32),p(),factor(scale){
        texture.fill(color);
        p.begin(&texture);
        p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::TextAntialiasing);
        p.scale(texture.width()/w,texture.height()/h);p.translate(w*.5f-x,h*.5f-y);
    }
    QColor ink(QColor c){return c.lightness()<140?QColor("#ccd4db"):QColor("#42494d");}
    void rect(float x,float y,float w,float h,float r,const QBrush &color){
        p.setPen(Qt::NoPen);p.setBrush(color);p.drawRoundedRect(QRectF(x-w/2,y-h/2,w,h),r,r);
    }
    void circle(float x,float y,float r,const QBrush &c){
        p.setPen(Qt::NoPen);p.setBrush(c);p.drawEllipse(QPointF(x,y),r,r);
    }
    void glow(float x,float y,float r,float dark=.56f){
        QRadialGradient g(x,y,r);
        g.setColorAt(0,QColor(0,0,0,int(255*dark)));
        g.setColorAt(.70,QColor(0,0,0,int(220*dark)));
        g.setColorAt(1,Qt::transparent);
        circle(x,y,r,g);
    }
    void word(float x,float y,float height,QString s,QColor color,int weight=600){
        QFont f("Arial");f.setPixelSize(100);f.setWeight(QFont::Weight(weight));
        QPainterPath path;path.addText(QPointF(),f,s);
        const auto bb=path.boundingRect();
        if(bb.height()<.01)return;
        p.save();p.translate(x,y);p.scale(height/bb.height(),height/bb.height());
        p.translate(-bb.center());p.fillPath(path,color);p.restore();
    }
    void screw(float x,float y,float r,QColor base){
        circle(x,y+.09f,r+.18f,mix(base,pearl,.23f));
        circle(x,y,r+.09f,mix(base,black,.7f));
        circle(x,y,r,base);
    }
    void holes(float x,float y,int rows=5,float step=2.f){
        for(int i=0;i<rows;i++)for(int j=0;j<rows;j++){
            float a=i-rows/2.f+.5f,b=j-rows/2.f+.5f;
            if(a*a+b*b>=(rows*.51f)*(rows*.51f))continue;
            const float px=x+step*a,py=y+step*b;
            circle(px,py+.13f,.64f,QColor(180,190,206,95));
            circle(px,py,.6f,QColor("#060709"));
            circle(px-.1f,py-.1f,.38f,Qt::black);
        }
    }
    void lens(float x,float y,float r){
        circle(x,y+.08f,r*1.13f,steel);
        circle(x,y,r*1.11f,black);
        QRadialGradient g(x,y,r);
        g.setColorAt(0,QColor("#080918"));g.setColorAt(.37,QColor("#13141f"));g.setColorAt(.55,QColor("#41628d"));
        g.setColorAt(.7,QColor("#102331"));g.setColorAt(.9,QColor("#05060b"));g.setColorAt(1,QColor("#3d4253"));
        circle(x,y,r,g);
        circle(x-.24f*r,y-.43f*r,.15f*r,QColor(184,223,255,210));
    }
    const QImage *end(){p.end();return &texture;}
};

struct Model {
    Raster &r;
    const Spec &s;
    const int m;
    const Dim d;
    const bool slab,two,small,modern;
    const QColor shell,inner,ink,key,trim;
    const Layout k;
    const float w,h,radius,upperY,lowerY,tex;
    Model(Raster &raster):
        r(raster),s(r.spec),m(s.model),d(r.d),slab(m==2),two(m==5),small(m==0||m==3),modern(m>=3),
        shell(s.shell),inner(s.inner),ink(inner.lightness()>153?QColor("#3c4650"):QColor("#c8d1e0")),
        key(mix(inner,black,.18f)),trim(mix(shell,black,.50f)),k(layout[m]),w(d.width),h(d.depth),
        radius(m==0?5.2f:slab?12.f:m==3?8.5f:two?8.f:11.f),
        upperY(k.upper),lowerY(k.lower),
        tex(s.preview?5.f:std::clamp(r.scale*1.2f,9.f,24.f)){}
    void button(float x,float y,float diameter,float lift,int id,QColor base,QString label={},QColor accent=Qt::transparent){
        float rr=diameter*.5f;
        r.block({x,y,.26f,diameter+1.45f,diameter+1.45f,.48f,rr+.725f,.14f},{mix(inner,black,.55f),Satin});
        r.block({x,y,.38f,diameter+.66f,diameter+.66f,.45f,rr+.33f,.15f},{black,Rubber,id});
        Paint face(diameter,diameter,base,tex*1.5f);
        QLinearGradient shine(0,-rr,0,rr);
        shine.setColorAt(0,QColor(255,255,255,58));shine.setColorAt(.32,QColor(255,255,255,11));
        shine.setColorAt(.73,QColor(0,0,0,8));shine.setColorAt(1,QColor(255,255,255,20));
        face.circle(0,0,rr,shine);
        if(!label.isEmpty())face.word(0,0,diameter*.38f,label,accent.alpha()?accent:ink,700);
        r.block({x,y,lift,diameter,diameter,lift+.06f,rr,.62f},{base,Satin,id,face.end()});
        r.hotspot(id,x,y,lift,diameter,diameter);
    }
    void stick(float x,float y,float rr,int base){
        bool nub=base==20;
        r.block({x,y,.16f,2*rr+1.3f,2*rr+1.3f,.6f,rr+.65f,.14f},{mix(inner,pearl,.13f),Satin});
        r.block({x,y,.32f,rr*2,rr*2,.55f,rr,.15f},{black,Rubber,base});
        const float a=nub?rr*.88f:rr*.805f, z=nub?1.7f:2.28f;
        QColor c(nub?"#9b9da1":"#989fa4");
        Paint cap(a*2,a*2,c,tex);
        QRadialGradient grad(-.22f*a,-.22f*a,1.34f*a);
        grad.setColorAt(0,nub?QColor("#cccccf"):QColor("#7b828a"));
        grad.setColorAt(.65,nub?QColor("#929799"):QColor("#a7adb1"));
        grad.setColorAt(.71,QColor("#bbc1c5"));grad.setColorAt(1,QColor("#797d85"));
        cap.circle(0,0,a,grad);
        if(nub)for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)cap.circle(i*.74f,j*.74f,.12f,QColor(0,0,0,40));
        r.block({x,y,z,2*a,2*a,z-.15f,a,.82f},{c,Rubber,base,cap.end()});
        for(int i=0;i<4;i++){
            float px[]={.47f,-.47f,0,0},py[]={0,0,-.47f,.47f};
            r.hotspot(base+i,x+px[i]*a,y+py[i]*a,z,a*.86f,a*.86f);
        }
    }
    void dpad(float x,float y,float sizeScale){
        const float arm=6.8f*sizeScale,length=9.6f*sizeScale;
        const QColor capColor=two?shell:key;
        for(int i=0;i<4;++i){
            const float dx[]={1,-1,0,0},dy[]={0,0,-1,1};
            float cx=x+dx[i]*(length*.53f),cy=y+dy[i]*(length*.53f);
            float a=i<2?length:arm,b=i<2?arm:length;
            r.block({cx,cy,.37f,a+1.1f,b+1.1f,.62f,1.05f,.25f},{black,Rubber,i+4});
        }
        for(int i=0;i<4;++i){
            const float dx[]={1,-1,0,0},dy[]={0,0,-1,1};
            float cx=x+dx[i]*(length*.53f),cy=y+dy[i]*(length*.53f);
            float a=i<2?length:arm,b=i<2?arm:length;
            Paint cap(a,b,capColor,tex);
            cap.rect(dx[i]*2.1f,dy[i]*2.1f,i<2?3.8f:.75f,i<2?.75f:3.8f,.34f,two?inner:ink);
            r.block({cx,cy,2.15f,a,b,2,1.f,.45f},{capColor,Satin,i+4,cap.end()});
            r.hotspot(4+i,x+dx[i]*length*.73f,y+dy[i]*length*.73f,2.15f,arm,arm);
        }
        r.block({x,y,2.20f,arm,arm,1.9f,.55f,.22f},{capColor,Satin,4});
    }
    void display(bool upper){
        int panel=upper?0:1;
        const float sy=upper?upperY:lowerY,screenWidth=upper?d.upper:d.lower;
        const float margin=upper?(slab?1.4f:2.5f):1.45f;
        const auto bezel=upper||slab?QColor("#0b0c0f"):mix(inner,black,.45f);
        r.block({0,sy,.31f,screenWidth+margin*2+.7f,d.lcd+margin*2+.65f,.67f,1.5f,.28f},
            {mix(bezel,pearl,.15f),Satin});
        r.block({0,sy,.55f,screenWidth+2*margin,d.lcd+2*margin,.51f,1.1f,.18f},{bezel,Glass});
        r.screen(panel,0,sy,.61f,screenWidth,d.lcd);
    }
    void lid(){
        r.top=true;
        const float bh=d.reach(),mid=-bh*.5f,wide=w;
        const float dep=d.lidDepth();
        const float root=two?radius:2.45f;
        Paint cover(wide,bh,two?inner:shell,tex,mid);
        QLinearGradient sheen(-w*.5,mid-bh*.5,w*.5,mid+bh*.5);
        sheen.setColorAt(0,QColor(242,248,255,88));sheen.setColorAt(.17,QColor(240,245,255,14));
        sheen.setColorAt(.58,QColor(0,0,0,27));sheen.setColorAt(.8,QColor(230,248,255,43));
        sheen.setColorAt(1,QColor(255,255,255,5));
        cover.rect(0,mid,w,bh,0,sheen);
        if(two){
            for(float x=-w;x<w;x+=1.f){
                cover.p.setPen(QPen(QColor(0,0,0,64),.26));
                cover.p.drawLine(QPointF(x,0),QPointF(x+bh*.55f,-bh));
                cover.p.setPen(QPen(QColor(242,248,255,28),.25));
                cover.p.drawLine(QPointF(x+.27f,0),QPointF(x+bh*.55f+.27f,-bh));
            }
        }
        r.block({0,mid,-.87f,wide,bh,dep-.87f,radius,.32f,root,m==0?1.15f:2.35f},
                {shell,two?Satin:Metallic},cover.end());
        r.block({0,mid,-.64f,wide-.28f,bh-.45f,.78f,radius-.13f,.22f,root},{trim,Satin});
        QColor face=m==0||two?QColor("#101216"):m==4?shell:inner;
        Paint texTop(wide,bh,face,tex,mid);
        QLinearGradient gradient(-w/2,-h,w/2,0);
        gradient.setColorAt(0,QColor(238,247,255,m==0||two?42:20));
        gradient.setColorAt(.44,QColor(255,255,255,3));gradient.setColorAt(.75,QColor(0,0,0,24));
        gradient.setColorAt(1,QColor(230,244,255,14));texTop.rect(0,mid,wide,bh,0,gradient);
        if(!two){
            for(int sign:{-1,1}){
                float x=sign*(w*.417f);
                texTop.holes(x,upperY,5,small?1.8f:2.08f);
                texTop.screw(sign*(w*.39f),mid-bh*.433f,1.12f,face);
                texTop.screw(sign*(w*.41f),mid+bh*.43f,1.05f,face);
                texTop.rect(sign*w*.38f,mid-bh*.37f,3.5f,1.25f,.51f,mix(face,black,.32f));
            }
            const float camY=mid-bh*.447f;
            texTop.lens(0,camY,1.82f);
            texTop.circle(6.2f,camY,.8f,black);
            if(modern)texTop.circle(-5.4f,camY,1.28f,mix(face,black,.70f));
            texTop.word(w*.473f,upperY-15,1.5f,"3D",texTop.ink(face));
            if(m==0||m==1)texTop.word(w*.47f,upperY+15,1.0f,"OFF",texTop.ink(face));
        }
        r.block({0,mid,0,wide-.65f,bh-.7f,1.15f,radius-.37f,.55f,root},{face,two||m==0?Glass:Metallic,-1,texTop.end()});
        r.rim(radius,root,{two?inner:face,Satin});
        display(true);
        if(!two)for(int sign:{1,-1}){
            if(sign<0&&!modern)continue;
            const float x=sign*(w*.5f-.93f);
            r.block({x,upperY,1.18f,2.03f,23,3.04f,1,.32f},{black,Rubber});
            const float y=upperY+(sign==1?7:-2);
            r.block({x,y,1.32f,2.45f,5.3f,3.68f,.88f,.38f},{mix(inner,pearl,.19f),Satin});
            for(int i=-1;i<=1;++i)
                r.block({x+sign*.97f,y+i*.97f,1.15f,.6f,.27f,2.89f,.1f,.08f},{trim,Satin});
        }
        // Real rear casing and two camera rings become visible from the back or when closed.
        if(!two)for(int sign:{-1,1}){
            const float x=sign*17.5f,y=mid-bh*.427f;
            r.block({x,y,-dep+.25f,5.2f,5.2f,.29f,2.6f,.11f},{trim,Chrome});
            r.block({x,y,-dep+.08f,4.25f,4.25f,.15f,2.12f,.06f},{black,Glass});
            r.block({x,y,-dep+.02f,2.25f,2.25f,.12f,1.1f,.05f},{QColor("#13233b"),Glass});
        }
        r.top=false;
    }

    void hinge(){
        const float end=two?w*.369f:w*.5f-.15f;
        const float joint=end-(two?14.8f:small?13.2f:14.5f);
        const float rad=d.barrelRadius;
        const float crown=hingeOffset+rad;
        const QColor main=two?inner:m==0?shell:inner;
        const QColor sleeve=mix(main,black,.17f);
        // The fixed axle and the lid's rigid rotation share a centerline.
        r.barrel(-joint,joint,rad,.52f,{main,Metallic});
        for(int sign:{-1,1}){
            const int shoulder=sign<0?9:8,extra=sign<0?14:15;
            auto shaft=[&](float start,float stop,float radius0,float fillet,Coating coat){
                if(sign<0)r.barrel(-stop,-start,radius0,fillet,coat);
                else r.barrel(start,stop,radius0,fillet,coat);
            };
            shaft(joint-.65f,joint+.98f,rad-.22f,.13f,{black,Rubber});
            shaft(joint+.30f,end,rad-.05f,two?1.85f:1.08f,{main,Metallic,two?-1:shoulder});
            shaft(end-.13f,end+.02f,rad*.58f,.055f,{sleeve,Satin});
            if(!two)shaft(end,end+.09f,rad*.48f,.04f,{main,Metallic});

            // Rear shoulder keys sit below the axis. In the mapping diagram
            // only, expose labeled touch targets on top of the hinge.
            const float x=sign*(w*.5f-8.1f),zx=x-sign*15;
            const float rest=-d.lidDepth()-.38f;
            // A filleted saddle joins the pivot to the rear chassis. On the
            // New 2DS XL the hinge stops short of both shoulder controls.
            const float seat=sign*(end-7.6f);
            r.block({seat,-rad*.19f,-rad*.43f,14.2f,rad*1.55f,d.lidDepth()+2.f,
                     2.45f,1.63f},{sleeve,Satin});
            r.block({x,-rad*.23f,rest,14,rad*1.5f,d.baseDepth()+rest-.7f,1.8f,.72f},
                    {trim,Satin,shoulder});
            if(modern)r.block({zx,-rad*.23f,rest,12,rad*1.5f,d.baseDepth()+rest-.9f,1.3f,.75f},
                              {trim,Satin,extra});
            if(s.mapping){
                auto tag=[&](float cx,int id,const QString &name){
                    Paint label(12,5,trim,tex);label.word(0,0,2.1f,name,pearl);
                    r.block({cx,0,crown+.5f,12,5,1.7f,1.5f,.53f},{trim,Satin,id,label.end()});
                    r.hotspot(id,cx,0,crown+.5f,12,5);
                };
                tag(x,shoulder,sign<0?"L":"R");
                if(modern)tag(zx,extra,sign<0?"ZL":"ZR");
            }else if(!two)r.hotspot(shoulder,x,0,crown,11,6);
        }
        if(two){
            Paint panel(11,5,inner,tex*1.7f);panel.lens(0,0,1.63f);panel.circle(4,0,.53f,black);
            r.block({0,0,crown+.06f,11,5,1.2f,2,.35f},{inner,Satin,-1,panel.end()});
        }else if(!s.mapping){
            r.block({w*.5f-7,0,crown+.10f,m==0?3.5f:1.6f,1.45f,.45f,.68f,.2f},{QColor("#74d2ed"),Lamp});
        }
    }

    void sideControls(float full,float depth){
        if(!modern||two){
            const float y=slab?-20:two?17:24;
            r.block({-w*.5f+.51f,y,-3.2f,1.2f,20,2.4f,.56f,.23f},{black,Rubber});
            r.block({-w*.5f+.39f,y-2,-3.14f,1.59f,7,2.59f,.69f,.31f},{two?shell:key,Satin});
        }
        if(!modern){
            const int side=slab?1:-1;
            const float x=side*(w*.5f-.7f), y=slab?10:full*.72f;
            r.block({x,y,-3.68f,1.6f,26.f,6.3f,.79f,.5f},{trim,Rubber});
            r.block({x+side*.12f,y,-3.94f,1.55f,25.5f,5.76f,.74f,.33f},{shell,Satin});
        }
        if(!modern&&!slab){
            r.block({w*.5f-.51f,26,-3.2f,1.2f,11,2.2f,.52f,.27f},{black,Rubber});
            r.block({w*.5f-.42f,26,-3.08f,1.45f,6.4f,2.3f,.68f,.3f},{key,Satin});
        }
        if(slab)return;
        const float lip=full-.33f;
        if(modern&&!two)
            r.block({-w*.299f,lip,-4.4f,38,.92f,4.5f,.45f,.30f},{black,Rubber});
        else if(two){
            r.block({-w*.278f,lip,-3.8f,48,.94f,5.75f,.43f,.3f},{black,Rubber});
            r.block({-w*.278f,lip+.14f,-4.05f,47.3f,.89f,5.2f,.42f,.29f},{inner,Satin});
        }
        const float jack=two?40.f:m==3?7.f:0.f;
        r.block({jack,lip,-depth*.36f,5.8f,.93f,5.4f,.42f,.25f},{trim,Metallic});
        r.block({jack,lip+.12f,-depth*.41f,4.13f,.94f,4.07f,.46f,.22f},{black,Rubber});
    }
    void lower(){
        const float full=d.reach(),mid=slab?0:full*.5f;
        const float depth=d.baseDepth(),root=slab?10.f:two?radius:4.2f;
        float dx=-k.crossX,dy=k.crossY;
        float sx=k.padX,sy=k.padY;
        float ax=k.abX,ay=k.abY;
        float size=k.keySize,gap=k.gap;
        const float startY=k.stY,startX=k.stX;
        float stickX=k.cX,stickY=k.cY;
        float corner=slab?10:radius;
        Paint rear(w,full,slab||two?inner:shell,tex,mid);
        auto rearInk=slab||two?inner:shell;
        for(int side:{-1,1}){
            for(float offset:{-.35f,.35f}){
                const float yy=mid+full*offset;
                rear.screw(side*(w*.43f),yy,1.6f,mix(rearInk,black,.62f));
                rear.rect(side*w*.43f,yy,1.8f,.35f,.14f,black);
                rear.rect(side*w*.43f,yy,.35f,1.8f,.14f,black);
            }
            if(two||slab)rear.lens(side*(two?7.6f:16.3f),mid-full*.394f,2.28f);
            rear.rect(side*w*.39f,mid+full*.425f,10.2f,2.54f,1.21f,mix(rearInk,black,.50f));
        }
        rear.p.setPen(QPen(mix(rearInk,black,.42f),.24));rear.p.setBrush(Qt::NoBrush);
        rear.p.drawRoundedRect(QRectF(-w*.39,mid-full*.315,w*.78,full*.68),2.6,2.6);
        const QColor backColor=two?inner:shell;
        if(!slab){
            const float rad=d.barrelRadius;
            const float peak=-d.lidDepth()-.08f;
            r.block({0,.3f,peak,w-1.4f,rad*2+.6f,depth+peak-.4f,rad*.86f,1.55f},{backColor,Satin});
        }
        r.block({0,mid,-3.05f,w,full,depth-3.05f,corner,.65f,root,m==0?1.54f:3.84f},
                {backColor,two?Satin:Metallic},rear.end());
        r.block({0,mid,-2.1f,w-.25f,full-.23f,1.55f,corner-.2f,.52f,root},{trim,Satin});
        r.block({0,mid,-.59f,w-.10f,full-.05f,1.8f,corner,.88f,root},{slab?shell:inner,Satin});
        float edge=slab?4.8f:two?2.82f:1.24f;
        Paint face(w-edge,full-edge,inner,tex,mid);
        QLinearGradient grad(-w*.46f,mid-h*.5f,w*.47f,mid+h*.5f);
        grad.setColorAt(0,QColor(225,235,255,24));grad.setColorAt(.42,QColor(245,248,255,4));
        grad.setColorAt(1,QColor(0,9,22,31));face.rect(0,mid,w,full,0,grad);
        if(!slab){
            QLinearGradient shade(0,3,0,9.7);
            shade.setColorAt(0,QColor(0,0,0,110));shade.setColorAt(.75,QColor(0,0,0,7));shade.setColorAt(1,Qt::transparent);
            face.rect(0,6,w,7,0,shade);
        }
        face.glow(sx,sy+.7f,12.2f);
        face.glow(-dx,dy+.35f,12.6f,.35f);
        if(modern)face.glow(stickX,stickY+.3f,5.3f);
        for(int i=0;i<4;++i){
            float x=ax+(i==0?gap:i==3?-gap:0.f),y=ay+(i==1?gap:i==2?-gap:0.f);
            face.glow(x,y+.6f,size*.76f,.87f);
        }
        if(slab){
            face.holes(-55,-47,5,2.3f);
            face.lens(0,-58.6f,1.48f);
            face.circle(4.1f,-58.1f,.56f,black);
            face.word(41.5f,51,1.52f,"POWER",ink);
            face.rect(52,57.5f,12,2.9f,1,black);
            face.rect(50,57.5f,6,2.1f,.82f,shell);
            face.word(38,57.5f,1.5f,"SLEEP",ink);
            face.screw(55,50.8f,2.25f,inner);
        }
        if(modern||slab){
            for(int i=0;i<2;i++){
                float x=startX,y=startY+i*8.4f;
                face.word(x+12.2f,y,1.60f,i?"SELECT":"START",ink);
                face.glow(x,y,4.3f);
            }
        }else{
            float y=k.home;
            face.word(w*.366f,h*.765f,1.48f,"POWER",ink);
            face.screw(w*.366f,h*.833f,3.68f,inner);
            face.rect(w*.44f,h*.80f,2.92f,1.55f,.5f,QColor("#23acff"));
            face.word(-w*.425f,h*.765f,1.33f,"MIC",ink);
            face.circle(-w*.424f,h*.807f,.56f,black);
            face.rect(0,y,k.stX*2+20.6f,6.2f,2.4f,trim);
        }
        if(!two)for(int sign:{-1,1}){
            face.screw(sign*(w*.443f),mid+full*.408f,1.05f,inner);
            if(!slab)face.screw(sign*(w*.447f),mid-full*.385f,.89f,inner);
        }
        if(!slab&&!two){
            float x=modern?35.f:39.f;
            face.circle(x,h*.917f,.51f,black);
        }
        r.block({0,mid,0,w-edge,full-edge,1.25f,corner-edge*.5f,.47f,root},
            {inner,m==0||m==4?Metallic:Satin,-1,face.end()});
        if(!slab) r.rim(radius,two?root:2.45f,{inner,Satin});
        sideControls(full,depth);
        if(slab)display(true);
        display(false);
        stick(sx,sy,9.26f,16);
        dpad(-dx,dy,.87f);
        if(modern)stick(stickX,stickY,3.55f,20);
        const QColor abxy[]={QColor("#e44339"),QColor("#efc73d"),QColor("#4275ee"),QColor("#83c039")};
        for(int i=0;i<4;i++){
            const int ids[]={0,1,10,11};
            const QString name[]={"A","B","X","Y"};
            const QColor base=m==3?abxy[i]:two?shell:key;
            const QColor letter=m==4?abxy[i]:m==3?mix(abxy[i],black,.43f):two?inner:ink;
            button(ax+(i==0?gap:i==3?-gap:0),ay+(i==1?gap:i==2?-gap:0),size,2.10f,ids[i],base,name[i],letter);
        }
        if(modern||slab)for(int i=0;i<2;++i){
            float y=startY+i*8.4f;int id=3-i;
            if(two){
                r.block({startX,y,.18f,7.2f,3.45f,.4f,1.7f,.18f},{black,Rubber,id});
                r.block({startX,y,1.17f,6.59f,2.88f,1.25f,1.4f,.51f},{shell,Satin,id});
                r.hotspot(id,startX,y,1.17f,7,3.9f);
            }else button(startX,y,4.89f,1.32f,id,key);
        }
        if(!modern&&!slab)for(int i:{-1,1}){
            Paint plate(20,5.42f,key,tex);
            int id=i<0?2:3;
            plate.word(0,0,1.75f,i<0?"SELECT":"START",ink);
            r.block({i*k.stX,k.home,.92f,18,5.42f,1.04f,.92f,.38f},{key,Satin,id,plate.end()});
            r.hotspot(id,i*k.stX,k.home,.92f,18,5.5f);
        }
        const float hy=k.home,hx=two?-w*.301f:0.f;
        const QColor home=two?shell:key;
        const float homeW=two?8.f:modern||slab?13.73f:20.f;
        Paint homeCap(homeW,5.5f,home,tex*1.5f);
        homeCap.p.setPen(QPen(two?inner:ink,.38));homeCap.p.setBrush(Qt::NoBrush);
        homeCap.p.drawPolygon(QPolygonF{{-2,0},{0,-1.7},{2,0},{1.37,0},{1.37,1.56},{-1.37,1.56},{-1.37,0}});
        r.block({hx,hy,.88f,homeW,5.5f,1.04f,2.7f,.38f},{home,Satin,-1,homeCap.end()});
        // Power, charging and wireless indicators along the front edge.
        for(int i=0;i<3;i++){
            const QColor light[]={QColor("#2eb4ff"),QColor("#7b4b29"),QColor("#f5aa22")};
            r.block({w*.376f-i*4.2f,mid+full*.5f-.02f,-4.3f,2.6f,1.14f,1.6f,.4f,.31f},{light[i],Lamp});
        }
        if(two)for(int sign:{-1,1})for(int j=0;j<2;++j)
            r.block({sign*62.f,mid+full*.5f,-5.24f-j*2.f,12,.95f,.9f,.42f,.26f},{black,Rubber});
        if(slab){
            for(int i:{-1,1}){
                const int id=i<0?9:8;
                r.block({i*54.f,-h*.493f,1,19,4,14,1.8f,.87f},{shell,Satin,id});
                r.hotspot(id,i*54.f,-h*.493f,1,18,4);
            }
        }
    }
};
}
std::shared_ptr<Frame> render(Spec spec){
    spec.model=std::clamp(spec.model,0,5);
    Raster r(spec);Model model(r);
    model.lower();
    if(spec.model!=2){model.hinge();if(!spec.mapping)model.lid();}
    return r.finish();
}
}
