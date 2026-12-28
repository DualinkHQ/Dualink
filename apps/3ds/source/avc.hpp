// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <algorithm>

namespace pad {
// Inspect only the SPS metadata of the agreed, non-interlaced baseline profile.
// The console's MVD service is the only AVC decoder.
inline bool allowedSPS(const uint8_t *rbsp, size_t size) {
    if (size < 4 || size > 128 || rbsp[0] != 66) return false;
    std::array<uint8_t,128> unescaped{};
    size_t bytes = 0;
    for (size_t i=0; i<size; ++i) {
        if (i >= 2 && !rbsp[i-2] && !rbsp[i-1] && rbsp[i]==3) continue;
        unescaped[bytes++] = rbsp[i];
    }
    size_t pos=24;
    bool valid=true;
    auto bit = [&]() -> unsigned {
        if (pos >= bytes*8) { valid=false; return 0; }
        const size_t p = pos++;
        return (unescaped[p/8] >> (7-p%8)) & 1;
    };
    auto ue = [&]() {
        unsigned count=0;
        while (valid && !bit()) if (++count > 16) { valid=false; return 0u; }
        unsigned value=1;
        while (count--) value = (value<<1) | bit();
        return value-1;
    };
    if (ue()>31 || ue()>12) return false;
    unsigned order=ue();
    if (order == 0) { if (ue()>12) return false; }
    else if (order == 1) {
        bit(); ue(); ue();
        unsigned count=ue();
        if (count>16) return false;
        while (count--) ue();
    } else if (order != 2) return false;
    if (ue()>4) return false;
    bit();
    if (ue()!=24 || ue()!=14 || !bit()) return false;
    bit();
    if (bit() && (ue() || ue() || ue() || ue())) return false;
    return valid;
}
inline size_t startCode(const uint8_t *data, size_t size, size_t offset) {
    for (size_t i=offset; i+2<size; ++i)
        if (!data[i] && !data[i+1] && data[i+2]==1) return i;
    return size;
}
template <typename Callback>
bool eachNal(const uint8_t *data, size_t size, Callback process) {
    size_t p = startCode(data,size,0);
    if (p > 1 || (p==1 && data[0])) return false;
    bool sps=false, pps=false, idr=false;
    unsigned units=0;
    while (p < size) {
        size_t from=p+3;
        size_t next=startCode(data,size,from);
        size_t end=next;
        while (end>from && !data[end-1]) --end;
        if (end<=from || ++units>32 || data[from]&128) return false;
        const unsigned kind=data[from]&31;
        switch (kind) {
        case 6: case 9: case 12: p=next; continue;
        case 7: if (idr || !allowedSPS(data+from+1,end-from-1)) return false; sps=true; break;
        case 8: if (!sps || idr) return false; pps=true; break;
        case 5: if (!pps) return false; idr=true; break;
        default: return false;
        }
        if (!process(data+from,end-from)) return false;
        p=next;
    }
    return idr;
}
}
