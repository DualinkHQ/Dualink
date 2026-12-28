// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstdint>
#include <optional>

namespace pad {
enum class LidSample { Poll, EnterSleep, Wake };

// PTM exposes a binary contact. APT sleep/wake may have another cause.
// Keep the two sources distinct, especially on the original flat 2DS.
class LidTracker {
    int last{-1};
public:
    static constexpr bool hinged(unsigned model) { return model<=5 && model!=3; }
    void reset() { last=-1; }
    std::optional<std::uint8_t> update(unsigned model, int shell, LidSample event) {
        const bool known=hinged(model) && (shell==0 || shell==1);
        if (event==LidSample::EnterSleep && (!known || shell!=0)) {
            last=-1;
            return 2;
        }
        if (event==LidSample::Wake && (!known || shell!=1)) {
            last=-1;
            return 3;
        }
        if (!known || last==shell) return {};
        last=shell;
        return shell==1 ? 0 : 1; // PTM 1=open, 0=closed. Wire uses the inverse.
    }
};
}
