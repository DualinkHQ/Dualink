#pragma once
#include <QImage>

class QUdpSocket;
namespace dl::view {
QImage pattern(int panel, int tick);
void simulate(QUdpSocket &sender, quint16 port, int panel, int tick);
}
