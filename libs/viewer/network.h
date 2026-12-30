#pragma once
#include "audio.h"
#include "gamepad.h"
#include "recording.h"
#include <QHostAddress>
#include <QSet>
#include <atomic>

namespace dl::view {
enum Link { Offline, Listening, Starting, Live, NoTraffic, Retry, BadAddress, Busy, InvalidFormat };
struct Config {
    Options options;
    QHostAddress peer, local;
    QAudioDevice audioDevice;
    bool demo = false, modern = false, monitor = false, line = false, sendRequest = true;
    quint16 port = 8001;
};

struct Metrics {
    int top = 0, bottom = 0, losses = 0, invalid = 0, depth = 0;
    int quality = 0, protocol = -1;
    double mbps = 0, assembly = -1, decode = -1;
};

class Receiver : public QThread {
public:
    ~Receiver() override;
    void connectTo(Config cfg);
    void disconnectFromPeer();
    void disarm();
    bool hasFrames() const;
    Images frames() const;
    Metrics stats() const;
    void setBindings(const Bindings &replacement);
    void setModern(bool modern);
    void setQuality(int quality, int mbps, bool automatic);
    bool canRequest() const { return isRunning() && config.sendRequest && !config.demo; }
    void control(int id, bool down);
    void press(int key, bool down);
    void tap(QPointF pos, QSizeF size, bool down);
    void setArmed(bool on);
    std::atomic_bool gamepad{false}, armed{false}, inputFailed{false};
    std::atomic_uint32_t buttons{0};
    std::atomic_int volume{65}, link{Offline}, sound{Disabled};
    std::atomic_uint64_t changed{0};
    Recording movie;

private:
    void run() override;
    Config config;
    mutable QMutex guard;
    Images pictures;
    Metrics values;
    Bindings mapping;
    struct Quality { int value, mbps; bool automatic; };
    std::optional<Quality> pendingQuality;
    QSet<int> held, pendingKeys;
    quint32 pointer = 0, pendingButtons = 0;
    std::optional<QPoint> touch, pendingTouch;
    std::atomic_uint64_t releases{0};
};
}
