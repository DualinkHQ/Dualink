#include "audio.h"
#include <QMediaDevices>
#include <QtEndian>
#include <algorithm>

namespace dl::view {
static QAudioFormat playbackFormat() {
    QAudioFormat format;
    format.setChannelCount(2);
    format.setSampleRate(48000);
    format.setSampleFormat(QAudioFormat::Int16);
    return format;
}

bool Audio::open(const QAudioDevice &device, bool useLine, bool enableMonitor) {
    closeOutput();
    line.reset();
    source = nullptr;
    reset();
    monitor = enableMonitor;
    if (useLine) {
        const auto format = playbackFormat();
        if (device.isNull() || !device.isFormatSupported(format)) {
            state = Unsupported;
            return false;
        }
        line = std::make_unique<QAudioSource>(device, format);
        source = line->start();
        if (!source) {
            state = SourceFailed;
            return false;
        }
    }
    if (monitor) openOutput(0);
    state = Waiting;
    return true;
}

void Audio::reset() {
    pending.clear();
    monitorQueue.clear();
    primed = false;
    previous = -1;
    phase = 0;
    lastSound = -1;
    lastProgress = -1;
}

void Audio::closeOutput() {
    dest = nullptr;
    output.reset();
    lastProgress = -1;
    processed = 0;
}

void Audio::openOutput(qint64 now) {
    closeOutput();
    nextOutputCheck = now + 1000000;
    const auto device = QMediaDevices::defaultAudioOutput();
    if (device.isNull()) return;
    const auto format = playbackFormat();
    outputId = device.id();
    output = std::make_unique<QAudioSink>(device, format);
    output->setBufferSize(11520);
    dest = output->start();
    if (!dest || output->state() == QAudio::StoppedState)
        closeOutput();
}

void Audio::play(QByteArrayView pcm, qint64 now, int volume) {
    // Keep reception, recording and resampling independent of the speaker.
    if (output && (output->state() == QAudio::StoppedState ||
                   output->state() == QAudio::SuspendedState ||
                   (output->error() != QAudio::NoError && output->error() != QAudio::UnderrunError)))
        closeOutput();

    if (now >= nextOutputCheck) {
        nextOutputCheck = now + 1000000;
        if (!output || outputId != QMediaDevices::defaultAudioOutput().id())
            openOutput(now);
    }
    if (!dest) {
        monitorQueue.clear();
        state = NoOutput;
        return;
    }

    monitorQueue.append(pcm);
    if (monitorQueue.size() > 19200) monitorQueue = monitorQueue.right(9600);
    qint64 progress = output->processedUSecs();
    if (lastSound < 0) {
        lastProgress = -1;
    } else if (lastProgress < 0 || progress != processed) {
        lastProgress = now;
    } else if (now - lastProgress > 1000000 && !monitorQueue.isEmpty()) {
        // Some backends stay Active but stop draining the buffer after an
        // endpoint change. Reopen just the output, with a bounded retry rate.
        openOutput(now);
        progress = 0;
        if (!dest) {
            state = NoOutput;
            return;
        }
    }
    processed = progress;
    output->setVolume(float(volume) / 100);
    const auto amount = std::min<qsizetype>(monitorQueue.size(), output->bytesFree() / 4 * 4);
    if (amount <= 0) return;
    const auto written = dest->write(monitorQueue.constData(), amount);
    if (written > 0) monitorQueue.remove(0, written);
    if (written < 0) {
        closeOutput();
        state = NoOutput;
    }
}

void Audio::push(int seq, QByteArrayView pcm, bool reprime) {
    if (line || state == Disabled || pcm.isEmpty() || pcm.size() % audioBlock) return;
    const int blocks = int(pcm.size() / audioBlock);
    if (reprime) reset();
    int delta = previous < 0 ? blocks : (seq - previous + 256) % 256;
    if (delta == 0 || (previous >= 0 && delta > 127)) return;
    if (delta > 12) {
        reset();
        delta = blocks;
    }
    previous = seq;
    if (delta > blocks) pending.append((delta - blocks) * audioBlock, '\0');
    pending.append(pcm.last(std::min(blocks, delta) * audioBlock));
    if (pending.size() > 16 * audioBlock) {
        pending = pending.right(5 * audioBlock);
        phase = 0;
    }
}

QByteArray Audio::resample(QByteArrayView pcm, int hz) {
    QByteArray out;
    out.reserve(pcm.size() * 2);
    const int n = int(pcm.size() / 4);
    for (; phase < n * 48000; phase += hz) {
        const int i = phase / 48000;
        const int j = std::min(i + 1, n - 1);
        for (int a : {0, 2}) {
            int first = qFromLittleEndian<qint16>(pcm.data() + i * 4 + a);
            int second = qFromLittleEndian<qint16>(pcm.data() + j * 4 + a);
            qint16 sample = qToLittleEndian<qint16>(qint16(first + qint64(second - first) * (phase % 48000) / 48000));
            out.append(reinterpret_cast<const char *>(&sample), 2);
        }
    }
    phase -= n * 48000;
    return out;
}

QByteArray Audio::pump(qint64 now, int volume) {
    if (state == Disabled || state == Unsupported || state == SourceFailed) return {};
    QByteArray pcm;
    if (line) {
        if (line->error() != QAudio::NoError && line->error() != QAudio::UnderrunError) {
            state = SourceFailed;
            return {};
        }
        pcm = source->read(std::min<qint64>(source->bytesAvailable() / 4 * 4, 19200));
    } else {
        if (pending.size() >= 4 * audioBlock) primed = true;
        if (primed && !pending.isEmpty()) {
            pcm = resample(pending, sampleRate);
            pending.clear();
        }
    }
    if (!pcm.isEmpty()) {
        lastSound = now;
        state = std::any_of(pcm.cbegin(), pcm.cend(), [](char b) { return b != 0; }) ? Audible : Quiet;
    } else if (lastSound >= 0 && now - lastSound > 350000) {
        reset();
        state = Waiting;
    }
    if (monitor) play(pcm, now, volume);
    return pcm;
}
}
