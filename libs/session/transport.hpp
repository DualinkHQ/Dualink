#pragma once
#include "protocol/wire.hpp"
#include <QTcpSocket>
#include <QDeadlineTimer>
#include <memory>
#include <optional>

namespace dl {
struct Message { Type type; QByteArray body; };
QByteArray randomKey(int length);
struct Keys { QByteArray temporary, saved; };

class Transport {
public:
    Transport(QTcpSocket &socket, Keys keys, bool client=false);
    ~Transport();
    bool handshake();
    bool isPairing() const;
    bool ok() const;
    void fail();
    bool send(Type type, const QByteArray &body={});
    std::optional<Message> read();
    qint64 backlog() const;
    void close();
private:
    struct Tls;
    std::unique_ptr<Tls> tls;
    QByteArray buffer;
    quint32 tx=0, rx=0;
};
inline QByteArray number(quint32 v) {
    QByteArray r(4,0); put32(reinterpret_cast<Byte*>(r.data()),v); return r;
}
inline quint32 unpack(const QByteArray &v){
    return v.size()>=4?get32(reinterpret_cast<const Byte*>(v.constData())):0;
}
}
