#pragma once
#include <QByteArray>
#include <QFile>
#include <QImage>
#include <QMutex>
#include <QThread>
#include <array>
#include <atomic>

namespace dl::view {
using Images = std::array<QImage, 2>;
QImage combine(const Images &images);

// AVI 1.0, 30 Hz MJPEG and 48 kHz stereo PCM. Offsets are measured
// from the movi FOURCC. Limits keep all offsets representable.
class Movie {
public:
    static constexpr quint32 sampleRate = 48000, fps = 30;
    static constexpr int audioBytes = sampleRate * 4 / fps;
    static constexpr quint32 audioSamples(quint32 frames) {
        return quint32(quint64(frames) * sampleRate / fps);
    }
    bool open(const QString &path);
    bool append(const QImage &image, QByteArray pcm);
    bool finish();

private:
    QByteArray header() const;
    QFile file;
    QByteArray index;
    quint32 frames = 0;
    quint32 size = 0;
};

class Recording : public QThread {
public:
    ~Recording() override;
    void begin(QString filename, const Images &images);
    void submit(const Images &images, QByteArrayView pcm);
    void end();
    std::atomic_int status{0}; // idle, recording, saved, failed, low space/limit
    QString filename() const { return path; }

private:
    void run() override;
    QMutex lock;
    QString path;
    Images latest;
    QByteArray sound;
};
}
