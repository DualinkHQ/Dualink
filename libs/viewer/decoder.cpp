#include "decoder.h"

#include <QBuffer>
#include <QImageReader>
#include <QtEndian>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>

namespace dl::view {
namespace {
using Bytes = QByteArrayView;
using Block = std::array<int, 64>;

int at(Bytes b, int i) { return static_cast<quint8>(b[i]); }
int big(Bytes b, int i) { return qFromBigEndian<quint16>(b.data() + i); }
void set16(QByteArray &b, int i, int n) { qToBigEndian(quint16(n), b.data() + i); }

// Read Annex K table order and quantizers from Qt's JPEG writer. This keeps
// the decoder independent of private libjpeg headers or bundled codec tables.
struct Template {
    QByteArray header;
    std::array<Block, 2> quant{};
    std::array<QByteArray, 2> ac;
    int sof = 0, scan = 0;

    explicit Template(int quality) {
        QImage tile(8, 8, QImage::Format_RGB32);
        tile.fill(Qt::gray);
        QBuffer file(&header);
        file.open(QIODevice::WriteOnly);
        if (!tile.save(&file, "JPG", quality)) return;
        for (int i = 2; i + 4 < header.size();) {
            const int marker = big(header, i);
            const int end = i + 2 + big(header, i + 2);
            if (end <= i + 4 || end > header.size()) return;
            const int id = at(header, i + 4);
            if (marker == 0xffdb && id < 2 && end == i + 69) {
                for (int k = 0; k < 64; ++k) quant[id][k] = at(header, i + 5 + k);
            }
            if (marker == 0xffc4 && (id == 16 || id == 17) && end == i + 183)
                ac[id - 16] = header.mid(i + 21, 162);
            if (marker == 0xffc0 && end == i + 19) sof = i;
            if (marker == 0xffda) {
                scan = i;
                header.truncate(end);
                break;
            }
            i = end;
        }
    }
};

QByteArray wrap(const Frame &f) {
    if (f.protocol == Compat) return f.segments.front();
    static thread_local std::map<int, Template> cache;
    const Template &t = cache.try_emplace(f.quality, f.quality).first->second;
    if (!t.sof || !t.scan) return {};
    auto b = t.header;
    set16(b, t.sof + 5, f.size().height());
    set16(b, t.sof + 7, f.size().width());
    b[t.sof + 11] = f.sampling == 0 ? 0x22 : f.sampling == 1 ? 0x21 : 0x11;
    if (f.count > 1) {
        QByteArray dri = QByteArray::fromHex("ffdd00040000");
        const int step = f.sampling == 2 ? 8 : 16;
        set16(dri, 4, ((f.size().width() + step - 1) / step) * f.rows[0]);
        b.insert(t.scan, dri);
    }
    for (int i = 0; i < f.count; ++i) {
        if (i) {
            b += '\xff';
            b += char(0xcf + i);
        }
        for (unsigned char byte : f.segments[i]) {
            b += char(byte);
            if (byte == 255) b += char(0);
        }
    }
    b += "\xff\xd9";
    return b;
}

struct Bits {
    Bytes b;
    int cursor = 0;
    bool valid = true;
    int read(int n) {
        if (cursor + n > b.size() * 8) {
            valid = false;
            return 0;
        }
        int val = 0;
        for (; n; --n, ++cursor) val = val * 2 + ((at(b, cursor / 8) >> (7 - cursor % 8)) & 1);
        return val;
    }
    int signedValue(int n) {
        if (n <= 0) return 0;
        const int x = read(n);
        return x >= (1 << (n - 1)) ? x : x + 1 - (1 << n);
    }
};

// HR Delta uses a canonical code based on rank, with an extra category
// for differences and one reserved all-ones code. Equal weights favor
// the larger symbol. No bit stuffing is applied to these raw scans.
struct Codebook {
    std::array<int, 17> base{}, count{}, offset{};
    std::vector<int> symbols;
    explicit Codebook(QByteArray order) {
        struct Branch { int weight, first; std::vector<int> leaves; };
        auto greater = [](const Branch &a, const Branch &b) {
            return a.weight == b.weight ? a.first < b.first : a.weight > b.weight;
        };
        std::priority_queue<Branch, std::vector<Branch>, decltype(greater)> heap;
        heap.push({1, 256, {256}});
        std::array<int, 257> lengths{};
        int weight = int(order.size());
        for (unsigned char symbol : order) heap.push({weight--, symbol, {symbol}});
        while (heap.size() > 1) {
            auto a = heap.top();
            heap.pop();
            auto b = heap.top();
            heap.pop();
            a.weight += b.weight;
            a.leaves.insert(a.leaves.end(), b.leaves.begin(), b.leaves.end());
            for (int k : a.leaves) ++lengths[k];
            heap.push(std::move(a));
        }
        for (int length = 1; length <= 16; ++length) {
            base[length] = (base[length - 1] + count[length - 1]) * 2;
            offset[length] = int(symbols.size());
            for (int k = 0; k < 256; ++k) {
                if (lengths[k] == length) {
                    ++count[length];
                    symbols.push_back(k);
                }
            }
        }
    }
    int take(Bits &bits) const {
        int n = 0;
        for (int len = 1; len <= 16; ++len) {
            n = n * 2 + bits.read(1);
            const int rank = n - base[len];
            if (rank >= 0 && rank < count[len]) return symbols[offset[len] + rank];
        }
        bits.valid = false;
        return 0;
    }
};

struct Tables {
    Template defaults{50};
    Codebook dc{QByteArray::fromHex("000102030405060708090a0b0c")};
    Codebook luma{extend(defaults.ac[0])}, chroma{extend(defaults.ac[1])};
    Block zigzag{};
    float cosine[8][8]{};
    static QByteArray extend(QByteArray order) {
        for (int z = 0; z < 16; ++z) order += char(16 * z + 11);
        return order;
    }
    Tables() {
        int cursor = 0;
        for (int d = 0; d <= 14; ++d)
            for (int k = std::max(0, d - 7); k <= std::min(7, d); ++k)
                zigzag[cursor++] = (d & 1) ? k * 8 + d - k : (d - k) * 8 + k;
        for (int x = 0; x < 8; ++x)
            for (int u = 0; u < 8; ++u)
                cosine[x][u] = float(std::cos((2 * x + 1) * u * 3.141592653589793 / 16.) * (u ? .5 : std::sqrt(.125)));
    }
    void inverse(const Block &block, int *dst, int stride) const {
        float temp[8][8]{};
        for (int k = 0; k < 64; ++k) {
            if (!block[k]) continue;
            const int i = zigzag[k];
            for (int x = 0; x < 8; ++x) temp[i / 8][x] += float(block[k]) * cosine[x][i % 8];
        }
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x) {
                float v = 128;
                for (int u = 0; u < 8; ++u) v += temp[u][x] * cosine[y][u];
                dst[y * stride + x] = std::clamp(qRound(v), 0, 255);
            }
    }
};
}

QImage Decoder::delta(const Frame &f) {
    static const Tables tables;
    if (tables.defaults.ac[0].size() != 162 || tables.defaults.ac[1].size() != 162) return {};
    Block quant[2];
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < 64; ++i) {
            const int q = tables.defaults.quant[c][i];
            if (!q) return {};
            quant[c][i] = 1 << std::max(0, qRound(std::log2(double(q)) - f.quality * 7. / 32.));
        }
    const int sx = f.sampling == 2 ? 1 : 2, sy = f.sampling ? 1 : 2;
    const int cols = (f.size().width() + 8 * sx - 1) / (8 * sx);
    const int rows = (f.size().height() + 8 * sy - 1) / (8 * sy);
    auto &ref = history[f.panel][f.scale == 2 && f.odd];
    if (ref.size != f.size() || ref.sampling != f.sampling) {
        ref.dct.assign(rows * cols * (sx * sy + 2) * 64, 0);
        ref.size = f.size();
        ref.sampling = f.sampling;
    }
    // Keep dequantized coefficients. Integer division truncates toward zero
    // when new frames switch to a coarser step.
    QImage image(f.size(), QImage::Format_RGB32);
    int row = 0, cursor = 0;
    for (int part = 0; part < f.count; ++part) {
        Bits bits{f.segments[part]};
        int bias[3]{};
        for (int r = 0; r < f.rows[part]; ++r, ++row) {
            if (row >= rows) return {};
            for (int col = 0; col < cols; ++col) {
                int planes[3][256];
                for (int b = 0; b < sx * sy + 2; ++b) {
                    const int c = std::max(0, b - sx * sy + 1);
                    const auto &ac = c ? tables.chroma : tables.luma;
                    Block block{};
                    bias[c] += bits.signedValue(tables.dc.take(bits));
                    block[0] = bias[c];
                    int idx = 1;
                    while (idx < 64) {
                        const int sym = ac.take(bits);
                        if (!sym) break;
                        idx += sym >> 4;
                        if (idx >= 64) return {};
                        block[idx++] = bits.signedValue(sym & 15);
                    }
                    if (!bits.valid) return {};
                    for (int k = 0; k < 64; ++k) {
                        auto &old = ref.dct[cursor++];
                        const int factor = quant[c != 0][k];
                        const int value = (old / factor + block[k]) * factor;
                        if (value < -32768 || value > 32767) return {};
                        block[k] = old = qint16(value);
                    }
                    tables.inverse(block, planes[c] + (c ? 0 : b / sx * 128 + b % sx * 8), 16);
                }
                const int x0 = col * sx * 8, y0 = row * sy * 8;
                for (int y = 0; y < sy * 8 && y0 + y < image.height(); ++y) {
                    auto *dst = reinterpret_cast<QRgb *>(image.scanLine(y0 + y));
                    for (int x = 0; x < sx * 8 && x0 + x < image.width(); ++x) {
                        const int l = planes[0][y * 16 + x];
                        const int i = y / sy * 16 + x / sx;
                        const int u = planes[1][i] - 128, v = planes[2][i] - 128;
                        dst[x0 + x] = qRgb(std::clamp(l + ((359 * v) >> 8), 0, 255),
                                           std::clamp(l - ((88 * u + 183 * v) >> 8), 0, 255),
                                           std::clamp(l + ((454 * u) >> 8), 0, 255));
                    }
                }
            }
        }
    }
    return row == rows ? image : QImage{};
}

QImage Decoder::decode(const Frame &f) {
    if (f.panel < 0 || f.panel > 1 || f.count < 1 || f.count > 3) return {};
    QImage raw;
    if (f.protocol == Delta) {
        raw = delta(f);
        if (raw.isNull()) clear();
    } else {
        QByteArray jpg = wrap(f);
        if (!jpg.startsWith("\xff\xd8") || !jpg.endsWith("\xff\xd9")) return {};
        QBuffer file(&jpg);
        file.open(QIODevice::ReadOnly);
        QImageReader reader(&file, "JPEG");
        reader.setAutoDetectImageFormat(false);
        reader.setAutoTransform(false);
        if (reader.size() != f.size()) return {};
        raw = reader.read();
    }
    if (raw.isNull()) return {};
    raw = raw.transformed(QTransform().rotate(-90)).convertToFormat(QImage::Format_RGB32);
    if (f.scale != 2) return raw;
    QImage &interlaced = fields[f.panel];
    if (interlaced.width() != raw.width())
        interlaced = raw.scaled(raw.width(), raw.height() * 2);
    for (int y = 0; y < raw.height(); ++y)
        memcpy(interlaced.scanLine(2 * y + int(!f.odd)), raw.constScanLine(y), raw.width() * 4);
    return interlaced;
}

void Decoder::clear() {
    for (auto &channel : history)
        for (auto &field : channel) field = {};
    for (auto &image : fields) image = {};
}
}
