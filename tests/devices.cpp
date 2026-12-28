#include "hub.h"
#include <QGuiApplication>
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
    void languageAndCustomLabels(){
        {
            Hub h;
#ifdef Q_OS_WIN
            QCOMPARE(h.config()["language"].toInt(), 1);
            QCOMPARE(QSettings().value("language").toInt(), 1);
#endif
            const int system=h.info()["systemLanguage"].toInt();
            QVERIFY(system>=1 && system<=5);
            for(int i=0;i<=5;++i){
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
        QCOMPARE(saved.config()["language"].toInt(),5);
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
};
QTEST_MAIN(DevicesTest)
#include "devices.moc"
