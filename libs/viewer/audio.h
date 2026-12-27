#pragma once
#include "packets.h"
#include <QAudioSink>
#include <QAudioSource>
#include <QAudioDevice>
#include <QByteArray>
#include <memory>

namespace dl::view {
enum AudioState { Disabled, Waiting, Quiet, Audible, NoOutput, SourceFailed, Unsupported };
class Audio {
public:
    bool open(const QAudioDevice &device, bool useLine, bool monitor);
    void reset();
    void push(int seq, QByteArrayView pcm, bool reprime);
    QByteArray pump(qint64 now, int volume);
    AudioState state = Disabled;
private:
    QByteArray resample(QByteArrayView pcm, int hz);
    std::unique_ptr<QAudioSource> line;
    std::unique_ptr<QAudioSink> output;
    QIODevice *source = nullptr, *dest = nullptr;
    QByteArray pending, monitorQueue;
    int previous = -1, phase = 0;
    bool primed = false, monitor = false;
    qint64 lastSound = -1;
};
}
