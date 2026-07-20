#include "AudioManager.h"

#include "Playback/PlaybackEngine.h"
#include "Settings/Settings.h"

namespace {

/**
 * FFmpeg filter graph used by Movie Audio Mode:
 *
 *  - acompressor : tames loud action scenes / explosions
 *  - dynaudnorm  : lifts quiet dialogue back up (smart normalization),
 *                  keeping speech intelligible at low listening volume.
 */
const char *kMovieAudioFilter =
    "acompressor=threshold=-24dB:ratio=3:attack=20:release=250:makeup=4dB,"
    "dynaudnorm=f=250:g=15:p=0.9:m=12";

} // namespace

AudioManager::AudioManager(PlaybackEngine *engine, Settings *settings,
                           QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_settings(settings)
{
    m_volume = m_settings->value(QStringLiteral("audio/volume"), 100).toInt();
    m_movieMode = m_settings->value(QStringLiteral("audio/movieMode"), false).toBool();

    m_engine->setVolume(m_volume);
    if (m_movieMode)
        m_engine->setAudioFilter(QString::fromLatin1(kMovieAudioFilter));

    connect(m_engine, &PlaybackEngine::volumeChanged, this, [this](int volume) {
        if (volume != m_volume) {
            m_volume = volume;
            emit volumeChanged(volume);
        }
    });
    connect(m_engine, &PlaybackEngine::mutedChanged, this, [this](bool muted) {
        if (muted != m_muted) {
            m_muted = muted;
            emit mutedChanged(muted);
        }
    });
}

void AudioManager::setVolume(int volume)
{
    volume = qBound(0, volume, 125);
    if (volume == m_volume)
        return;

    m_volume = volume;
    m_engine->setVolume(volume);
    m_settings->setValue(QStringLiteral("audio/volume"), volume);
    emit volumeChanged(volume);
}

void AudioManager::toggleMute()
{
    setMuted(!m_muted);
}

void AudioManager::setMuted(bool muted)
{
    if (muted == m_muted)
        return;
    m_muted = muted;
    m_engine->setMuted(muted);
    emit mutedChanged(muted);
}

void AudioManager::setMovieAudioMode(bool enabled)
{
    if (enabled == m_movieMode)
        return;

    m_movieMode = enabled;
    m_engine->setAudioFilter(enabled ? QString::fromLatin1(kMovieAudioFilter)
                                     : QString());
    m_settings->setValue(QStringLiteral("audio/movieMode"), enabled);
    emit movieAudioModeChanged(enabled);
}

void AudioManager::toggleMovieAudioMode()
{
    setMovieAudioMode(!m_movieMode);
}
