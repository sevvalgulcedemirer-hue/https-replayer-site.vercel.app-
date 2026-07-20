#pragma once

#include <QObject>

class PlaybackEngine;
class Settings;

/**
 * SubtitleManager owns every subtitle-related user preference (size,
 * position, opacity, delay, outline) and pushes it into mpv. Persisted
 * values are restored on startup and re-applied whenever a file loads.
 *
 * Supported formats (via libmpv/FFmpeg): SRT, ASS, SSA, VTT and more.
 */
class SubtitleManager : public QObject
{
    Q_OBJECT

public:
    explicit SubtitleManager(PlaybackEngine *engine, Settings *settings,
                             QObject *parent = nullptr);

    static bool isSubtitleFile(const QString &path);

    /** UI font that exists on the current platform, used as the default. */
    static QString defaultFontFamily();

    int fontSize() const { return m_fontSize; }
    int position() const { return m_position; }
    int opacity() const { return m_opacity; }
    double delay() const { return m_delay; }
    double outlineSize() const { return m_outline; }
    double shadowOffset() const { return m_shadow; }
    QString fontFamily() const { return m_fontFamily; }

public slots:
    void loadSubtitleFile(const QString &path);
    void setFontSize(int pt);          // 20..120 (mpv scale units)
    void setFontFamily(const QString &family);
    void setPosition(int percent);     // 0 (top) .. 150 (below bottom)
    void setOpacity(int percent);      // 0..100
    void setDelay(double seconds);
    void setOutlineSize(double size);
    void setShadowOffset(double offset);   // 0..10, 0 disables the shadow

signals:
    void delayChanged(double seconds);

private:
    void applyAll();

    PlaybackEngine *m_engine = nullptr;
    Settings *m_settings = nullptr;

    int m_fontSize = 55;
    QString m_fontFamily;
    int m_position = 100;
    int m_opacity = 100;
    double m_delay = 0.0;
    double m_outline = 3.0;
    double m_shadow = 0.0;
};
