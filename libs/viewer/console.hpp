#pragma once
#include <QImage>
#include <QColor>
#include <QTransform>
#include <QVariantList>
#include <array>
#include <memory>

namespace dl::console {
struct Spec {
    int model=4;
    QColor shell{"#235596"},inner{"#223e63"};
    double angle=154,yaw=-7,pitch=17,zoom=1;
    int width=800,height=720;
    bool preview=false,mapping=false,fitWindow=false;
};
struct Frame {
    QImage housing,ids;
    std::array<QTransform,2> plane;
    std::array<bool,2> visible{};
    QVariantList targets;
    int hit(QPointF p) const;
    QPointF touch(QPointF p) const;
};
std::shared_ptr<Frame> render(Spec s);
}
