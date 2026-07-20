#pragma once

#include <QObject>

class PlaybackEngine;
class Settings;

/**
 * AudioManager implements the audio requirements from the PRD:
 *
 *  - Volume 0..125% (boost handled through mpv's volume-max)
 *  - Movie Audio Mode: one-click dynamic range compression + dialogue
 *    enhancement + smart normalization for late-night movie watching.
 */
class AudioManager : public QObject
{
    Q_OBJECT

public:
    explicit AudioManager(PlaybackEngine *engine, Settings *settings,
                          QObject *parent = nullptr);

    int volume() const { return m_volume; }
    bool isMuted() const { return m_muted; }
    bool movieAudioMode() const { return m_movieMode; }

public slots:
    void setVolume(int volume);          // 0..125
    void toggleMute();
    void setMuted(bool muted);
    void setMovieAudioMode(bool enabled);
    void toggleMovieAudioMode();

signals:
    void volumeChanged(int volume);
    void mutedChanged(bool muted);
    void movieAudioModeChanged(bool enabled);

private:
    PlaybackEngine *m_engine = nullptr;
    Settings *m_settings = nullptr;

    int m_volume = 100;
    bool m_muted = false;
    bool m_movieMode = false;
};
