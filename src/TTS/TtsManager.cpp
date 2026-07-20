#include "TtsManager.h"

#include "Playback/PlaybackEngine.h"
#include "Settings/Settings.h"

#include <QRegularExpression>

#ifdef REPLAYER_HAVE_TTS
#include <QTextToSpeech>
#include <QVoice>
#endif

bool TtsManager::isAvailable()
{
#ifdef REPLAYER_HAVE_TTS
    return true;
#else
    return false;
#endif
}

TtsManager::TtsManager(PlaybackEngine *engine, Settings *settings,
                       QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_settings(settings)
{
    m_enabled = m_settings->value(QStringLiteral("tts/enabled"), false).toBool();
    m_rate = m_settings->value(QStringLiteral("tts/rate"), 0.0).toDouble();
    m_volume = m_settings->value(QStringLiteral("tts/volume"), 0.8).toDouble();

#ifdef REPLAYER_HAVE_TTS
    m_tts = std::make_unique<QTextToSpeech>();
    m_tts->setRate(m_rate);
    m_tts->setVolume(m_volume);

    const int voiceIndex =
        m_settings->value(QStringLiteral("tts/voiceIndex"), 0).toInt();
    const auto voices = m_tts->availableVoices();
    if (voiceIndex >= 0 && voiceIndex < voices.size())
        m_tts->setVoice(voices.at(voiceIndex));
#else
    m_enabled = false;
#endif

    connect(m_engine, &PlaybackEngine::subtitleTextChanged,
            this, &TtsManager::onSubtitleText);
}

TtsManager::~TtsManager() = default;

QStringList TtsManager::availableVoices() const
{
#ifdef REPLAYER_HAVE_TTS
    QStringList names;
    const auto voices = m_tts->availableVoices();
    names.reserve(voices.size());
    for (const QVoice &voice : voices)
        names << voice.name();
    return names;
#else
    return {};
#endif
}

int TtsManager::currentVoiceIndex() const
{
#ifdef REPLAYER_HAVE_TTS
    const auto voices = m_tts->availableVoices();
    const QVoice current = m_tts->voice();
    for (int i = 0; i < voices.size(); ++i)
        if (voices.at(i).name() == current.name())
            return i;
#endif
    return 0;
}

void TtsManager::setEnabled(bool enabled)
{
    if (!isAvailable())
        enabled = false;
    if (enabled == m_enabled)
        return;

    m_enabled = enabled;
    m_settings->setValue(QStringLiteral("tts/enabled"), enabled);
#ifdef REPLAYER_HAVE_TTS
    if (!enabled)
        m_tts->stop();
#endif
    emit enabledChanged(enabled);
}

void TtsManager::setVoiceIndex(int index)
{
#ifdef REPLAYER_HAVE_TTS
    const auto voices = m_tts->availableVoices();
    if (index < 0 || index >= voices.size())
        return;
    m_tts->setVoice(voices.at(index));
    m_settings->setValue(QStringLiteral("tts/voiceIndex"), index);
#else
    Q_UNUSED(index);
#endif
}

void TtsManager::setRate(double rate)
{
    m_rate = qBound(-1.0, rate, 1.0);
    m_settings->setValue(QStringLiteral("tts/rate"), m_rate);
#ifdef REPLAYER_HAVE_TTS
    m_tts->setRate(m_rate);
#endif
}

void TtsManager::setVolume(double volume)
{
    m_volume = qBound(0.0, volume, 1.0);
    m_settings->setValue(QStringLiteral("tts/volume"), m_volume);
#ifdef REPLAYER_HAVE_TTS
    m_tts->setVolume(m_volume);
#endif
}

void TtsManager::onSubtitleText(const QString &text)
{
    if (!m_enabled)
        return;

#ifdef REPLAYER_HAVE_TTS
    // Strip ASS override tags and line breaks before speaking.
    static const QRegularExpression assTags(QStringLiteral("\\{[^}]*\\}"));
    QString clean = text;
    clean.remove(assTags);
    clean.replace(QLatin1Char('\n'), QLatin1Char(' '));
    clean = clean.trimmed();

    if (clean.isEmpty() || clean == m_lastSpoken)
        return;

    m_lastSpoken = clean;
    m_tts->stop();
    m_tts->say(clean);
#else
    Q_UNUSED(text);
#endif
}
