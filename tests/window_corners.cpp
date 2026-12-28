#include "../apps/desktop/windowcorners.h"
#include <QGuiApplication>
#include <QScreen>
#include <QTest>

class CornerTest : public QObject {
    Q_OBJECT
    static bool correctRegion(QWindow &window, bool rounded) {
        QCoreApplication::processEvents();
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        HRGN mask = CreateRectRgn(0, 0, 0, 0);
        if (!mask) return false;
        const int kind = GetWindowRgn(hwnd, mask);
        RECT outer{}, box{};
        GetWindowRect(hwnd, &outer);
        const int w = outer.right - outer.left, h = outer.bottom - outer.top;
        const int r = qRound(16 * window.devicePixelRatio());
        bool ok = kind == ERROR;
        if (rounded) {
            GetRgnBox(mask, &box);
            ok = kind == COMPLEXREGION && !box.left && !box.top &&
                 box.right == w && box.bottom == h && PtInRegion(mask, w/2, h/2);
            for (int x : {0, w-1}) for (int y : {0, h-1}) {
                const int dx = x ? -1 : 1, dy = y ? -1 : 1;
                ok = ok && !PtInRegion(mask, x, y)
                    && !PtInRegion(mask, x + dx*r/5, y + dy*r/5)
                    && PtInRegion(mask, x + dx*r, y)
                    && PtInRegion(mask, x, y + dy*r);
            }
        }
        if (!ok)
            qWarning() << window.visibility() << "pixels" << QSize(w,h) << "radius" << r
                       << "region" << kind << box.left << box.top << box.right << box.bottom;
        DeleteObject(mask);
        return ok;
    }
private slots:
    void resizeEdges() {
        QWindow w;
        w.setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
        w.setOpacity(0);
        w.resize(400,300);
        w.showNormal();
        WindowCorners corners(&w,20);
        QTRY_VERIFY(w.isVisible());
        auto hwnd = reinterpret_cast<HWND>(w.winId());
        RECT r{};
        QVERIFY(GetWindowRect(hwnd,&r));
        const int inset = qRound(8*w.devicePixelRatio());
        const int expected[]={HTTOPLEFT,HTTOP,HTTOPRIGHT,HTLEFT,HTCLIENT,HTRIGHT,HTBOTTOMLEFT,HTBOTTOM,HTBOTTOMRIGHT};
        int i=0;
        for(auto y:{r.top+inset,(r.top+r.bottom)/2,r.bottom-1-inset})
            for(auto x:{r.left+inset,(r.left+r.right)/2,r.right-1-inset}){
                auto px=x, py=y;
                if(i==1)py=r.top+2;
                if(i==7)py=r.bottom-3;
                if(i==3)px=r.left+2;
                if(i==5)px=r.right-3;
                QCOMPARE(int(SendMessageW(hwnd,WM_NCHITTEST,0,MAKELPARAM(px,py))),expected[i]);
                ++i;
            }
    }
    void shapeFollowsWindow() {
        QWindow window;
        window.setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
        window.setOpacity(0);
        // Keep the normal test windows inside the virtual desktop even at 2x.
        const auto area = window.screen()->availableGeometry();
        qInfo() << "work area" << area << "DPR" << window.devicePixelRatio();
        const QSize normal = area.size().boundedTo({600,420}) * 0.6;
        window.resize(normal);
        window.showNormal();
        WindowCorners corners(&window, 16);
        QTRY_VERIFY(correctRegion(window, true));
        window.resize(normal - QSize(17,13));
        QTRY_VERIFY(correctRegion(window, true));
        window.showMaximized();
        QTRY_VERIFY(correctRegion(window, false));
        window.showNormal();
        QTRY_VERIFY(correctRegion(window, true));
        window.hide();
        window.resize(normal + QSize(14,9));
        window.showNormal();
        QTRY_VERIFY(correctRegion(window, true));
        window.showFullScreen();
        QTRY_VERIFY(correctRegion(window, false));
        window.showNormal();
        QTRY_VERIFY(correctRegion(window, true));
    }
};

QTEST_MAIN(CornerTest)
#include "window_corners.moc"
