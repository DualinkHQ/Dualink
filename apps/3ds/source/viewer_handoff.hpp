// SPDX-License-Identifier: GPL-2.0-only
#pragma once

namespace pad {
// Direct builds can ask an authenticated PC to display an existing stream.
// The foreground application makes no assumptions about the video source.
class ViewerHandoff {
public:
    enum class State { Idle, Details, Connecting, Notify, Home };
    State state() const { return step; }
    bool active() const { return step!=State::Idle; }
    bool connecting() const { return step==State::Connecting; }
    void begin(bool connected) { step=connected ? State::Notify : State::Details; }
    void reconnect() { if (step==State::Details) step=State::Connecting; }
    void welcome() { if (connecting()) step=State::Notify; }
    void lost() { if (connecting() || step==State::Notify) step=State::Details; }
    void exitToHome() { if (step==State::Details) step=State::Home; }
    void cancel() { step=State::Idle; }
    bool ready(bool connected) const {
        return step==State::Home || (connected && step==State::Notify);
    }
private:
    State step{State::Idle};
};
}
