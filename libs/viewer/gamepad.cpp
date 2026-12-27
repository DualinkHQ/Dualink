#include "gamepad.h"

#include <QDateTime>
#include <Qt>
#include <algorithm>
#include <cmath>

#ifdef Q_OS_WIN
#include <Windows.h>
#include <Xinput.h>
#elif defined(Q_OS_LINUX)
#include <linux/joystick.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#elif defined(Q_OS_MACOS)
#import <GameController/GameController.h>
#endif

namespace dl::view {
Gamepad::~Gamepad() {
#ifdef Q_OS_LINUX
    if (id >= 0) ::close(id);
#endif
}

std::optional<Input> Gamepad::read() {
    const auto now = QDateTime::currentMSecsSinceEpoch();
    if (id < 0 && now < nextSearch) return {};
    nextSearch = now + 750;
    Input in;
#ifdef Q_OS_WIN
    XINPUT_STATE state{};
    if (id < 0) {
        for (int i = 0; i < XUSER_MAX_COUNT; ++i)
            if (XInputGetState(i, &state) == ERROR_SUCCESS) { id = i; break; }
    }
    if (id < 0 || XInputGetState(id, &state) != ERROR_SUCCESS) {
        id = -1;
        return {};
    }
    const auto &g = state.Gamepad;
    constexpr int masks[] = {
        XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_BACK, XINPUT_GAMEPAD_START,
        XINPUT_GAMEPAD_DPAD_RIGHT, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN,
        XINPUT_GAMEPAD_RIGHT_SHOULDER, XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_X
    };
    for (int i = 0; i < 12; ++i) if (g.wButtons & masks[i]) in.buttons |= 1 << i;
    in.pad = {g.sThumbLX / 32768., g.sThumbLY / 32768.};
    in.stick = {g.sThumbRX / 32768., g.sThumbRY / 32768.};
    in.zl = g.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
    in.zr = g.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
#elif defined(Q_OS_LINUX)
    if (id < 0) {
        id = ::open("/dev/input/js0", O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (id < 0) return {};
        std::fill_n(keys, 16, false);
        std::fill_n(axes, 8, 0.);
        axes[2] = axes[5] = -1;
    }
    for (int i = 0; i < 128; ++i) {
        js_event event{};
        auto n = ::read(id, &event, sizeof(event));
        if (n < 0 && errno == EAGAIN) break;
        if (n != sizeof(event)) {
            ::close(id);
            id = -1;
            return {};
        }
        if ((event.type & JS_EVENT_BUTTON) && event.number < 16) keys[event.number] = event.value;
        if ((event.type & JS_EVENT_AXIS) && event.number < 8) axes[event.number] = event.value / 32768.;
    }
    // Linux joydev Xbox layout.
    const bool states[] = {keys[1],keys[0],keys[6],keys[7],axes[6]>.5,axes[6]<-.5,
        axes[7]<-.5,axes[7]>.5,keys[5],keys[4],keys[3],keys[2]};
    for (int i = 0; i < 12; ++i) if (states[i]) in.buttons |= 1 << i;
    in.pad = {axes[0], -axes[1]};
    in.stick = {axes[3], -axes[4]};
    in.zl = axes[2] > -.5;
    in.zr = axes[5] > -.5;
#elif defined(Q_OS_MACOS)
    @autoreleasepool {
        GCExtendedGamepad *g = GCController.controllers.firstObject.extendedGamepad;
        if (!g) { id = -1; return {}; }
        id = 0;
        GCControllerButtonInput *states[] = {g.buttonB,g.buttonA,g.buttonOptions,g.buttonMenu,
            g.dpad.right,g.dpad.left,g.dpad.up,g.dpad.down,g.rightShoulder,g.leftShoulder,g.buttonY,g.buttonX};
        for (int i = 0; i < 12; ++i) if (states[i].pressed) in.buttons |= 1 << i;
        in.pad = {g.leftThumbstick.xAxis.value, g.leftThumbstick.yAxis.value};
        in.stick = {g.rightThumbstick.xAxis.value, g.rightThumbstick.yAxis.value};
        in.zl = g.leftTrigger.pressed;
        in.zr = g.rightTrigger.pressed;
    }
#else
    return {};
#endif
    if (in.pad.manhattanLength() < .2) in.pad = {};
    if (in.stick.manhattanLength() < .2) in.stick = {};
    return in;
}

void Bindings::matchLetters(bool enabled) {
    for (int id : {0, 1, 10, 11}) pad[id] = enabled ? id ^ 1 : id;
}

static double pressure(const Input &in, int id) {
    if (!validControl(id)) return 0;
    if (id < 12) return bool(in.buttons & (1 << id));
    if (id == 14 || id == 15) return id == 14 ? in.zl : in.zr;
    const auto &axis = id < 20 ? in.pad : in.stick;
    const double value = (id & 2) ? axis.y() : axis.x();
    return std::clamp(id & 1 ? -value : value, 0., 1.);
}

Input mapInput(const Input &pad, const QSet<int> &keys, const Bindings &mapping, quint32 pointer) {
    Input out;
    auto read = [&](int id) {
        if ((pointer & (1u << id)) || (mapping.key[id] && keys.contains(mapping.key[id]))) return 1.;
        return pressure(pad, mapping.pad[id]);
    };
    for (int i = 0; i < 12; ++i)
        if (read(i) >= .5) out.buttons |= 1 << i;
    out.zl = read(14) >= .5;
    out.zr = read(15) >= .5;
    out.pad = QPointF(read(16) - read(17), read(18) - read(19));
    out.stick = QPointF(read(20) - read(21), read(22) - read(23));
    return out;
}

quint32 activeButtons(const Input &input, bool modern) {
    quint32 bits = 0;
    for (int i = 0; i < 24; ++i)
        if (pressure(input, i) > .1) bits |= (1u << i);
    return bits & (modern ? 0xffcfffU : 0x0f0fffU);
}
}
