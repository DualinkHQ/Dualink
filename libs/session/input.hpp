#pragma once
#include "platform/native.hpp"
#include <QVariantMap>
#include <QSet>
#include <array>
#include <QElapsedTimer>
namespace dl {
struct Input {
    QVariantMap cfg;
    QSet<QString> active;
    quint32 previous=0,toggled=0;
    bool padActive=false;
    int zeroX=0,zeroY=0;
    bool calibrate=true;
    std::array<qint64,32> press{};
    Pad pad;
    QElapsedTimer age;
    QString error;
    void release();
    bool permitted() const;
    void frame(QByteArrayView raw,bool newModel,qint64 now);
    void action(int slot);
    void text(const QString &s);
    ~Input(){release();}
};
}
