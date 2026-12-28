#include "video.hpp"
#include <QPainter>
#include <QBuffer>
#include <wels/codec_api.h>
#include <algorithm>
namespace dl {
void Mailbox::put(QVideoFrame video){QMutexLocker guard(&lock);latest=std::move(video);}
QVideoFrame Mailbox::take(){QMutexLocker guard(&lock);return std::exchange(latest,QVideoFrame{});}
void Mailbox::clear(){put({});}
QImage Encoder::compose(const QImage &src,const QVariantMap &cfg,QPointF cursor,bool reduceDetail){
    if(src.isNull())return {};
    QRect crop=src.rect();
    auto zoom=qBound(1.,cfg.value("zoom",1).toDouble(),8.);
    if(cfg.value("region").toBool()){
        auto cut=QRect(cfg["left"].toInt(),cfg["top"].toInt(),cfg["cw"].toInt(),cfg["ch"].toInt());
        crop=crop.intersected(cut);
        if(crop.isEmpty())return {};
    }
    QSize base=crop.size();
    if(cfg["fillScreen"].toBool())base=QSize(400,240).scaled(base,Qt::KeepAspectRatio);
    const QSize size=(base/zoom).expandedTo({1,1});
    const bool inside=cursor.x()>=0 && cursor.y()>=0 && cursor.x()<1 && cursor.y()<1;
    const bool follow=cfg["follow"].toBool() && inside;
    // Cursor coordinates refer to the full source, while manual panning
    // spans the available travel within the selected region.
    const int dx=crop.width()-size.width(),dy=crop.height()-size.height();
    const int x=crop.x()+qBound(0,follow ? qRound(cursor.x()*src.width())-crop.x()-size.width()/2
                                      : qRound(dx*cfg.value("panX",50).toDouble()/100.),dx);
    const int y=crop.y()+qBound(0,follow ? qRound(cursor.y()*src.height())-crop.y()-size.height()/2
                                      : qRound(dy*cfg.value("panY",50).toDouble()/100.),dy);
    QImage out(400,240,QImage::Format_RGB32);
    out.fill(QColor("#0c0e14"));
    QSize dst=size.scaled(out.size(),Qt::KeepAspectRatio);
    dst=dst.expandedTo({1,1});
    QRect rect(QPoint((400-dst.width())/2,(240-dst.height())/2),dst);
    QPainter p(&out);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QRect source(QPoint(x,y),size);
    if(reduceDetail && dst.width()>=160 && dst.height()>=96){
        // The handheld accepts 400x240 only. Suppress high-frequency detail
        // on the PC during congestion, then overlay the cursor at full size.
        QImage small(dst*0.7,QImage::Format_RGB32);
        QPainter down(&small);
        down.setRenderHint(QPainter::SmoothPixmapTransform);
        down.drawImage(small.rect(),src,source);
        down.end();
        p.drawImage(rect,small);
    }else p.drawImage(rect,src,source);
    if(cfg.value("cursor",true).toBool()&&inside){
        QPointF dot(rect.x()+(cursor.x()*src.width()-x)*dst.width()/size.width(),
                    rect.y()+(cursor.y()*src.height()-y)*dst.height()/size.height());
        p.setPen(Qt::black);p.setBrush(Qt::white);p.drawEllipse(dot,3.,3.);
    }
    return out;
}
void Encoder::reset(){
    if(avc){avc->Uninitialize();WelsDestroySVCEncoder(avc);avc=nullptr;}
}
Encoder::~Encoder(){reset();}
QByteArray Encoder::encode(const QImage &image,bool h264,int quality){
    if(image.size()!=QSize(400,240))return {};
    QByteArray bytes;
    if(!h264){
        QBuffer buf(&bytes);
        buf.open(QIODevice::WriteOnly);
        if(!image.save(&buf,"JPEG",quality))return {};
        return bytes;
    }
    if(avc&&level!=quality)reset();
    if(!avc){
        if(WelsCreateSVCEncoder(&avc)!=0)return {};
        SEncParamExt param{};
        avc->GetDefaultParams(&param);
        param.iUsageType=CAMERA_VIDEO_REAL_TIME;
        param.iPicWidth=400;param.iPicHeight=240;param.fMaxFrameRate=25;
        param.iTargetBitrate=2000000; param.iRCMode=RC_OFF_MODE;
        param.uiIntraPeriod=1;param.iTemporalLayerNum=1;param.iSpatialLayerNum=1;
        param.iMultipleThreadIdc=1;param.bEnableFrameSkip=false;
        param.bEnableDenoise=false;param.bEnableBackgroundDetection=false;
        param.bEnableAdaptiveQuant=false;param.iEntropyCodingModeFlag=0;
        auto &layer=param.sSpatialLayers[0];
        layer.iVideoWidth=400;layer.iVideoHeight=240;layer.fFrameRate=25;
        layer.iSpatialBitrate=param.iTargetBitrate;layer.uiProfileIdc=PRO_BASELINE;
        layer.iDLayerQp=44-quality*3/10;
        if(avc->InitializeExt(&param)!=cmResultSuccess){reset();return {};}
        level=quality;
    }
    const auto rgb=image.convertToFormat(QImage::Format_RGB32);
    QByteArray planes(400*240*3/2,0);
    SSourcePicture src{};
    src.iColorFormat=videoFormatI420;src.iPicWidth=400;src.iPicHeight=240;
    src.iStride[0]=400;src.iStride[1]=src.iStride[2]=200;
    auto y=src.pData[0]=reinterpret_cast<unsigned char*>(planes.data());
    auto u=src.pData[1]=y+96000;
    auto v=src.pData[2]=u+24000;
    for(int row=0;row<240;row++){
        auto line=reinterpret_cast<const QRgb*>(rgb.constScanLine(row));
        for(int x=0;x<400;x++){
            int r=qRed(line[x]),g=qGreen(line[x]),b=qBlue(line[x]);
            *y++=static_cast<uchar>(16+((66*r+129*g+25*b+128)>>8));
            if(!((row|x)&1)){
                *u++=static_cast<uchar>(128+((-38*r-74*g+112*b+128)>>8));
                *v++=static_cast<uchar>(128+((112*r-94*g-18*b+128)>>8));
            }
        }
    }
    SFrameBSInfo info{};
    avc->ForceIntraFrame(true);
    if(avc->EncodeFrame(&src,&info)!=cmResultSuccess||info.eFrameType!=videoFrameTypeIDR)return {};
    for(int i=0;i<info.iLayerNum;++i){
        auto &l=info.sLayerInfo[i];
        for(int j=0,pos=0;j<l.iNalCount;++j){
            auto n=l.pNalLengthInByte[j];
            bytes.append(reinterpret_cast<const char*>(l.pBsBuf+pos),n);pos+=n;
        }
    }
    return bytes;
}
}
