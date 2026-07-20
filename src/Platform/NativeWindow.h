#pragma once

// qnamespace.h, not QtGlobal: the Qt:: enums (Qt::Edges) live here.
#include <QtCore/qnamespace.h>

class QWidget;

/**
 * Platform-specific chrome for the borderless main window.
 *
 * The window is frameless on every platform; what differs is how the OS is
 * asked to move/resize it and whether it can round its own corners:
 *
 *   Windows  - DWM rounded corners + immersive dark mode, drag/resize routed
 *              through WM_NCHITTEST so Aero Snap and the snap layouts flyout
 *              keep working (see MainWindow::nativeEvent).
 *   macOS    - the compositor rounds and shadows frameless windows already;
 *              drag/resize go through Qt's portable QWindow system handles.
 *   Linux    - same portable path; works on both X11 and Wayland.
 */
namespace NativeWindow
{
    /** Rounded corners / dark chrome where the platform supports it. */
    void applyChrome(QWidget *window);

    /**
     * True when the platform handles window dragging and resizing itself
     * through hit-testing, so the widget layer must not reserve resize
     * margins or start system moves on its own.
     */
    bool usesNativeHitTest();

    /** Asks the compositor to start dragging @p window. */
    void startSystemMove(QWidget *window);

    /** Asks the compositor to start resizing @p window from @p edges. */
    void startSystemResize(QWidget *window, Qt::Edges edges);
}
