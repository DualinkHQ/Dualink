// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstdint>

namespace pad {
// A button or touch used to leave a menu belongs to that menu until release.
class PadKeys {
    uint32_t blocked{};
public:
    void suppressHeld(uint32_t held) { blocked=held; }
    uint32_t filter(uint32_t held) {
        blocked &= held;
        return held & ~blocked;
    }
};
}
