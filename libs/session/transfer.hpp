#pragma once
#include "transport.hpp"
#include <QCryptographicHash>
#include <QTemporaryFile>
#include <QElapsedTimer>
#include <QDir>
#include <QVariantMap>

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
    QElapsedTimer listWait;
    bool needsFreshList=false;
    bool validRoot() const;
    void cancel(Transport &peer,QString why);
public:
    static bool safeName(const QByteArray &name);
    QString status;
    QStringList remote;
    QVariantMap remoteSizes;
    QString filename;
    bool toSD=false;
    quint64 revision=0;
    bool listing() const {return listWait.isValid();}
    void reset();
    void setRoot(QString directory, bool connected=false);
    void clear();
    QStringList inventory() const;
    QVariantMap sizes(const QStringList &names) const;
    bool available() const { return validRoot(); }
    bool busy() const {return phase!=Idle;}
    int percent() const {return int(count*100ull/qMax(1u,size));}
    void command(Transport &peer,QString cmd,QString name);
    void receive(Transport &peer,const Message &m);
    void tick(Transport &peer);
};
}
