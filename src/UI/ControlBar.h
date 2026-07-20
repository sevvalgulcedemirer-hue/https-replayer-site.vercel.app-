#pragma once

#include <QWidget>

class QToolButton;
class QLabel;
class QSlider;
class QComboBox;
class SeekBar;

/**
 * Bottom control bar, matching the reference UI:
 *
 *  [seek bar spanning full width]
 *  [prev][frame-][play][frame+][next]  time / duration ... [vol][speed]
 *  [movie-audio][subtitle][screenshot][playlist][settings][fullscreen]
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
    void stopClicked();
    void previousClicked();
    void nextClicked();
    void frameBackClicked();
    void frameForwardClicked();
    void seekRequested(double seconds);
    void volumeRequested(int volume);
    void muteToggled();
    void speedRequested(double speed);
    void movieAudioToggled();
    void subtitleClicked();
    void screenshotClicked();
    void playlistToggled();
    void settingsClicked();
    void fullscreenToggled();

private:
    QToolButton *makeButton(const QString &iconName, const QString &tooltip,
                            bool checkable = false);
    static QString formatTime(double seconds);

    SeekBar *m_seekBar = nullptr;
    QLabel *m_timeLabel = nullptr;
    QToolButton *m_playButton = nullptr;
    QToolButton *m_muteButton = nullptr;
    QToolButton *m_movieAudioButton = nullptr;
    QToolButton *m_fullscreenButton = nullptr;
    QSlider *m_volumeSlider = nullptr;
    QComboBox *m_speedCombo = nullptr;

    double m_duration = 0.0;
    double m_position = 0.0;
};
