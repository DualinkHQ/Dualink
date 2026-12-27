#pragma once
#include <QByteArray>
#include <QPointF>
#include <QSizeF>
#include <array>
#include <functional>
#include <map>
#include <optional>

namespace dl::view {
constexpr int payload = 1444;
constexpr int audioBlock = 640;
constexpr int sampleRate = 32728;
constexpr int width(int panel) { return panel == 0 ? 400 : 320; }

enum Protocol { Compat, Reliable, Delta };

struct Options {
    int mode = Compat;
    int quality = 72;
    int mbps = 12;
    int priority = 0; // Top, bottom, top only, bottom only
    bool audio = true;
    bool wide = false;
    bool automatic = false;
};
QByteArray request(quint32 sequence, const Options *options, quint16 port);
bool lan(quint32 ipv4);

struct Input {
    quint16 buttons = 0;
    QPointF pad, stick; // Cartesian unit vectors, positive Y upwards
    std::optional<QPoint> touch;
    bool zl = false, zr = false;
};
QByteArray controls(Input input, bool modern);
std::optional<QPoint> touchAt(QPointF pos, QSizeF content);

struct Frame {
    int panel = 0;
    int scale = 0;
    bool wide = false, odd = false;
    Protocol protocol = Compat;
    int quality = 0, sampling = 0, count = 1;
    std::array<QByteArray, 3> segments;
    std::array<int, 3> rows{};
    qint64 started = 0;
    QSize size() const {
        return {scale >= 2 ? 120 : 240, width(panel) * (wide ? 2 : 1) / (scale == 3 ? 2 : 1)};
    }
};

class Packets {
public:
    std::function<bool(const Frame &)> frame;
    std::function<void(int, QByteArrayView, bool)> sound;
    std::function<void(const QByteArray &)> reply;
    std::function<void()> resync;
    quint64 dropped = 0, invalid = 0, repeated = 0, recovered = 0;
    int depth() const { return static_cast<int>(reorder.size()); }
    void consume(QByteArrayView packet, qint64 nowUs);
    void tick(qint64 nowUs);
    void reset();

private:
    struct Parts {
        std::array<QByteArray, 256> chunks;
        qint64 first = 0;
        int last = -1, highest = -1, received = 0;
        int flags = -1;
    };
    struct Channel {
        std::map<int, Parts> pending;
        int played = -1;
        qint64 lastUs = 0;
    };
    struct Strip {
        Frame packet;
        std::array<int, 3> missing{};
        bool trailing = false;
    };
    std::array<Channel, 2> channels;
    std::array<Strip, 2> strips;
    std::map<int, QByteArray> reorder;
    int connection = -1, next = 0, edge = 0, transport = -1, audioId = 0;
    bool v2 = false;
    qint64 lastAck = 0, hole = 0;
    void jpeg(QByteArrayView d, qint64 now);
    void reliable(QByteArrayView d, qint64 now);
    bool append(QByteArrayView d, qint64 now);
    void feedback(bool restart);
};
}
