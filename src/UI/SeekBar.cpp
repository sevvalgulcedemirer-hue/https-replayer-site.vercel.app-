#include "SeekBar.h"

#include <QMouseEvent>
#include <QStyle>

SeekBar::SeekBar(QWidget *parent)
    : QSlider(Qt::Horizontal, parent)
{
    setRange(0, 100000);
    setCursor(Qt::PointingHandCursor);
    setFixedHeight(18);
}

int SeekBar::valueFromPosition(int x) const
{
    return QStyle::sliderValueFromPosition(minimum(), maximum(), x, width());
}

void SeekBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        const int value = valueFromPosition(int(event->position().x()));
        setValue(value);
        emit seekRequested(value);
        event->accept();
        return;
    }
    QSlider::mousePressEvent(event);
}

void SeekBar::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        const int value = valueFromPosition(int(event->position().x()));
        setValue(value);
        emit seekRequested(value);
        event->accept();
        return;
    }
    QSlider::mouseMoveEvent(event);
}

void SeekBar::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragging = false;
    QSlider::mouseReleaseEvent(event);
}
