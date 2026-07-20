#pragma once

#include <QWidget>

class QLabel;
class QToolButton;

/**
 * Custom title bar for the borderless main window: app title on the left,
 * minimize / maximize / close on the right.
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
    void minimizeClicked();
    void maximizeClicked();
    void closeClicked();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    QLabel *m_titleLabel = nullptr;
};
