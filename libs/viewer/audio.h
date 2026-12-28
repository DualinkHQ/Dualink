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
    void openOutput(qint64 now);
    void closeOutput();
    void play(QByteArrayView pcm, qint64 now, int volume);
    qint64 nextOutputCheck = 0;
    qint64 lastProgress = -1;
    qint64 processed = 0;
    QByteArray resample(QByteArrayView pcm, int hz);
    std::unique_ptr<QAudioSource> line;
    std::unique_ptr<QAudioSink> output;
    QIODevice *source = nullptr, *dest = nullptr;
    QByteArray pending, monitorQueue, outputId;
    int previous = -1, phase = 0;
    bool primed = false, monitor = false;
    qint64 lastSound = -1;
};
}
