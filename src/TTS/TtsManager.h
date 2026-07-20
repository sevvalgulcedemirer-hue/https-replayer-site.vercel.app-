#pragma once

#include <QObject>
#include <QStringList>

#include <memory>

class QTextToSpeech;
class PlaybackEngine;
class Settings;

/**
 * TtsManager reads subtitle lines aloud using the platform speech engine
 * (SAPI on Windows, NSSpeechSynthesizer on macOS, speech-dispatcher on
 * Linux) through Qt TextToSpeech. It listens to mpv's "sub-text" property
 * so it works with embedded and external subtitles alike.
 *
 * Qt TextToSpeech is an optional Qt module. When it is missing at build
 * time the class keeps its full API but becomes inert, and isAvailable()
 * returns false so the UI can grey the feature out instead of lying.
 */
class TtsManager : public QObject
{
    Q_OBJECT

public:
    explicit TtsManager(PlaybackEngine *engine, Settings *settings,
                        QObject *parent = nullptr);
    ~TtsManager() override;

    /** False when Qt TextToSpeech was unavailable at build time. */
    static bool isAvailable();

    bool isEnabled() const { return m_enabled; }
    QStringList availableVoices() const;
    int currentVoiceIndex() const;
    double rate() const { return m_rate; }
    double volume() const { return m_volume; }

public slots:
    void setEnabled(bool enabled);
    void setVoiceIndex(int index);
    void setRate(double rate);     // -1.0 .. 1.0
    void setVolume(double volume); // 0.0 .. 1.0

signals:
    void enabledChanged(bool enabled);

private slots:
    void onSubtitleText(const QString &text);

private:
    PlaybackEngine *m_engine = nullptr;
    Settings *m_settings = nullptr;
#ifdef REPLAYER_HAVE_TTS
    std::unique_ptr<QTextToSpeech> m_tts;
#endif

    bool m_enabled = false;
    double m_rate = 0.0;
    double m_volume = 0.8;
    QString m_lastSpoken;
};
