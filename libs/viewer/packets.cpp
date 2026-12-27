#include "packets.h"

#include <QtEndian>
#include <algorithm>
#include <cmath>

namespace dl::view {
namespace {
template<class T> void put(QByteArray &buf, T value) {
    value = qToLittleEndian(value);
    buf.append(reinterpret_cast<const char *>(&value), sizeof(value));
}
int u16(QByteArrayView d, int offset = 0) { return qFromLittleEndian<quint16>(d.data() + offset); }
int u8(QByteArrayView d, int offset) { return static_cast<quint8>(d[offset]); }
int gap(int a, int b) { return (a - b + 4096) % 4096; }
bool forward(int id, int prev) { return prev < 0 || ((id - prev + 255) & 255) < 127; }
}

bool lan(quint32 ip) {
    return (ip >> 24) == 10 || (ip >> 24) == 127 || (ip >> 16) == 0xc0a8 ||
           (ip >> 20) == 0xac1 || (ip >> 16) == 0xa9fe;
}

QByteArray request(quint32 sequence, const Options *o, quint16 port) {
    QByteArray wire;
    put(wire, 0x12345678u);
    put(wire, sequence);
    put(wire, 0u);
    put(wire, o ? 901u : 0u);
    if (o) {
        put(wire, quint32((o->priority % 2 ? 0 : 256) + (o->priority < 2 ? 1 : 0)));
        put(wire, quint32(std::clamp(o->quality, 10, 100)));
        put(wire, quint32(std::clamp(o->mbps, 4, 20) * 131072));
        put(wire, 1404036572u);
        put(wire, quint32(port | (o->mode == Delta ? 0xc0000000u : o->mode == Reliable ? 0x40000000u : 0u)));
        put(wire, o->audio ? 2u : 0u);
        put(wire, o->wide ? 2u : 0u);
    }
    wire.append(84 - wire.size(), '\0');
    return wire;
}

std::optional<QPoint> touchAt(QPointF p, QSizeF bounds) {
    if (!(p.x() >= 0 && p.y() >= 0 && p.x() < bounds.width() && p.y() < bounds.height()))
        return std::nullopt;
    return QPoint(std::min(319, int(p.x() / bounds.width() * 320)),
                  std::min(239, int(p.y() / bounds.height() * 240)));
}

QByteArray controls(Input input, bool modern) {
    QByteArray out;
    put(out, 4095u & ~input.buttons);
    if (input.touch) {
        const quint32 x = std::clamp(input.touch->x(), 0, 319) * 4095u / 319;
        const quint32 y = std::clamp(input.touch->y(), 0, 239) * 4095u / 239;
        put(out, (1u << 24) | (y << 12) | x);
    } else put(out, 1u << 25);
    auto axis = [](double n, int center, int range) -> quint32 {
        return center + qRound(std::clamp(n, -1., 1.) * range);
    };
    put(out, axis(input.pad.x(), 2047, 1488) | (axis(input.pad.y(), 2047, 1488) << 12));
    if (modern) {
        const auto x = (input.stick.x() + input.stick.y()) / std::sqrt(2.);
        const auto y = (input.stick.y() - input.stick.x()) / std::sqrt(2.);
        put(out, 0x81u | (input.zl ? 1024u : 0u) | (input.zr ? 512u : 0u)
            | (axis(x, 128, 127) << 16) | (axis(y, 128, 127) << 24));
        put(out, 0u); // System buttons intentionally unavailable
    }
    return out;
}

void Packets::reset() {
    connection = transport = -1;
    next = edge = audioId = 0;
    lastAck = hole = 0;
    reorder.clear();
    channels = {};
    strips = {};
    v2 = false;
    if (resync) resync();
}

void Packets::consume(QByteArrayView d, qint64 now) {
    if (d.size() < 2 || d.size() > 1448) {
        ++invalid;
        return;
    }
    if (d.size() == 2) {
        const int hello = u16(d);
        if (hello != 12 && hello != 28) {
            ++invalid;
            return;
        }
        if (connection != (hello >> 4) || transport >= 0) reset();
        connection = hello >> 4;
        QByteArray response;
        put(response, quint16(12 | (connection << 1)));
        if (reply) reply(response);
        return;
    }
    if (d.size() < 4) {
        ++invalid;
        return;
    }
    if (u8(d, 2) == 4 && d.size() > 4 && (d.size() - 4) % audioBlock == 0 && u8(d, 3) == 0) {
        if (sound) sound(u8(d, 0), d.sliced(4), false);
    } else if (connection >= 0) {
        reliable(d, now);
    } else if ((u8(d, 2) & 0xf3) == 2 && (u8(d, 1) & ~23) == 0) {
        jpeg(d, now);
    } else ++invalid;
}

void Packets::jpeg(QByteArrayView d, qint64 now) {
    const int id = u8(d, 0), index = u8(d, 3), panel = 1 - (u8(d, 1) & 1);
    const bool end = (u8(d, 1) & 16) != 0;
    if ((!end && d.size() != 1448) || (panel && (u8(d, 1) & 6))) {
        ++invalid;
        return;
    }
    auto &ch = channels[panel];
    if (now - ch.lastUs > 600000) ch.played = -1;
    if (!forward(id, ch.played)) {
        ++repeated;
        return;
    }
    if (!ch.pending.contains(id) && ch.pending.size() >= 4) {
        auto oldest = std::min_element(ch.pending.begin(), ch.pending.end(),
            [](const auto &a, const auto &b) { return a.second.first < b.second.first; });
        ch.pending.erase(oldest);
        ++dropped;
    }
    auto &p = ch.pending[id];
    const int flags = u16(d, 1) & ~16;
    if (!p.received) {
        p.flags = flags;
        p.first = now;
    }
    if (p.flags != flags || (p.last >= 0 && (index > p.last || (end && index != p.last))) ||
        (end && index < p.highest)) {
        ++invalid;
        ch.pending.erase(id);
        return;
    }
    if (!p.chunks[index].isNull()) {
        ++repeated;
        return;
    }
    p.chunks[index] = d.sliced(4).toByteArray();
    p.highest = std::max(p.highest, index);
    ++p.received;
    if (end) p.last = index;
    if (p.last < 0 || p.last + 1 != p.received) return;
    Frame f;
    f.panel = panel;
    f.scale = u8(d, 2) >> 2;
    f.odd = id & 1;
    f.wide = flags & 2;
    f.started = p.first;
    f.segments[0].reserve(payload * p.received);
    for (int k = 0; k < p.received; ++k) f.segments[0] += p.chunks[k];
    ch.pending.erase(id);
    if (!frame || !frame(f)) {
        ++invalid;
        return;
    }
    ch.played = id;
    ch.lastUs = now;
    dropped += std::erase_if(ch.pending, [id](const auto &entry) { return !forward(entry.first, id); });
}

void Packets::reliable(QByteArrayView d, qint64 now) {
    if (d.size() != 1448) {
        ++invalid;
        return;
    }
    const int tag = u16(d), group = tag >> 4, type = tag & 3, slot = (tag >> 2) & 3;
    if (slot > std::min(type, 2)) {
        ++invalid;
        return;
    }
    // Parity is optional. Missing originals are requested by packet ID.
    if (slot != 0 && !(type == 3 && slot == 1)) return;
    const int hdr = u16(d, 2), pid = hdr & 4095;
    if (((hdr >> 12) & 1) != connection) {
        ++invalid;
        return;
    }
    const int index = group * 4 + slot;
    if (transport < 0 || ((index - transport + 16384) % 16384) < 8192) transport = index;
    if (gap(pid, next) >= 1024 || reorder.contains(pid)) {
        ++repeated;
        return;
    }
    if (gap(pid, next) < gap(edge, next)) ++recovered;
    else edge = (pid + 1) & 4095;
    reorder.emplace(pid, d.sliced(2).toByteArray());
    while (reorder.contains(next)) {
        const QByteArray msg = std::move(reorder.at(next));
        reorder.erase(next);
        next = (next + 1) & 4095;
        if (!append(msg, now)) {
            ++invalid;
            feedback(true);
            return;
        }
    }
    if (reorder.empty()) hole = 0;
    else if (!hole) hole = now;
    tick(now);
}

void Packets::tick(qint64 now) {
    for (auto &ch : channels) {
        dropped += std::erase_if(ch.pending, [now](const auto &it) { return now - it.second.first > 125000; });
    }
    if (transport < 0 || now - lastAck < 3000) return;
    lastAck = now;
    const bool expired = hole && now - hole > 750000;
    if (expired) ++dropped;
    feedback(expired);
}

void Packets::feedback(bool restart) {
    QByteArray ack;
    put(ack, quint16((transport << 2) | (connection << 1) | int(restart)));
    if (!restart) {
        for (int i = next; i != edge;) {
            if (reorder.contains(i)) {
                i = (i + 1) & 4095;
                continue;
            }
            const int begin = i;
            do { i = (i + 1) & 4095; }
            while (i != edge && gap(i, begin) < 16 && !reorder.contains(i));
            put(ack, quint16((begin << 4) | (gap(i, begin) - 1)));
        }
        put(ack, quint16(edge << 4));
    }
    if (reply) reply(ack);
    if (restart) reset();
}

bool Packets::append(QByteArrayView data, qint64 now) {
    const int lane = (u16(data) >> 13) & 1, part = u16(data) >> 14;
    auto &s = strips[lane];
    auto &f = s.packet;
    if (!f.started) f.started = now;
    data.slice(2);
    if (part < 3) {
        if (s.trailing || f.segments[part].size() >= 255 * payload) return false;
        f.segments[part].append(data);
        return true;
    }
    if (!s.trailing || v2) {
        const int fields = u16(data);
        data.slice(2);
        int extra = 0;
        if (fields & 0x8000) {
            extra = u16(data);
            data.slice(2);
        }
        if (v2 && !(extra & 0x4000)) return false;
        v2 = extra & 0x4000;
        if (v2 && (extra & 0x8000)) {
            int blocks = (extra >> 12) & 3;
            if (blocks == 0) blocks = 2;
            if (blocks * audioBlock > data.size()) return false;
            audioId = (audioId + blocks) & 255;
            if (sound) sound(audioId, data.first(blocks * audioBlock), extra & 0x0800);
            return true;
        }
        if (!s.trailing) {
            f.count = (fields >> 7) & 3;
            if (!f.count) return true;
            f.panel = (fields >> 9) & 1;
            f.sampling = (fields >> 10) & 3;
            f.protocol = fields & 0x1000 ? Delta : Reliable;
            f.quality = fields & 127;
            if (f.protocol == Delta && !(f.quality & 64)) f.quality &= 31;
            else if (f.protocol == Delta || f.quality < 3 || f.quality > 100) return false;
            f.scale = (fields >> 13) & 3;
            f.wide = extra & 2;
            f.odd = extra & 1;
            if (f.sampling > 2 || (f.panel && f.wide)) return false;
            for (int i = 0; i < f.count; ++i) {
                s.missing[i] = u16(data) & 2047;
                if (s.missing[i] > payload) return false;
                f.rows[i] = u16(data) >> 11;
                data.slice(2);
            }
            const int h = f.sampling ? 8 : 16;
            const int rows = (f.size().height() + h - 1) / h;
            // Counts are truncated to 5 bits. Recover the high bits using the image size.
            bool valid = false;
            for (int full = 1; full <= rows && !valid; ++full) {
                const int tail = rows - (f.count - 1) * full;
                if (tail <= 0 || tail > full) continue;
                valid = true;
                for (int i = 0; i < f.count; ++i)
                    valid &= ((i + 1 < f.count ? full : tail) & 31) == f.rows[i];
                if (valid) {
                    for (int i = 0; i < f.count; ++i) f.rows[i] = i + 1 < f.count ? full : tail;
                }
            }
            if (!valid) return false;
            s.trailing = true;
        }
    }
    for (int k = 0; k < f.count; ++k) {
        const int n = std::min<int>(int(data.size()), s.missing[k]);
        f.segments[k].append(data.first(n));
        data.slice(n);
        s.missing[k] -= n;
        if (s.missing[k]) return true;
        if (f.segments[k].isEmpty()) return false;
    }
    if (!frame || !frame(f)) return false;
    s = {};
    return true;
}
}
