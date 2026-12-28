#pragma once
#include "console.hpp"
#include "viewer.h"
#include <QFutureWatcher>
#include <QQuickItem>
#include <QTimer>

class ShellItem : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(GameMonitor *monitor READ monitor WRITE setMonitor NOTIFY monitorChanged FINAL)
    Q_PROPERTY(int modelIndex MEMBER modelIndex NOTIFY poseChanged FINAL)
    Q_PROPERTY(QColor shell MEMBER shell NOTIFY poseChanged FINAL)
    Q_PROPERTY(QColor interior MEMBER interior NOTIFY poseChanged FINAL)
    Q_PROPERTY(double angle MEMBER angle NOTIFY poseChanged FINAL)
    Q_PROPERTY(double yaw MEMBER yaw NOTIFY poseChanged FINAL)
    Q_PROPERTY(double pitch MEMBER pitch NOTIFY poseChanged FINAL)
    Q_PROPERTY(double zoom MEMBER zoom NOTIFY poseChanged FINAL)
    Q_PROPERTY(bool fitWindow MEMBER fitWindow NOTIFY poseChanged FINAL)
    Q_PROPERTY(bool mapping MEMBER mapping NOTIFY poseChanged FINAL)
    Q_PROPERTY(QString assignment MEMBER assignment NOTIFY labelChanged FINAL)
    Q_PROPERTY(bool ready READ ready NOTIFY rendered FINAL)
    Q_PROPERTY(QVariantList hits READ hits NOTIFY rendered FINAL)
public:
    explicit ShellItem(QQuickItem *parent=nullptr);
    GameMonitor *monitor() const {return owner;}
    void setMonitor(GameMonitor *value);
    bool ready() const{return bool(frame);}
    QVariantList hits() const{return frame?frame->targets:QVariantList{};}
    Q_INVOKABLE int hitAt(double x,double y) const;
    Q_INVOKABLE QPointF touch(double x,double y) const;
signals:
    void rendered();
    void poseChanged();
    void labelChanged();
    void monitorChanged();
protected:
    QSGNode *updatePaintNode(QSGNode *n,UpdatePaintNodeData *) override;
private:
    void queue();
    void launch();
    QPointer<GameMonitor> owner;
    using Result=std::shared_ptr<dl::console::Frame>;
    Result frame;
    QFutureWatcher<Result> worker;
    QTimer settle,coalesce;
    bool busy=false,pending=false;
    int modelIndex=4;
    QColor shell{"#264f82"},interior{"#183654"};
    double angle=154,yaw=-7,pitch=17,zoom=1;
    bool mapping=false, fitWindow=false;
    QString assignment;
};
