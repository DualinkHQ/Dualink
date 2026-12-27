#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <cstddef>

namespace pad {
// Validate before passing bytes to the FAT driver or the system font.
inline bool cleanText(const std::string &s) {
    for (size_t i = 0; i < s.size();) {
        unsigned c = (unsigned char)s[i++];
        if (c < 32 || c == 127) return false;
        if (c < 128) continue;
        if (c < 194 || c > 244) return false;
        size_t n = c < 224 ? 1 : c < 240 ? 2 : 3;
        uint32_t scalar = c & (63 >> n);
        if (n > s.size() - i) return false;
        for (size_t j = 0; j < n; ++j) {
            unsigned next = (unsigned char)s[i++];
            if ((next & 192) != 128) return false;
            scalar = (scalar << 6) | (next & 63);
        }
        if ((n == 2 && scalar < 2048) || (n == 3 && scalar < 65536) ||
            (scalar >= 0xd800 && scalar <= 0xdfff) || scalar > 0x10ffff ||
            (scalar >= 0x202a && scalar <= 0x202e) || (scalar >= 0x2066 && scalar <= 0x2069))
            return false;
    }
    return true;
}
inline bool safeName(const std::string &s) {
    if (s.empty() || s.size() > 120 || s.front() == '.' || s.front() == ' ' ||
        s.back() == '.' || s.back() == ' ' || s.find_first_of("/\\:*?\"<>|") != s.npos || !cleanText(s)) return false;
    auto base = s.substr(0,s.find('.'));
    while (!base.empty() && base.back() == ' ') base.pop_back();
    for (char &c : base) if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    if (base == "CON" || base == "PRN" || base == "AUX" || base == "NUL" ||
        base == "CONIN$" || base == "CONOUT$") return false;
    if (!base.compare(0,3,"COM") || !base.compare(0,3,"LPT")) {
        const auto tail = base.substr(3);
        if ((tail.size() == 1 && tail[0] >= '0' && tail[0] <= '9') || tail == "¹" || tail == "²" || tail == "³") return false;
    }
    return true;
}
inline bool decodeKey(const std::string &s, uint8_t *out) {
    if (s.size() != 32) return false;
    for (unsigned i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c >= 'A' && c <= 'F') c += 32;
        int value = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (value < 0) return false;
        if (i % 2) out[i/2] |= value;
        else out[i/2] = value << 4;
    }
    return true;
}
}
