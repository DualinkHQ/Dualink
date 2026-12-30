#pragma once
#include "network.h"
#include <QQmlEngine>
#include <QQuickItem>
#include <QMediaDevices>
#include <QPointer>
#include <QTimer>

class GameMonitor : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int link READ link NOTIFY stateChanged FINAL)
    Q_PROPERTY(int audio READ audio NOTIFY stateChanged FINAL)
    Q_PROPERTY(int movie READ movie NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool armed READ armed NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool canRequest READ canRequest NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool gamepad READ gamepad NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool inputFailed READ inputFailed NOTIFY stateChanged FINAL)
    Q_PROPERTY(int buttons READ buttons NOTIFY buttonsChanged FINAL)
    Q_PROPERTY(QStringList keyNames READ keyNames CONSTANT FINAL)
    Q_PROPERTY(QList<int> keyMap READ keyMap NOTIFY bindingsChanged FINAL)
    Q_PROPERTY(QList<int> padMap READ padMap NOTIFY bindingsChanged FINAL)
    Q_PROPERTY(bool mappingSaved READ mappingSaved NOTIFY bindingsChanged FINAL)
    Q_PROPERTY(QVariantMap metrics READ metrics NOTIFY stateChanged FINAL)
    Q_PROPERTY(QStringList sources READ sources NOTIFY sourcesChanged FINAL)
    Q_PROPERTY(QStringList sourceIds READ sourceIds NOTIFY sourcesChanged FINAL)
    Q_PROPERTY(QString filename READ filename NOTIFY stateChanged FINAL)
    Q_PROPERTY(QUrl defaultFolder READ defaultFolder CONSTANT FINAL)

public:
    explicit GameMonitor(QObject *parent = nullptr);
    int link() const { return receiver.link; }
    int audio() const { return receiver.sound; }
    int movie() const { return receiver.movie.status; }
    bool armed() const { return receiver.armed; }
    bool ready() const { return receiver.hasFrames(); }
    bool canRequest() const { return receiver.canRequest(); }
    bool gamepad() const { return receiver.gamepad; }
    bool inputFailed() const { return receiver.inputFailed; }
    int buttons() const { return int(receiver.buttons.load()); }
    bool mappingSaved() const { return saved; }
    QStringList keyNames() const;
    QList<int> keyMap() const;
    QList<int> padMap() const;
    QString filename() const { return lastName; }
    QVariantMap metrics() const;
    QStringList sources() const;
    QStringList sourceIds() const;
    QUrl defaultFolder() const;
    QImage image(int panel) const;
    void timed(qint64 duration);
    Q_INVOKABLE bool validAddress(const QString &address) const;
    Q_INVOKABLE bool availableNetwork(const QString &local, const QString &peer) const;
    Q_INVOKABLE void setQuality(int quality, int mbps, bool automatic);
    Q_INVOKABLE void setModern(bool modern);
    Q_INVOKABLE void watchWindow(QObject *window);
    Q_INVOKABLE void sizeDevice(QObject *object, QPointF cursor, qreal steps);
    Q_INVOKABLE void moveDevice(QObject *window, QPointF position);
    Q_INVOKABLE QPointF dragPosition() const { return mouseGlobal; }
    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void start(const QVariantMap &options);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void arm(bool enabled);
    Q_INVOKABLE void press(int key, bool down);
    Q_INVOKABLE void control(int id, bool down);
    Q_INVOKABLE void assign(int id, bool pad, int choice);
    Q_INVOKABLE void matchLetters(bool letters);
    Q_INVOKABLE void resetBindings();
    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void tap(qreal x, qreal y, qreal w, qreal h, bool down);
    Q_INVOKABLE bool save(const QUrl &folder, bool movie);

signals:
    void frameChanged();
    void stateChanged();
    void sourcesChanged();
    void buttonsChanged();
    void bindingsChanged();
    void exitRequested(QObject *window);
    void toggleRequested(QObject *window);

private:
    bool eventFilter(QObject *window, QEvent *event) override;
    QPointF mouseGlobal;
    dl::view::Receiver receiver;
    dl::view::Bindings bindings;
    int previousButtons = 0;
    bool saved = true;
    void applyBindings();
    QMediaDevices mediaDevices;
    QList<QAudioDevice> devices;
    QString lastName;
    QTimer poll;
    quint64 generation = 0;
    int ticks = 0;
    std::atomic_int64_t renderNs{-1};
};

class GameSurface : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(GameMonitor *monitor READ monitor WRITE setMonitor NOTIFY monitorChanged FINAL)
    Q_PROPERTY(int panel READ panel WRITE setPanel NOTIFY panelChanged FINAL)

public:
    explicit GameSurface(QQuickItem *parent = nullptr);
    GameMonitor *monitor() const { return owner; }
    void setMonitor(GameMonitor *value);
    int panel() const { return index; }
    void setPanel(int value);

signals:
    void monitorChanged();
    void panelChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    QPointer<GameMonitor> owner;
    int index = 0;
};
