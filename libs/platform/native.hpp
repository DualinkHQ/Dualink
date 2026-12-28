#pragma once
#include <QByteArray>
#include <QStringList>
#include <QPoint>
#include <QObject>
#include <memory>
namespace dl {
struct Native {
    static bool key(QString code,bool down);
    static void move(int x,int y,int wheel);
    static bool text(QStringView value);
    static QString foreground();
    static QString stats();
    static QString capability();
    static bool emergency();
    static QByteArray protect(QByteArray data,bool encode,QString account={});
};
class Loopback {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Loopback();
    ~Loopback();
    static QStringList devices();
    bool start(int device);
    QByteArray read();
    void stop();
};
class Pad {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Pad();
    ~Pad();
    bool update(quint32 mask,int cx,int cy,int rx,int ry);
    void stop();
};
}
