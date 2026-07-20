#include "NativeWindow.h"

#include <QWidget>
#include <QWindow>

#ifdef Q_OS_WIN
#include <dwmapi.h>
#include <windows.h>
#endif

namespace NativeWindow {

void applyChrome(QWidget *window)
{
    if (!window)
        return;

#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(window->winId());

    // Windows 11 rounded corners (DWMWA_WINDOW_CORNER_PREFERENCE = 33,
    // DWMWCP_ROUND = 2). Silently ignored on Windows 10.
    const int cornerPreference = 2;
    DwmSetWindowAttribute(hwnd, 33, &cornerPreference, sizeof(cornerPreference));

    // Dark chrome for system menus and snap layouts
    // (DWMWA_USE_IMMERSIVE_DARK_MODE = 20).
    const BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
#else
    // macOS and the major Linux compositors already round and shadow
    // frameless windows; nothing to opt into.
    Q_UNUSED(window);
#endif
}

bool usesNativeHitTest()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

void startSystemMove(QWidget *window)
{
    if (!window)
        return;
    if (QWindow *handle = window->windowHandle())
        handle->startSystemMove();
}

void startSystemResize(QWidget *window, Qt::Edges edges)
{
    if (!window || !edges)
        return;
    if (QWindow *handle = window->windowHandle())
        handle->startSystemResize(edges);
}

} // namespace NativeWindow
