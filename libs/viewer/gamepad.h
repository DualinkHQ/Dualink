#pragma once
#include "packets.h"
#include <QSet>

namespace dl::view {
class Gamepad {
public:
    Gamepad() = default;
    Gamepad(const Gamepad &) = delete;
    Gamepad &operator=(const Gamepad &) = delete;
    ~Gamepad();
    std::optional<Input> read();
private:
    int id = -1;
    qint64 nextSearch = 0;
    bool keys[16]{};
    double axes[8]{};
};
Input mapInput(Input pad, const QSet<int> &keys, bool swapAB);
}
