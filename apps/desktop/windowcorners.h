#pragma once

#include <QEvent>
#include <QCoreApplication>
#include <QAbstractNativeEventFilter>
#include <QScopedValueRollback>
#include <QWindow>
#include <qt_windows.h>

// A transparent Qt Quick frame alone may leave a rectangular backing
// surface. Give Windows the same outline for painting and hit testing.
class WindowCorners final : public QObject, public QAbstractNativeEventFilter {
public:
    explicit WindowCorners(QWindow *window, int radius)
        : QObject(window), window(window), radius(radius) {
        window->installEventFilter(this);
        QCoreApplication::instance()->installNativeEventFilter(this);
        connect(window, &QWindow::visibilityChanged, this, &WindowCorners::apply);
        apply();
    }

private:
    // Handle the entire frame before Qt Quick controls can consume the drag.
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override {
        if (type != "windows_generic_MSG") return false;
        auto *msg = static_cast<MSG *>(message);
        if (msg->message != WM_NCHITTEST || !window->handle() ||
            msg->hwnd != reinterpret_cast<HWND>(window->winId()) ||
            window->visibility() != QWindow::Windowed || IsZoomed(msg->hwnd)) return false;
        RECT r{};
        if (!GetWindowRect(msg->hwnd, &r)) return false;
        POINT p{short(LOWORD(msg->lParam)), short(HIWORD(msg->lParam))};
        if (!PtInRect(&r, p)) return false;
        const int edge = qRound(7 * window->devicePixelRatio());
        const int corner = qRound(18 * window->devicePixelRatio());
        const int x = qMin(p.x - r.left, r.right - 1 - p.x);
        const int y = qMin(p.y - r.top, r.bottom - 1 - p.y);
        const bool left = p.x - r.left == x, top = p.y - r.top == y;
        if (x < corner && y < corner)
            *result = top ? (left ? HTTOPLEFT : HTTOPRIGHT) : (left ? HTBOTTOMLEFT : HTBOTTOMRIGHT);
        else if (x < edge) *result = left ? HTLEFT : HTRIGHT;
        else if (y < edge) *result = top ? HTTOP : HTBOTTOM;
        else return false;
        return true;
    }

    bool eventFilter(QObject *, QEvent *event) override {
        switch (event->type()) {
        case QEvent::Show:
        case QEvent::Resize:
        case QEvent::DevicePixelRatioChange:
        case QEvent::WindowStateChange:
            apply();
            break;
        default:
            break;
        }
        return false;
    }

    void apply() {
        if (applying || !window->handle() || !window->isVisible() ||
            window->visibility() == QWindow::Minimized) return;
        // SetWindowRgn can synchronously deliver more geometry events.
        QScopedValueRollback<bool> guard(applying, true);
        auto hwnd = reinterpret_cast<HWND>(window->winId());
        if (window->visibility() != QWindow::Windowed) {
            SetWindowRgn(hwnd, nullptr, TRUE);
            return;
        }
        RECT rect{};
        if (!GetWindowRect(hwnd, &rect)) return;
        const int diameter = qRound(2 * radius * window->devicePixelRatio());
        // Work in physical pixels, including on fractional-scale monitors.
        HRGN shape = CreateRoundRectRgn(0, 0, rect.right - rect.left + 1,
                                       rect.bottom - rect.top + 1, diameter, diameter);
        if (shape && !SetWindowRgn(hwnd, shape, TRUE))
            DeleteObject(shape); // Windows takes ownership on success.
    }

    QWindow *window;
    int radius;
    bool applying = false;
};
