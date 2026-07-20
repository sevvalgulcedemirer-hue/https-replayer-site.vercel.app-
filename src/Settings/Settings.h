#pragma once

#include <QObject>
#include <QSettings>
#include <QVariant>

/**
 * Thin, injectable wrapper around QSettings. Keeps persistence behind a
 * single interface so no other module touches QSettings directly.
 */
class Settings : public QObject
{
    Q_OBJECT

public:
    explicit Settings(QObject *parent = nullptr);

    QVariant value(const QString &key, const QVariant &fallback = {}) const;
    void setValue(const QString &key, const QVariant &value);

    // Frequently used, strongly-typed accessors ----------------------------
    QString accentColor() const;
    void setAccentColor(const QString &hex);

    /** mpv hwdec value: "auto-safe" (default), "no", "d3d11va", "dxva2",
        "nvdec", "qsv", "videotoolbox", "vaapi", ... */
    QString hardwareDecoding() const;
    void setHardwareDecoding(const QString &value);

    /** mpv tone-mapping curve for HDR content. */
    QString toneMapping() const;
    void setToneMapping(const QString &value);

    QString screenshotDirectory() const;
    void setScreenshotDirectory(const QString &dir);

    QString screenshotFormat() const; // "png" | "jpg"
    void setScreenshotFormat(const QString &format);

    // Media library ---------------------------------------------------------
    QStringList recentFiles() const;
    void addRecentFile(const QString &path);
    void clearRecentFiles();

    /** Pinned files, kept in pin order and never evicted by the recent cap. */
    QStringList favorites() const;
    bool isFavorite(const QString &path) const;
    void setFavorite(const QString &path, bool favorite);

    /** Last playback position per file, so a title resumes where it stopped. */
    double watchPosition(const QString &path) const;
    void setWatchPosition(const QString &path, double seconds);

signals:
    void changed(const QString &key);

private:
    mutable QSettings m_settings;
};
