#pragma once

#include <QSlider>

/**
 * SeekBar is a click-to-seek slider: clicking anywhere on the groove jumps
 * straight to that position (like PotPlayer / YouTube), instead of the
 * default page-step behaviour.
 */
class SeekBar : public QSlider
{
    Q_OBJECT

public:
    explicit SeekBar(QWidget *parent = nullptr);

    /**
     * True while the user is scrubbing. QSlider::isSliderDown() stays false
     * here because the custom press handler never reaches the base class, so
     * position updates must consult this instead or they fight the scrub.
     */
    bool isDragging() const { return m_dragging; }

signals:
    /** Emitted with the target position (in slider units) on click/drag. */
    void seekRequested(int value);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int valueFromPosition(int x) const;
    bool m_dragging = false;
};
