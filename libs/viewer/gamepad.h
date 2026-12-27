#pragma once
#include "packets.h"
#include <QSet>
#include <Qt>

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
// IDs match the physical 3DS inputs, leaving the two reserved bits alone.
constexpr bool validControl(int id) { return (id >= 0 && id < 12) || (id >= 14 && id < 24); }
struct Bindings {
    std::array<int, 24> key{
        Qt::Key_X, Qt::Key_Z, Qt::Key_Backspace, Qt::Key_Return,
        Qt::Key_Right, Qt::Key_Left, Qt::Key_Up, Qt::Key_Down, Qt::Key_E, Qt::Key_Q, Qt::Key_S, Qt::Key_A,
        0, 0, Qt::Key_1, Qt::Key_3, Qt::Key_L, Qt::Key_J, Qt::Key_I, Qt::Key_K,
        Qt::Key_H, Qt::Key_F, Qt::Key_T, Qt::Key_G
    };
    std::array<int, 24> pad{0,1,2,3,4,5,6,7,8,9,10,11,-1,-1,14,15,16,17,18,19,20,21,22,23};
    void matchLetters(bool enabled);
};
Input mapInput(const Input &pad, const QSet<int> &keys, const Bindings &mapping, quint32 pointer);
quint32 activeButtons(const Input &input, bool modern);
}
