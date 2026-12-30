#pragma once
#include "session/host.hpp"
#include <QQmlEngine>
#include <QThread>
#include <QSettings>
#include <QMediaCaptureSession>
#include <QVideoSink>
#include <QScreenCapture>
#include <QWindowCapture>
#include <QCapturableWindow>
#include <QPointer>
#include <QScreen>
#include <memory>

class Hub : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantMap cfg READ config NOTIFY changed)
    Q_PROPERTY(QVariantMap live READ live NOTIFY updated)
    Q_PROPERTY(QVariantMap info READ info NOTIFY changed)
public:
    explicit Hub(QObject *parent=nullptr);
    ~Hub() override;
    QVariantMap config() const{return data;}
    QVariantMap live() const{return status;}
    QVariantMap info() const{return resources;}
    Q_INVOKABLE void set(QString k,QVariant value);
    Q_INVOKABLE void run(QString op,QString arg=QString());
    Q_INVOKABLE void choose(QString key,QUrl url);
    Q_INVOKABLE void swapSlots(int a,int b);
    Q_INVOKABLE void setDefaultLabels(const QStringList &labels);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE QString refreshNetworks();
    Q_INVOKABLE void adjustView(int command);
    Q_INVOKABLE bool validAddress(const QString &address) const;
    Q_INVOKABLE bool addDevice(QString name,QString address);
    Q_INVOKABLE bool selectDevice(int index);
    Q_INVOKABLE bool renameDevice(QString name);
    Q_INVOKABLE bool removeDevice();
signals:
    void changed();
    void updated();
    void panic();
    void gameRequested();
private:
    friend class DevicesTest;
    void sync();
    void capture(bool enable);
    void saveKey(const QByteArray &key);
    void watchPairing();
    void openDevices();
    void storeDevice(QSettings *destination=nullptr);
    void loadDevice(int index);
    QString deviceFile() const;
    QString deviceAccount() const;
    QString uniqueName(QString base, int except=-1) const;
    void files();
    void loadProfile(int index);
    QVariantMap data,status,resources;
    QSettings prefs;
    QThread thread;
    dl::Mailbox mailbox;
    dl::Host *host;
    std::unique_ptr<QObject> pairingContext;
    QMediaCaptureSession session;
    QScreenCapture screen;
    QWindowCapture window;
    QVideoSink sink;
    QList<QCapturableWindow> windows;
    QList<QPointer<QScreen>> screens;
    bool sharing=false;
    int profile=0;
    QString deviceDir;
    QStringList deviceFields;
    QVariantMap initialDevice;
    QVariantList devices;
    int selected=-1;
};
