#include "demo.h"
#include "packets.h"
#include <QBuffer>
#include <QPainter>
#include <QUdpSocket>
#include <cmath>

namespace dl::view {
namespace {
void island(QPainter &p, int x, int y, int rx, int ry) {
    p.setPen(Qt::NoPen);
    for (int dy = -ry; dy <= ry; dy += 3) {
        const double t = double(dy) / ry;
        const int half = int(rx * std::sqrt(std::max(0., 1. - t*t)));
        const int cx = x + qRound(7 * std::sin(.12 * dy) + 3 * std::cos(.24 * dy));
        p.fillRect(cx - half - 9, y + dy - 7, half * 2 + 18, 18, QColor("#5cdacf"));
        p.fillRect(cx - half - 5, y + dy - 4, half * 2 + 10, 11, QColor("#ffe2a1"));
        p.fillRect(cx - half, y + dy, half * 2, 5, QColor("#61c870"));
    }
    p.setBrush(QColor("#249977"));
    p.drawEllipse(QPoint(x, y), rx * 2 / 3, ry / 2);
    p.setBrush(QColor("#217b72"));
    p.drawEllipse(QPoint(x + 3, y + 4), rx / 3, ry / 3);
}

void aircraft(QPainter &p, int x, int y) {
    p.save();
    p.translate(x, y);
    p.fillRect(-96, 2, 94, 2, QColor("#89ffffff"));
    p.fillRect(-83,-3, 75, 1, QColor("#60ffffff"));
    p.setPen(QPen(QColor("#102956"), 1.5));
    p.setBrush(QColor("#f75636"));
    p.drawPolygon(QPolygon{{-23,0},{-27,-10},{-20,-10},{-14,-3},{9,-3},{13,0},{13,5},{-10,4}});
    p.setBrush(QColor("#fdf1d3"));
    p.drawPolygon(QPolygon{{-3,-3},{1,-8},{7,-8},{10,-3}});
    p.drawPolygon(QPolygon{{7,0},{-6,13},{-15,13},{-8,0}});
    p.fillRect(-14,10,10,2,QColor("#ef4b38"));
    p.fillRect(12,-1,3,5,QColor("#fcb34d"));
    p.fillRect(15,-7,2,16,QColor("#fcfcff"));
    p.restore();
}
}

QImage pattern(int panel, int tick) {
    static const QImage sky(":/qt/qml/Dualink/Viewer/sky.png");
    QImage img(width(panel), 240, QImage::Format_RGB32);
    img.fill(QColor("#228ad4"));
    QPainter p(&img);
    if (!panel) {
        p.drawImage(0, 0, sky);
        for (int i = 0; i < 32; ++i) {
            int x = (i * 31 + (tick / 2) % 27) % 300 + 35;
            int y = 177 + i * 19 % 62;
            if ((i * 11 + tick) % 17 < 5) p.fillRect(x, y, 6, 1, QColor("#e7fdff"));
        }
        aircraft(p, 202 + qRound(35 * std::sin(tick * .022)), 90 + qRound(13 * std::cos(tick * .061)));
    } else {
        for (int i = 0; i < 320; i += 24) p.fillRect(i, 0, 1, 240, QColor("#248fd8"));
        for (int i = 0; i < 240; i += 24) p.fillRect(0, i, 320, 1, QColor("#248fd8"));
        island(p, 15, 120, 52, 60);
        island(p, 80, 97, 23, 16);
        island(p, 224, 42, 40, 40);
        island(p, 262, 55, 22, 22);
        island(p, 290, 167, 37, 57);
        island(p, 170, 212, 18, 14);
        island(p, 90, 254, 56, 29);
        for (int i = 0; i <= 24; ++i) {
            p.setBrush(i == 0 || i == 24 ? QColor("#ffb63e") : QColor("#ffffff"));
            p.setPen(QPen(QColor("#1359a4"), 1));
            int r = i == 0 || i == 24 ? 6 : 2;
            p.drawEllipse(QPoint(48 + i * 9, 184 - i * 5), r, r);
        }
        p.translate(48 + (tick % 360) * .6, 184 - (tick % 360) / 3.);
        p.rotate(-29);
        p.setBrush(QColor("#ff6437"));
        p.setPen(QPen(QColor("#fdf6eb"), 2));
        p.drawPolygon(QPolygon{{-10,-9},{12,0},{-10,9},{-5,0}});
        p.resetTransform();
    }
    // Keep the demo watermark embedded in the frame, even on a fontless CI host.
    constexpr unsigned letters[4][7] = {
        {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31},
        {17,27,21,21,17,17,17}, {14,17,17,17,17,17,14}
    };
    p.fillRect(10, 10, 58, 24, QColor("#14294c"));
    for (int i = 0; i < 4; ++i)
        for (int y = 0; y < 7; ++y)
            for (int x = 0; x < 5; ++x)
                if (letters[i][y] & (16u >> x))
                    p.fillRect(16 + i * 12 + x * 2, 15 + y * 2, 2, 2, Qt::white);
    return img;
}

void simulate(QUdpSocket &sender, quint16 port, int panel, int tick) {
    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    pattern(panel, tick).transformed(QTransform().rotate(90)).save(&buffer, "JPEG", 90);
    const auto &data = buffer.data();
    for (int offset = 0; offset < data.size(); offset += payload) {
        QByteArray packet;
        packet.append(char(tick)).append(char((panel ? 0 : 1) | (offset + payload >= data.size() ? 16 : 0)));
        packet.append(char(2)).append(char(offset / payload));
        packet += data.mid(offset, payload);
        sender.writeDatagram(packet, QHostAddress::LocalHost, port);
    }
}
}
