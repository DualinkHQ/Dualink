#pragma once
#include <QQmlEngine>
#include <QSettings>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTimer>
#include "protocol/release.hpp"

class QQuickWindow;
class QMenu;
class QSystemTrayIcon;
class QAction;

class DesktopService : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool autoUpdate READ autoUpdate NOTIFY preferencesChanged)
    Q_PROPERTY(bool closeToTray READ closeToTray NOTIFY preferencesChanged)
    Q_PROPERTY(bool startup READ startup NOTIFY preferencesChanged)
    Q_PROPERTY(bool shortcut READ shortcut NOTIFY preferencesChanged)
    Q_PROPERTY(bool trayAvailable READ trayAvailable NOTIFY preferencesChanged)
    Q_PROPERTY(bool setupNeeded READ setupNeeded NOTIFY preferencesChanged)
    Q_PROPERTY(QString updateStatus READ updateStatus NOTIFY updateChanged)
    Q_PROPERTY(QString newVersion READ newVersion NOTIFY updateChanged)
    Q_PROPERTY(int progress READ progress NOTIFY updateChanged)
    Q_PROPERTY(bool settingsError READ settingsError NOTIFY preferencesChanged)
public:
    explicit DesktopService(QObject *parent=nullptr);
    ~DesktopService() override;
    void attach(QQuickWindow *host);
    void removeIntegrations();
    Q_INVOKABLE void restore(bool setup=false);
    bool autoUpdate() const { return automatic; }
    bool closeToTray() const { return minimize; }
    bool startup() const;
    bool shortcut() const;
    bool trayAvailable() const;
    bool setupNeeded() const;
    bool settingsError() const { return failed; }
    QString updateStatus() const { return state; }
    QString newVersion() const { return QString::fromStdString(asset.version); }
    int progress() const { return percent; }
    Q_INVOKABLE bool configure(bool updates,bool onLogin,bool link,bool toTray);
    Q_INVOKABLE void check();
    Q_INVOKABLE void setTrayLabels(const QStringList &labels);
    Q_INVOKABLE bool minimizeToTray();
    Q_INVOKABLE bool install(bool restart);
signals:
    void preferencesChanged();
    void updateChanged();
    void stopRequested();
    void exitRequested();
    void setupRequested();
private:
    void request(bool manifest);
    void status(const QString &value);
    void schedule();
    QSettings prefs;
    QPointer<QQuickWindow> window;
    QNetworkAccessManager network;
    QPointer<QNetworkReply> reply;
    QTimer timer;
    dl::release::Asset asset;
    QString state="idle", installer;
    QStringList captions;
    bool automatic=true, minimize=true, failed=false, review=false;
    int percent=0;
#ifdef Q_OS_WIN
    QMenu *menu=nullptr;
    QSystemTrayIcon *tray=nullptr;
    QAction *showAction=nullptr,*stopAction=nullptr,*quitAction=nullptr;
#endif
};
