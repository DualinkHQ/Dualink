#pragma once
#include "transport.hpp"
#include <QCryptographicHash>
#include <QTemporaryFile>
#include <QElapsedTimer>
#include <QDir>

namespace dl {
class Transfer {
    enum Phase { Idle, WaitBegin, WaitReady, Sending, Receiving, WaitDone } phase=Idle;
    QDir root;
    QString path, requested;
    QFile source;
    std::unique_ptr<QTemporaryFile> dest;
    QCryptographicHash hash{QCryptographicHash::Sha256};
    quint32 size=0, count=0;
    QElapsedTimer last;
    bool validRoot() const;
    void cancel(Transport &peer,QString why);
public:
    static bool safeName(const QByteArray &name);
    QString status;
    QStringList remote;
    void setRoot(QString directory);
    void clear();
    QStringList inventory() const;
    bool busy() const {return phase!=Idle;}
    int percent() const {return int(count*100ull/qMax(1u,size));}
    void command(Transport &peer,QString cmd,QString name);
    void receive(Transport &peer,const Message &m);
    void tick(Transport &peer);
};
}
