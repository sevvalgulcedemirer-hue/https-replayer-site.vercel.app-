#include "SubtitleManager.h"

#include "Playback/PlaybackEngine.h"
#include "Settings/Settings.h"

#include <QFileInfo>

QString SubtitleManager::defaultFontFamily()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("Segoe UI");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("Helvetica Neue");
#else
    return QStringLiteral("Noto Sans");
#endif
}

SubtitleManager::SubtitleManager(PlaybackEngine *engine, Settings *settings,
                                 QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_settings(settings)
{
    m_fontSize = m_settings->value(QStringLiteral("subtitle/fontSize"), 55).toInt();
    m_fontFamily = m_settings->value(QStringLiteral("subtitle/fontFamily"),
                                     defaultFontFamily()).toString();
    m_position = m_settings->value(QStringLiteral("subtitle/position"), 100).toInt();
    m_opacity = m_settings->value(QStringLiteral("subtitle/opacity"), 100).toInt();
    m_outline = m_settings->value(QStringLiteral("subtitle/outline"), 3.0).toDouble();
    m_shadow = m_settings->value(QStringLiteral("subtitle/shadow"), 0.0).toDouble();

    applyAll();

    // Delay is per-file, reset it whenever a new file loads.
    connect(m_engine, &PlaybackEngine::fileLoaded, this, [this] {
        m_delay = 0.0;
        m_engine->setSubtitleDelay(0.0);
        emit delayChanged(0.0);
    });
}

bool SubtitleManager::isSubtitleFile(const QString &path)
{
    static const QStringList extensions = {
        QStringLiteral("srt"), QStringLiteral("ass"),
        QStringLiteral("ssa"), QStringLiteral("vtt"),
        QStringLiteral("sub"),
    };
    return extensions.contains(QFileInfo(path).suffix().toLower());
}

void SubtitleManager::loadSubtitleFile(const QString &path)
{
    m_engine->addSubtitleFile(path);
}

void SubtitleManager::applyAll()
{
    m_engine->setProperty(QStringLiteral("sub-font-size"), m_fontSize);
    m_engine->setProperty(QStringLiteral("sub-font"), m_fontFamily);
    m_engine->setProperty(QStringLiteral("sub-pos"), m_position);
    m_engine->setProperty(QStringLiteral("sub-border-size"), m_outline);
    m_engine->setProperty(QStringLiteral("sub-shadow-offset"), m_shadow);

    // mpv colours are #AARRGGBB; opacity rides in the alpha channel.
    const int alpha = qBound(0, m_opacity, 100) * 255 / 100;
    const QString color = QStringLiteral("#%1FFFFFF")
        .arg(alpha, 2, 16, QLatin1Char('0')).toUpper();
    m_engine->setProperty(QStringLiteral("sub-color"), color);
}

void SubtitleManager::setFontSize(int pt)
{
    m_fontSize = qBound(20, pt, 120);
    m_settings->setValue(QStringLiteral("subtitle/fontSize"), m_fontSize);
    m_engine->setProperty(QStringLiteral("sub-font-size"), m_fontSize);
}

void SubtitleManager::setFontFamily(const QString &family)
{
    m_fontFamily = family;
    m_settings->setValue(QStringLiteral("subtitle/fontFamily"), family);
    m_engine->setProperty(QStringLiteral("sub-font"), family);
}

void SubtitleManager::setPosition(int percent)
{
    m_position = qBound(0, percent, 150);
    m_settings->setValue(QStringLiteral("subtitle/position"), m_position);
    m_engine->setProperty(QStringLiteral("sub-pos"), m_position);
}

void SubtitleManager::setOpacity(int percent)
{
    m_opacity = qBound(0, percent, 100);
    m_settings->setValue(QStringLiteral("subtitle/opacity"), m_opacity);
    applyAll();
}

void SubtitleManager::setDelay(double seconds)
{
    m_delay = seconds;
    m_engine->setSubtitleDelay(seconds);
    emit delayChanged(seconds);
}

void SubtitleManager::setOutlineSize(double size)
{
    m_outline = qBound(0.0, size, 10.0);
    m_settings->setValue(QStringLiteral("subtitle/outline"), m_outline);
    m_engine->setProperty(QStringLiteral("sub-border-size"), m_outline);
}

void SubtitleManager::setShadowOffset(double offset)
{
    m_shadow = qBound(0.0, offset, 10.0);
    m_settings->setValue(QStringLiteral("subtitle/shadow"), m_shadow);
    m_engine->setProperty(QStringLiteral("sub-shadow-offset"), m_shadow);
}
