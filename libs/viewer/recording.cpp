#include "recording.h"
#include <QBuffer>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QPainter>
#include <QStorageInfo>
#include <QtEndian>

namespace dl::view {
namespace {
QByteArray number(quint32 n) {
    const auto value = qToLittleEndian(n);
    return QByteArray(reinterpret_cast<const char *>(&value), 4);
}

QByteArray block(const char *tag, const QByteArray &bytes) {
    QByteArray packet = tag + number(quint32(bytes.size())) + bytes;
    if (bytes.size() & 1) packet += '\0';
    return packet;
}

QByteArray words(std::initializer_list<quint32> values) {
    QByteArray b;
    for (quint32 n : values) b += number(n);
    return b;
}
}

QImage combine(const Images &images) {
    QImage both(400, 480, QImage::Format_RGB32);
    both.fill(Qt::black);
    QPainter p(&both);
    p.drawImage(QRect(0, 0, 400, 240), images[0]);
    p.drawImage(QRect(40, 240, 320, 240), images[1]);
    return both;
}

QByteArray Movie::header() const {
    constexpr quint32 w = 400, h = 480, fps = 30, rate = 48000, bytes = w * h * 3;
    const auto main = words({1000000 / fps, bytes * fps + rate * 4, 0, 0x110, frames,
                             0, 2, bytes, w, h, 0, 0, 0, 0});
    const auto video = "vidsMJPG" + words({0, 0, 0, 1, fps, 0, frames, bytes, 0xffffffffu, 0, 0, w | (h << 16)});
    const auto bitmap = words({40, w, h, 1 | (24 << 16)}) + "MJPG" + words({bytes, 0, 0, 0, 0});
    const auto audio = "auds" + words({0, 0, 0, 0, 4, 4 * rate, 0, frames * rate / fps,
                                      audioBytes, 0xffffffffu, 4, 0, 0});
    const auto format = words({1 | (2 << 16), rate, rate * 4, 4 | (16 << 16)});
    const auto hdrl = block("LIST", "hdrl" + block("avih", main)
        + block("LIST", "strl" + block("strh", video) + block("strf", bitmap))
        + block("LIST", "strl" + block("strh", audio) + block("strf", format)));
    const auto section = "AVI " + hdrl + "LIST" + number(size + 4) + "movi";
    return "RIFF" + number(quint32(section.size()) + size + 8 + quint32(index.size())) + section;
}

bool Movie::open(const QString &path) {
    file.setFileName(path);
    if (!file.open(QFile::WriteOnly | QFile::NewOnly)) return false;
    const auto bytes = header();
    return file.write(bytes) == bytes.size();
}

bool Movie::append(const QImage &image, QByteArray pcm) {
    QBuffer jpeg;
    jpeg.open(QIODevice::WriteOnly);
    if (!file.isOpen() || image.size() != QSize(400, 480) || !image.save(&jpeg, "JPEG", 90)) return false;
    pcm.resize(audioBytes, '\0');
    const auto video = block("00dc", jpeg.data()), audio = block("01wb", pcm);
    if (file.write(video) != video.size() || file.write(audio) != audio.size()) return false;
    index += "00dc" + words({16, 4 + size, quint32(jpeg.size())});
    size += quint32(video.size());
    index += "01wb" + words({16, 4 + size, audioBytes});
    size += quint32(audio.size());
    ++frames;
    return true;
}

bool Movie::finish() {
    if (!file.isOpen()) return false;
    const auto idx = block("idx1", index), first = header();
    const bool ok = frames && file.write(idx) == idx.size() && file.seek(0)
        && file.write(first) == first.size() && file.flush() && file.error() == QFileDevice::NoError;
    file.close();
    return ok;
}

Recording::~Recording() { end(); }

void Recording::begin(QString filename, const Images &images) {
    if (isRunning()) return;
    path = std::move(filename);
    latest = images;
    sound.clear();
    status = 1;
    start();
}

void Recording::submit(const Images &images, QByteArrayView pcm) {
    if (status != 1) return;
    QMutexLocker guard(&lock);
    latest = images;
    sound.append(pcm);
    constexpr int maxBytes = Movie::audioBytes * 5;
    if (sound.size() > maxBytes) sound.remove(0, sound.size() - maxBytes);
}

void Recording::end() {
    requestInterruption();
    wait();
    QMutexLocker guard(&lock);
    latest = {};
    sound.clear();
}

void Recording::run() {
    Movie writer;
    if (!writer.open(path)) {
        status = 3;
        return;
    }
    QElapsedTimer elapsed;
    elapsed.start();
    int count = 0;
    int result = 2;
    do {
        const int delay = (count + 1) * 1000 / 30 - int(elapsed.elapsed());
        if (delay > 0) QThread::msleep(static_cast<unsigned long>(delay));
        Images sample;
        QByteArray pcm;
        {
            QMutexLocker guard(&lock);
            sample = latest;
            pcm = sound.left(Movie::audioBytes);
            sound.remove(0, pcm.size());
        }
        if (!writer.append(combine(sample), std::move(pcm))) {
            result = 3;
            break;
        }
        if (++count % 30 == 0) {
            QStorageInfo storage(path);
            if ((storage.isValid() && storage.bytesAvailable() < 32 * 1024 * 1024)
                || QFileInfo(path).size() > 1900000000 || count >= 30 * 60 * 60) {
                result = 4;
                break;
            }
        }
    } while (!isInterruptionRequested());
    status = writer.finish() ? result : 3;
}
}
