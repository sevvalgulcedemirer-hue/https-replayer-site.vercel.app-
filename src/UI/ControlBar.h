#pragma once

#include <QWidget>

class QToolButton;
class QLabel;
class QSlider;
class SeekBar;

/**
 * Bottom control bar, matching the reference design:
 *
 *   00:42  [------------ seek ------------]  45:17
 *   [menu][shot]   |< (-10) (play) (+10) >|   [subs][vol][full]
 *
 * The transport cluster is centred; secondary actions sit at the two edges.
 * Playback speed, Movie Audio Mode and Settings live behind the menu button
 * so the bar itself stays uncluttered.
 */
class ControlBar : public QWidget
{
    Q_OBJECT

public:
    explicit ControlBar(QWidget *parent = nullptr);

    void setPaused(bool paused);
    void setPosition(double seconds);
    void setDuration(double seconds);
    void setVolume(int volume);
    void setMuted(bool muted);
    void setSpeed(double speed);
    void setMovieAudioActive(bool active);
    void setFullscreenActive(bool active);

signals:
    void playPauseClicked();
    void previousClicked();
    void nextClicked();
    void seekBackClicked();      // -10 s
    void seekForwardClicked();   // +10 s
    void seekRequested(double seconds);
    void volumeRequested(int volume);
    void muteToggled();
    void subtitleClicked();
    void screenshotClicked();
    void fullscreenToggled();
    /** Menu button pressed; the window builds the menu at @p globalPos. */
    void menuRequested(const QPoint &globalPos);

private:
    QToolButton *makeButton(const QString &iconName, const QString &tooltip,
                            int size = 22);
    static QString formatTime(double seconds);

    SeekBar *m_seekBar = nullptr;
    QLabel *m_elapsedLabel = nullptr;
    QLabel *m_totalLabel = nullptr;
    QToolButton *m_playButton = nullptr;
    QToolButton *m_volumeButton = nullptr;
    QToolButton *m_fullscreenButton = nullptr;
    QSlider *m_volumeSlider = nullptr;

    double m_duration = 0.0;
    double m_position = 0.0;
    bool m_muted = false;
};
