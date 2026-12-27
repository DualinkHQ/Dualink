#pragma once
#include "packets.h"
#include <QImage>
#include <vector>

namespace dl::view {
class Decoder {
public:
    QImage decode(const Frame &f);
    void clear();

private:
    struct Reference {
        std::vector<qint16> dct;
        QSize size;
        int sampling = -1;
    };
    Reference history[2][2];
    QImage fields[2];
    QImage delta(const Frame &f);
};
}
