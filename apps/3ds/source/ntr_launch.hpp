// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <3ds.h>

namespace pad {
// Writes the embedded NTR-HR 3.6 HR payloads to SD, then boots NTR through the
// ported BootNTR loader. A successful boot leaves NTR resident after Dualink exits.
class NtrLaunch {
public:
    enum class State { Idle, Preparing, Booting, Ready, WriteFailed, BootFailed, NeedsReboot };
    State state() const { return step; }
    bool active() const { return step!=State::Idle; }
    bool ready() const { return step==State::Ready; }
    bool busy() const { return step==State::Preparing || step==State::Booting; }
    bool reboot() const { return step==State::NeedsReboot; }
    unsigned percent() const;
    const char *error() const { return message; }
    void begin();
    void advance();
    void cancel();
private:
    State step{State::Idle};
    unsigned index{};
    char message[96]{};
    void setError();
};
}
