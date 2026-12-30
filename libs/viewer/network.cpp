#include "network.h"
#include "decoder.h"
#include "demo.h"
#include "gamepad.h"

#include <QElapsedTimer>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QTcpSocket>
#include <QTimer>
#include <QUdpSocket>

namespace dl::view {
Receiver::~Receiver() { disconnectFromPeer(); }

void Receiver::connectTo(Config cfg) {
    disconnectFromPeer();
    if (cfg.demo) {
        cfg.peer = cfg.local = QHostAddress::LocalHost;
        cfg.port = 0;
        cfg.sendRequest = cfg.line = cfg.options.audio = false;
        cfg.options.quality = 90;
    } else if (!lan(cfg.peer.toIPv4Address()) || !lan(cfg.local.toIPv4Address())
               || cfg.peer.protocol() != QAbstractSocket::IPv4Protocol ||
               cfg.local.protocol() != QAbstractSocket::IPv4Protocol ||
               cfg.peer.isLoopback() != cfg.local.isLoopback() ||
               !QNetworkInterface::allAddresses().contains(cfg.local) || cfg.port < 1024) {
        link = BadAddress;
        return;
    }
    config = std::move(cfg);
    values.quality = config.options.quality;
    link = Starting;
    start();
}

void Receiver::disconnectFromPeer() {
    disarm();
    requestInterruption();
    quit();
    wait();
    movie.end();
    QMutexLocker lock(&guard);
    pictures = {};
    values = {};
    pendingQuality.reset();
    ++changed;
    link = Offline;
    sound = Disabled;
    gamepad = false;
    inputFailed = false;
}

void Receiver::setQuality(int quality, int mbps, bool automatic) {
    if (!canRequest()) return;
    QMutexLocker lock(&guard);
    pendingQuality = Quality{std::clamp(quality, 10, 100), std::clamp(mbps, 4, 20), automatic};
}

void Receiver::disarm() {
    QMutexLocker lock(&guard);
    if (armed.exchange(false)) ++releases;
    held.clear();
    pendingKeys.clear();
    buttons = pointer = pendingButtons = 0;
    touch.reset();
    pendingTouch.reset();
}

void Receiver::setArmed(bool on) {
    if (!on) disarm();
    else if (isRunning() && !config.demo && link == Live) {
        inputFailed = false;
        armed = true;
    }
}

void Receiver::setBindings(const Bindings &replacement) {
    disarm();
    QMutexLocker lock(&guard);
    mapping = replacement;
}

void Receiver::setModern(bool modern) {
    disarm();
    QMutexLocker lock(&guard);
    config.modern = modern;
}

void Receiver::control(int id, bool down) {
    if (!validControl(id)) return;
    QMutexLocker lock(&guard);
    if (!armed) return;
    if (down) {
        pointer |= 1u << id;
        pendingButtons |= 1u << id;
    } else pointer &= ~(1u << id);
}

void Receiver::press(int key, bool down) {
    QMutexLocker lock(&guard);
    if (armed) {
        if (down) {
            held.insert(key);
            pendingKeys.insert(key);
        } else held.remove(key);
    }
}

void Receiver::tap(QPointF pos, QSizeF size, bool down) {
    QMutexLocker lock(&guard);
    if (armed) {
        touch = down ? touchAt(pos, size) : std::nullopt;
        if (touch) pendingTouch = touch;
    }
}

Images Receiver::frames() const {
    QMutexLocker lock(&guard);
    return pictures;
}
bool Receiver::hasFrames() const {
    QMutexLocker lock(&guard);
    return !pictures[0].isNull() || !pictures[1].isNull();
}
Metrics Receiver::stats() const {
    QMutexLocker lock(&guard);
    return values;
}

void Receiver::run() {
    if (isInterruptionRequested()) return;
    QUdpSocket udp, luma, sim;
    QTcpSocket control;
    if (!udp.bind(config.local, config.port, QAbstractSocket::DontShareAddress)) {
        link = Busy;
        return;
    }
    link = Listening;
    udp.setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption, 4 * 1024 * 1024);
    control.setReadBufferSize(64 * 1024);
    auto opts = config.options;
    int qualityLimit = opts.quality;
    Packets packets;
    Decoder decoder;
    Gamepad controller;
    Audio audio;
    if (config.line || opts.audio) audio.open(config.audioDevice, config.line, config.monitor);
    sound = audio.state;
    QElapsedTimer timer;
    timer.start();
    auto now = [&] { return timer.nsecsElapsed() / 1000; };
    qint64 lastFrame = 0, lastStats = 0, lastRequest = 0, lastInput = 0;
    quint64 lastLoss = 0, lastInvalid = 0;
    quint64 releaseCount = releases;
    quint64 bytes = 0;
    quint32 sequence = 0;
    int counts[2]{};
    bool wasConnected = false, lumaReady = false;
    double reassemblyUs = 0, decodeUs = 0;
    int activeProtocol = -1;
    quint16 feedbackPort = 0;
    packets.resync = [&] {
        audio.reset();
        decoder.clear();
    };
    packets.reply = [&](const QByteArray &ack) {
        if (feedbackPort >= 1024 && !config.demo) udp.writeDatagram(ack, config.peer, feedbackPort);
    };
    packets.sound = [&](int seq, QByteArrayView b, bool reset) { audio.push(seq, b, reset); };
    packets.frame = [&](const Frame &f) {
        const qint64 before = now();
        QImage image = decoder.decode(f);
        if (image.isNull()) return false;
        lastFrame = now();
        activeProtocol = f.protocol;
        reassemblyUs += before - f.started;
        decodeUs += lastFrame - before;
        ++counts[f.panel];
        {
            QMutexLocker lock(&guard);
            pictures[f.panel] = std::move(image);
        }
        ++changed;
        link = Live;
        return true;
    };
    auto receive = [&] {
        // A bounded batch lets audio, input and shutdown make progress even
        // when the sender can outpace the decoder.
        for (int n = 0; n < 96 && udp.hasPendingDatagrams() && !isInterruptionRequested(); ++n) {
            const auto d = udp.receiveDatagram(1449);
            if (d.senderAddress() != config.peer || (config.demo && d.senderPort() != sim.localPort())) continue;
            bytes += d.data().size();
            feedbackPort = quint16(d.senderPort());
            packets.consume(d.data(), now());
        }
    };
    QObject::connect(&udp, &QUdpSocket::readyRead, &udp, receive);
    auto issue = [&] {
        control.write(request(sequence++, &opts, udp.localPort()));
        lastRequest = now();
    };
    QObject::connect(&control, &QTcpSocket::connected, &control, [&] {
        control.setSocketOption(QAbstractSocket::LowDelayOption, 1);
        control.write(request(sequence++, nullptr, 0));
        issue();
    });
    QObject::connect(&control, &QTcpSocket::readyRead, &control, [&] { control.readAll(); });
    // Release held controls using the same report format that pressed them.
    bool lastModern = false;
    auto neutral = [&] {
        if (lumaReady)
            for (int i = 0; i < 3; ++i)
                luma.writeDatagram(controls({}, lastModern), config.peer, 4950);
    };
    auto sendInput = [&] {
        if (releaseCount != releases) {
            neutral();
            releaseCount = releases;
        }
        if (!armed) return;
        if (!lumaReady && !(lumaReady = luma.bind(config.local, 0))) {
            inputFailed = true;
            disarm();
            return;
        }
        const auto pad = controller.read();
        gamepad = pad.has_value();
        if (wasConnected && !pad) {
            wasConnected = false;
            disarm();
            neutral();
            return;
        }
        wasConnected = gamepad;
        QMutexLocker lock(&guard);
        if (!armed) return;
        // Preserve taps shorter than one network tick. A focus change clears
        // both held and pending commands, so none can cross a session boundary.
        const auto keys = pendingKeys.isEmpty() ? held : (held | pendingKeys);
        Input in = mapInput(pad.value_or(Input{}), keys, mapping, pointer | pendingButtons);
        in.touch = touch ? touch : pendingTouch;
        pendingKeys.clear();
        pendingButtons = 0;
        pendingTouch.reset();
        lastModern = config.modern;
        buttons = activeButtons(in, lastModern);
        const auto data = controls(in, lastModern);
        if (luma.writeDatagram(data, config.peer, 4950) != data.size()) {
            inputFailed = true;
            lock.unlock();
            disarm();
        }
    };

    QTimer cadence;
    cadence.setTimerType(Qt::PreciseTimer);
    int tick = 0;
    if (config.demo) {
        QObject::connect(&cadence, &QTimer::timeout, &cadence, [&] {
            simulate(sim, udp.localPort(), 0, tick);
            simulate(sim, udp.localPort(), 1, tick);
            tick = (tick + 1) % 23040;
        });
        cadence.start(33);
    }
    QTimer pump;
    pump.setTimerType(Qt::PreciseTimer);
    QObject::connect(&pump, &QTimer::timeout, &pump, [&] {
        if (isInterruptionRequested()) { quit(); return; }
        if (udp.hasPendingDatagrams()) receive();
        const qint64 t = now();
        packets.tick(t);
        if (t - lastInput >= 7500) {
            sendInput();
            lastInput = t;
        }
        const auto pcm = audio.pump(t, volume);
        sound = audio.state;
        if (movie.status == 1) movie.submit(frames(), pcm);
        if (t - lastStats < 1000000) return;
        const double seconds = double(t - lastStats) / 1e6;
        const int total = counts[0] + counts[1];
        Metrics m;
        m.top = qRound(counts[0] / seconds);
        m.bottom = qRound(counts[1] / seconds);
        m.mbps = double(bytes) * 8e-6 / seconds;
        m.depth = packets.depth();
        m.losses = int(packets.dropped - lastLoss);
        m.invalid = int(packets.invalid - lastInvalid);
        m.quality = opts.quality;
        m.protocol = activeProtocol;
        if (total) {
            m.assembly = reassemblyUs / (total * 1000);
            m.decode = decodeUs / (total * 1000);
        }
        if (t - lastFrame > 2300000) {
            if (armed) disarm();
            link = m.invalid ? InvalidFormat : NoTraffic;
        }
        if (opts.automatic && total && t - lastRequest > 5000000 && control.state() == QAbstractSocket::ConnectedState) {
            const int delta = (m.losses >= 2 || m.depth > 20 || m.mbps > opts.mbps * .92) ? -5
                : (m.losses == 0 && m.depth == 0 && m.mbps < opts.mbps * .65) ? 2 : 0;
            const int quality = std::clamp(opts.quality + delta, 10, qualityLimit);
            if (quality != opts.quality) { opts.quality = quality; issue(); }
        }
        {
            QMutexLocker lock(&guard);
            values = m;
        }
        lastStats = t;
        lastLoss = packets.dropped;
        lastInvalid = packets.invalid;
        counts[0] = counts[1] = 0;
        reassemblyUs = decodeUs = 0;
        bytes = 0;
    });
    QTimer heartbeat;
    if (config.sendRequest) {
        auto reconnect = [&] {
            control.abort();
            sequence = 0;
            if (control.bind(config.local)) control.connectToHost(config.peer, 8000);
        };
        reconnect();
        QObject::connect(&heartbeat, &QTimer::timeout, &heartbeat, [&, reconnect] {
            std::optional<Quality> requested;
            {
                QMutexLocker lock(&guard);
                requested.swap(pendingQuality);
            }
            if (requested) {
                opts.quality = qualityLimit = requested->value;
                opts.mbps = requested->mbps;
                opts.automatic = requested->automatic;
                if (control.state() == QAbstractSocket::ConnectedState && control.bytesToWrite() <= 4096) {
                    issue();
                    return;
                }
            }
            if (control.state() == QAbstractSocket::ConnectedState) {
                if (control.bytesToWrite() > 4096) control.abort();
                else if (now() - lastFrame > 2500000 && now() - lastRequest > 5000000) {
                    packets.reset();
                    issue();
                } else control.write(request(sequence++, nullptr, 0));
            } else if (now() - lastRequest > 3500000) {
                if (now() - lastFrame > 2000000) link = Retry;
                reconnect();
                lastRequest = now();
            }
        });
        heartbeat.start(250);
    }
    pump.start(3);
    if (!isInterruptionRequested()) exec();
    neutral();
    control.abort();
}
}
