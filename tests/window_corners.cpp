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
