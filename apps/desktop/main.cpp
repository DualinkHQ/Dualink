#include <QGuiApplication>
#include <QFontDatabase>
#include <QQmlApplicationEngine>
#include <QIcon>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QTimer>
#include <QDir>
#include <QTemporaryDir>
#include <QImageReader>
#include <QFile>
#include <cstdio>
#ifdef Q_OS_WIN
#include "windowcorners.h"
#endif

static void installUiFallbacks(){
    // Prefer installed families for user-supplied text beyond the UI subset.
    const bool ja=QFontDatabase::families(QFontDatabase::Japanese).isEmpty();
    const bool ko=QFontDatabase::families(QFontDatabase::Korean).isEmpty();
    const bool zh=QFontDatabase::families(QFontDatabase::SimplifiedChinese).isEmpty()
               || QFontDatabase::families(QFontDatabase::TraditionalChinese).isEmpty();
    if(!ja && !ko && !zh)return;
    const int id=QFontDatabase::addApplicationFont(":/qt/qml/Dualink/Desktop/ui-cjk.otf");
    const auto family=QFontDatabase::applicationFontFamilies(id).value(0);
    if(family.isEmpty())return;
    if(ko)QFontDatabase::addApplicationFallbackFontFamily(QChar::Script_Hangul,family);
    if(ja || zh)QFontDatabase::addApplicationFallbackFontFamily(QChar::Script_Han,family);
    if(ja){
        QFontDatabase::addApplicationFallbackFontFamily(QChar::Script_Hiragana,family);
        QFontDatabase::addApplicationFallbackFontFamily(QChar::Script_Katakana,family);
    }
}

int main(int argc,char **argv){
    QQuickWindow::setDefaultAlphaBuffer(true);
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QGuiApplication app(argc,argv);
    installUiFallbacks();
    app.setApplicationName("Dualink");
    app.setOrganizationName("DualinkHQ");
    app.setApplicationVersion("0.0.1");
    app.setWindowIcon(QIcon(":/qt/qml/Dualink/Desktop/dualink.png"));
    QQuickStyle::setStyle("Basic");
    QImageReader::setAllocationLimit(128);
    const auto args=app.arguments();
    QTemporaryDir review;
    int index=args.indexOf("--review");
    if(index>=0){
        app.setApplicationName("DualinkReview");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,review.path());
    }
    QQmlApplicationEngine engine;
    QObject::connect(&engine,&QQmlApplicationEngine::objectCreationFailed,&app,[](){QCoreApplication::exit(1);},Qt::QueuedConnection);
    engine.loadFromModule("Dualink.Desktop","Main");
    if(engine.rootObjects().isEmpty())return 1;
    auto w=qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if(!w)return 1;
#ifdef Q_OS_WIN
    // Leave the transparent handheld and screen-only outputs unmasked.
    new WindowCorners(w,w->property("cornerRadius").toInt());
#endif
    if(index>=0){
        if(index+1>=args.size())return 2;
        w->setFlag(Qt::WindowTransparentForInput,true);
        w->setFlag(Qt::WindowDoesNotAcceptFocus,true);
        w->show();
        const QString folder=args[index+1];
        QDir().mkpath(folder);
        auto *timer=new QTimer(&app);
        timer->setInterval(850);
        const bool allModels=args.contains("--models");
        QObject::connect(timer,&QTimer::timeout,&app,[w,folder,timer,allModels]{
            static int step=-1;
            static const QStringList names={"connection","viewer","remote","controls","panel","files","settings"};
            if(step>=0){
                const auto name=step<14 ? names[step%7]+(step<7?"-en":"-ja") :
                    step==14?QStringLiteral("appearance"):step<21?QString("model-%1").arg(step-15):
                    QStringList{"game-start","game-settings","network","add-device","switch-device","manage-device","network-2","dropdown-dark","dropdown-light","device-light","color-picker"}.at(step-21);
                if(!w->grabWindow().save(folder+"/"+name+".png"))QCoreApplication::exit(4);
            }
            if(++step>=(allModels?32:14)){timer->stop();QCoreApplication::quit();return;}
            timer->setInterval(step>=14 ? (step==14?3600:1800) : step%7==1 ? 3600 : step%7==3 || step%7==0 ? 2000 : 560);
            QMetaObject::invokeMethod(w,"review",Q_ARG(int,step));
        });
        timer->start();
    }
    return app.exec();
}
