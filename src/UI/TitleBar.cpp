#include "TitleBar.h"

#include "Platform/NativeWindow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QToolButton>

namespace {
QToolButton *makeCaptionButton(QWidget *parent, const QString &icon,
                               const QString &tooltip)
{
    auto *button = new QToolButton(parent);
    button->setIcon(QIcon(QStringLiteral(":/icons/%1.svg").arg(icon)));
    button->setIconSize(QSize(12, 12));
    button->setFixedSize(38, 30);
    button->setToolTip(tooltip);
    button->setAutoRaise(true);
    return button;
}
} // namespace

TitleBar::TitleBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("titleBar"));
    setFixedHeight(36);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 0, 0, 0);
    layout->setSpacing(0);

    auto *back = new QToolButton(this);
    back->setObjectName(QStringLiteral("backButton"));
    back->setIcon(QIcon(QStringLiteral(":/icons/back.svg")));
    back->setIconSize(QSize(20, 20));
    back->setFixedSize(40, 32);
    back->setToolTip(tr("Library"));
    back->setCursor(Qt::PointingHandCursor);
    back->setAutoRaise(true);
    connect(back, &QToolButton::clicked, this, &TitleBar::backClicked);
    layout->addWidget(back);

    layout->addStretch();

    auto *minimize = makeCaptionButton(this, QStringLiteral("minimize"),
                                       tr("Minimize"));
    connect(minimize, &QToolButton::clicked, this, &TitleBar::minimizeClicked);
    layout->addWidget(minimize);

    auto *maximize = makeCaptionButton(this, QStringLiteral("maximize"),
                                       tr("Maximize / Restore"));
    connect(maximize, &QToolButton::clicked, this, &TitleBar::maximizeClicked);
    layout->addWidget(maximize);

    auto *close = makeCaptionButton(this, QStringLiteral("close"), tr("Close"));
    connect(close, &QToolButton::clicked, this, &TitleBar::closeClicked);
    layout->addWidget(close);
}

void TitleBar::setTitle(const QString &title)
{
    // No title text in this design; the name goes to the window itself so the
    // taskbar / app switcher still shows what is playing.
    if (QWidget *top = window())
        top->setWindowTitle(title.isEmpty() ? QStringLiteral("RePlayer") : title);
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    // On Windows the drag is already claimed by WM_NCHITTEST; starting a
    // second move here would fight it.
    if (event->button() == Qt::LeftButton && !NativeWindow::usesNativeHitTest()) {
        NativeWindow::startSystemMove(window());
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        emit maximizeClicked();
    QWidget::mouseDoubleClickEvent(event);
}
