#include "Settings.h"

#include <QCryptographicHash>
#include <QStandardPaths>

namespace {
constexpr int kMaxRecentFiles = 20;
}

Settings::Settings(QObject *parent)
    : QObject(parent)
    , m_settings(QSettings::IniFormat, QSettings::UserScope,
                 QStringLiteral("RePlayer"), QStringLiteral("RePlayer"))
{
}

QVariant Settings::value(const QString &key, const QVariant &fallback) const
{
    return m_settings.value(key, fallback);
}

void Settings::setValue(const QString &key, const QVariant &value)
{
    m_settings.setValue(key, value);
    emit changed(key);
}

QString Settings::accentColor() const
{
    return value(QStringLiteral("theme/accent"),
                 QStringLiteral("#00FF66")).toString();
}

void Settings::setAccentColor(const QString &hex)
{
    setValue(QStringLiteral("theme/accent"), hex);
}

QString Settings::hardwareDecoding() const
{
    return value(QStringLiteral("playback/hwdec"),
                 QStringLiteral("auto-safe")).toString();
}

void Settings::setHardwareDecoding(const QString &v)
{
    setValue(QStringLiteral("playback/hwdec"), v);
}

QString Settings::toneMapping() const
{
    return value(QStringLiteral("playback/toneMapping"),
                 QStringLiteral("auto")).toString();
}

void Settings::setToneMapping(const QString &v)
{
    setValue(QStringLiteral("playback/toneMapping"), v);
}

QString Settings::screenshotDirectory() const
{
    const QString fallback =
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
        + QStringLiteral("/RePlayer");
    return value(QStringLiteral("screenshot/directory"), fallback).toString();
}

void Settings::setScreenshotDirectory(const QString &dir)
{
    setValue(QStringLiteral("screenshot/directory"), dir);
}

QString Settings::screenshotFormat() const
{
    return value(QStringLiteral("screenshot/format"),
                 QStringLiteral("png")).toString();
}

void Settings::setScreenshotFormat(const QString &format)
{
    setValue(QStringLiteral("screenshot/format"), format);
}

QStringList Settings::recentFiles() const
{
    return value(QStringLiteral("library/recentFiles")).toStringList();
}

void Settings::addRecentFile(const QString &path)
{
    QStringList recent = recentFiles();
    recent.removeAll(path);
    recent.prepend(path);
    while (recent.size() > kMaxRecentFiles)
        recent.removeLast();
    setValue(QStringLiteral("library/recentFiles"), recent);
}

void Settings::clearRecentFiles()
{
    setValue(QStringLiteral("library/recentFiles"), QStringList());
}

QStringList Settings::favorites() const
{
    return value(QStringLiteral("library/favorites")).toStringList();
}

bool Settings::isFavorite(const QString &path) const
{
    return favorites().contains(path);
}

void Settings::setFavorite(const QString &path, bool favorite)
{
    QStringList pinned = favorites();
    if (favorite) {
        if (pinned.contains(path))
            return;
        pinned.prepend(path);
    } else if (!pinned.removeOne(path)) {
        return;
    }
    setValue(QStringLiteral("library/favorites"), pinned);
}

namespace {
/**
 * File paths contain '/' and '\', which QSettings would turn into group
 * separators, so they are hashed into a flat, stable key instead.
 */
QString watchKey(const QString &path)
{
    const QByteArray digest = QCryptographicHash::hash(
        path.toUtf8(), QCryptographicHash::Sha1).toHex();
    return QStringLiteral("library/watched/") + QString::fromLatin1(digest);
}
} // namespace

double Settings::watchPosition(const QString &path) const
{
    return value(watchKey(path), 0.0).toDouble();
}

void Settings::setWatchPosition(const QString &path, double seconds)
{
    setValue(watchKey(path), seconds);
}
