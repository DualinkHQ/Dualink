#include "hub.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QRawFont>
#include <QSet>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QTest>
#include <QUuid>

class DevicesTest : public QObject {
    Q_OBJECT
    QTemporaryDir tmp;
private slots:
    void initTestCase(){
        QVERIFY(tmp.isValid());
        QCoreApplication::setOrganizationName("DualinkTests");
        QCoreApplication::setApplicationName("Profiles-"+QUuid::createUuid().toString(QUuid::Id128));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,tmp.path());
        QStandardPaths::setTestModeEnabled(true);
        QSettings old;
        old.setValue("knownDevices",QVariantMap{{"192.168.40.12",4}});
        old.setValue("lastDevice",4);
        old.setValue("shell4","#bc1900");
        old.sync();
    }
    void bundledFontCoversTranslations(){
        const QString path=QFINDTESTDATA("../apps/desktop/ui-cjk.otf");
        const QRawFont fallback(path,16);
        QVERIFY(fallback.isValid());
        const QDir desktop=QFileInfo(path).absoluteDir();
        QSet<uint> needed;
        for(const QDir &folder:{desktop,QDir(desktop.filePath("../../libs/viewer"))}){
            const auto files=folder.entryList({"*.qml"},QDir::Files);
            QVERIFY(!files.isEmpty());
            for(const auto &name:files){
                QFile qml(folder.filePath(name));
                QVERIFY(qml.open(QFile::ReadOnly));
                for(const auto point:QString::fromUtf8(qml.readAll()).toUcs4())
                    if(point>=0x3000)needed.insert(point);
            }
        }
        for(uint point:needed)
            QVERIFY2(fallback.supportsCharacter(point),qPrintable(QString("Missing U+%1").arg(point,4,16,QChar('0'))));
    }
    void languageAndCustomLabels(){
        {
            Hub h;
#ifdef Q_OS_WIN
            QCOMPARE(h.config()["language"].toInt(), 1);
            QCOMPARE(QSettings().value("language").toInt(), 1);
#endif
            const int system=h.info()["systemLanguage"].toInt();
            QVERIFY(system>=1 && system<=6);
            for(int i=0;i<=6;++i){
                h.set("language",i);
                QCOMPARE(h.config()["language"].toInt(),i);
            }
            h.set("label1",QStringLiteral("My custom key"));
            const QStringList defaults(12,QStringLiteral("播放"));
            h.setDefaultLabels(defaults);
            QCOMPARE(h.config()["label0"].toString(),defaults.first());
            QCOMPARE(h.config()["label1"].toString(),QStringLiteral("My custom key"));
        }
        Hub saved;
        QCOMPARE(saved.config()["language"].toInt(),6);
        QCOMPARE(saved.config()["label1"].toString(),QStringLiteral("My custom key"));
        saved.set("language",0);
    }
    void autoShareOnConnection(){
        Hub h;
        QVERIFY(h.config()["video"].toBool());
        QVERIFY(!h.config()["audio"].toBool() && !h.config()["input"].toBool());
        QVERIFY(!h.live()["active"].toBool());
        h.set("source",0);
        QVERIFY(h.config()["video"].toBool());
        h.set("video",false);
        h.set("source",0);
        QVERIFY(!h.config()["video"].toBool());
        Hub reopened;
        QVERIFY(reopened.config()["video"].toBool());
    }
    void shareTargetDisappearsBeforeConnection(){
        Hub h;
        QVERIFY(!h.screens.isEmpty());
        // A window was selected while waiting, then disappeared from the next list.
        h.windows.append(QCapturableWindow{});
        h.set("source",h.screens.size());
        h.refresh();
        QCOMPARE(h.config()["source"].toInt(),-1);
        QVERIFY(!h.config()["video"].toBool());
        h.refresh();
        h.loadDevice(h.info()["selected"].toInt());
        h.set("video",true);
        QVERIFY(!h.config()["video"].toBool());
        h.set("source",0);
        QVERIFY(h.config()["video"].toBool());

        // A destroyed QScreen clears the guarded pointer before re-enumeration.
        h.screens[0].clear();
        h.refresh();
        QCOMPARE(h.config()["source"].toInt(),-1);
        QVERIFY(!h.config()["video"].toBool());
    }
    void refreshKeepsSourceAndPausesActiveSharing(){
        Hub h;
        const auto screen=h.screens.value(0);
        QVERIFY(screen);
        h.screens.prepend(QPointer<QScreen>{});
        h.set("source",1);
        h.refresh();
        QCOMPARE(h.screens.value(h.config()["source"].toInt()),screen);
        QVERIFY(h.config()["video"].toBool());
        h.status["active"]=true;
        h.refresh();
        QVERIFY(!h.config()["video"].toBool());
        QCOMPARE(h.screens.value(h.config()["source"].toInt()),screen);
    }
    void networkRefreshPreservesSharing(){
        Hub h;
        h.resources["ips"]=QStringList{"192.0.2.10"};
        h.data["local"]="192.0.2.10";
        h.data["audio"]=true;
        h.data["switchScreens"]=true;
        h.status["active"]=true;
        const auto before=h.config();
        const auto suggested=h.refreshNetworks();
        const auto addresses=h.info()["ips"].toStringList();
        QVERIFY(addresses.contains("127.0.0.1"));
        QVERIFY(addresses.contains(suggested));
        QCOMPARE(h.info()["names"].toStringList().size(),addresses.size());
        QCOMPARE(h.config(),before);
    }
    void explicitLoopbackSurvivesAdapterRefresh(){
        Hub h;
        const QString loopback="127.0.0.1";
        h.set("local",loopback);
        QCOMPARE(h.refreshNetworks(),loopback);
        h.refresh();
        QCOMPARE(h.config()["local"].toString(),loopback);
        QSettings().remove("local");
    }
    void viewControls(){
        Hub h;
        h.adjustView(0);
        QCOMPARE(h.config()["zoom"].toDouble(),1.);
        h.adjustView(1);
        QVERIFY(h.config()["fillScreen"].toBool());
        QVERIFY(h.config()["follow"].toBool());
        h.adjustView(3);
        QCOMPARE(h.config()["zoom"].toDouble(),1.5);
        h.adjustView(5);
        QCOMPARE(h.config()["panX"].toInt(),40);
        QVERIFY(!h.config()["follow"].toBool());
        h.adjustView(10);
        QCOMPARE(h.config()["source"].toInt(),0);
        h.adjustView(0);
    }
    void separateProfiles(){
        Hub h;
        QCOMPARE(h.info()["selected"].toInt(),0);
        QCOMPARE(h.config()["ip"].toString(),"192.168.40.12");
        QVERIFY(h.renameDevice("Blue"));
        QVERIFY(!h.addDevice("Invalid","0.0.0.0"));
        QVERIFY(h.addDevice("Blue","192.168.40.13"));
        QCOMPARE(h.info()["deviceName"].toString(),"Blue (2)");
        QCOMPARE(h.config()["ip"].toString(),"192.168.40.13");
        QVERIFY(h.config()["shell4"].toString()!="#bc1900");
        h.set("deviceMode",5);
        h.set("shell4","#0080ff");
        h.set("openAngle",139);
        h.set("input",true);
        QVERIFY(h.selectDevice(0));
        QCOMPARE(h.config()["shell4"].toString(),"#bc1900");
        QVERIFY(!h.config()["input"].toBool());
        QVERIFY(h.selectDevice(1));
        QVERIFY(h.renameDevice("Ocean"));
        QVERIFY(!h.selectDevice(99));
    }
    void restartAndRemove(){
        Hub h;
        QCOMPARE(h.info()["deviceName"].toString(),"Ocean");
        QCOMPARE(h.config()["ip"].toString(),"192.168.40.13");
        QCOMPARE(h.config()["shell4"].toString(),"#0080ff");
        QCOMPARE(h.config()["openAngle"].toInt(),139);
        QVERIFY(h.removeDevice());
        QCOMPARE(h.info()["deviceNames"].toStringList(),QStringList{"Blue"});
        QCOMPARE(h.config()["ip"].toString(),"192.168.40.12");
        QCOMPARE(h.config()["shell4"].toString(),"#bc1900");
        QVERIFY(h.addDevice("Second","192.168.40.12"));
        QCOMPARE(h.info()["deviceNames"].toStringList().size(),2);
        QVERIFY(h.selectDevice(0));
        QCOMPARE(h.info()["deviceName"].toString(),"Blue");
    }
    void pairingSaveFailureAndRetry(){
        Hub h;
        h.deviceDir=tmp.path();
        QVERIFY(h.addDevice("Pairing retry","192.168.40.16"));
        const auto index=h.info()["selected"].toInt();
        const auto path=h.deviceFile();
        // A directory at the target path makes the first save fail even as admin.
        QVERIFY(QDir().mkdir(path));
        const QByteArray key(32,'x');
        QMetaObject::invokeMethod(h.host,[host=h.host,key]{
            host->command("restore",QString::fromLatin1(key.toBase64()));
            emit host->keyChanged(key);
        },Qt::BlockingQueuedConnection);
        QTRY_VERIFY(h.info()["saveFailed"].toBool());
        QTRY_VERIFY(h.live()["paired"].toBool());
        QVERIFY(QDir().rmdir(path));
#ifndef Q_OS_MACOS
        // Keep CI independent of access to a logged-in user's macOS Keychain.
        h.run("retrySave");
        QTRY_VERIFY(!h.info()["saveFailed"].toBool());
        h.loadDevice(index);
        QVERIFY(h.live()["paired"].toBool());
        QVERIFY(QFile::remove(path));
#endif
        QVERIFY(QDir().mkdir(path));
        h.saveKey(key);
        QVERIFY(h.info()["saveFailed"].toBool());
        QVERIFY(QDir().rmdir(path));
        h.run("retrySave");
        QVERIFY(h.addDevice("Different console","192.168.40.17"));
        QCoreApplication::processEvents();
        QVERIFY(!QFileInfo::exists(h.deviceFile()));
        QVERIFY(!h.info()["saveFailed"].toBool());
    }
};
QTEST_MAIN(DevicesTest)
#include "devices.moc"
