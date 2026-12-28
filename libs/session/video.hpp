#pragma once
#include <QImage>
#include <QMutex>
#include <QVideoFrame>
#include <QVariantMap>
#include <memory>
class ISVCEncoder;
namespace dl {
struct Mailbox {
    void put(QVideoFrame video);
    QVideoFrame take();
    void clear();
private:
    QMutex lock;
    QVideoFrame latest;
};
class Encoder {
    ISVCEncoder *avc=nullptr;
    int level=0;
public:
    ~Encoder();
    void reset();
    static QImage compose(const QImage &input,const QVariantMap &cfg,QPointF cursor,bool reduceDetail=false);
    QByteArray encode(const QImage &image,bool h264,int quality);
};
}
