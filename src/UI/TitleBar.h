#pragma once

#include <QWidget>

class QToolButton;

/**
 * Custom title bar for the borderless main window: a back chevron on the
 * left, minimize / maximize / close on the right. The design carries no
 * title text - the file name shows in the window/taskbar entry instead.
 *
 * Dragging is delegated to the platform. On Windows that happens through
 * WM_NCHITTEST in MainWindow (so Aero Snap keeps working); elsewhere this
 * widget starts a system move itself.
 */
class TitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QWidget *parent = nullptr);

    void setTitle(const QString &title);

signals:
    /** The back chevron: opens the library so another file can be picked. */
    void backClicked();
    void minimizeClicked();
    void maximizeClicked();
    void closeClicked();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

};
