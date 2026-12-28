#pragma once

#include <QEvent>
#include <QScopedValueRollback>
#include <QWindow>
#include <qt_windows.h>

// A transparent Qt Quick frame alone may leave a rectangular backing
// surface. Give Windows the same outline for painting and hit testing.
class WindowCorners final : public QObject {
public:
    explicit WindowCorners(QWindow *window, int radius)
        : QObject(window), window(window), radius(radius) {
        window->installEventFilter(this);
        connect(window, &QWindow::visibilityChanged, this, &WindowCorners::apply);
        apply();
    }

private:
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
