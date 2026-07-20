#include "FileAssociations.h"

// QtGlobal must be in scope before Q_OS_WIN can be tested.
#include <QtGlobal>

#ifdef Q_OS_WIN
#include <QSettings>

#include <windows.h>
#include <shlobj.h>
#endif

namespace FileAssociations {

QStringList associatedExtensions()
{
    return {
        QStringLiteral("mkv"), QStringLiteral("mp4"), QStringLiteral("avi"),
        QStringLiteral("mov"), QStringLiteral("webm"), QStringLiteral("flv"),
        QStringLiteral("ts"), QStringLiteral("m2ts"), QStringLiteral("wmv"),
        QStringLiteral("mpg"), QStringLiteral("mpeg"),
    };
}

bool isSupported()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

#ifdef Q_OS_WIN
bool registerForCurrentUser(const QString &executablePath)
{
    const QString exe =
        QStringLiteral("\"%1\"").arg(QString(executablePath).replace(
            QLatin1Char('/'), QLatin1Char('\\')));

    QSettings classes(QStringLiteral("HKEY_CURRENT_USER\\Software\\Classes"),
                      QSettings::NativeFormat);

    for (const QString &ext : associatedExtensions()) {
        const QString progId = QStringLiteral("RePlayer.%1").arg(ext);

        classes.setValue(progId + QStringLiteral("/."),
                         QStringLiteral("RePlayer Media File"));
        classes.setValue(progId + QStringLiteral("/DefaultIcon/."),
                         exe + QStringLiteral(",0"));
        classes.setValue(progId + QStringLiteral("/shell/open/command/."),
                         exe + QStringLiteral(" \"%1\""));

        classes.setValue(QStringLiteral(".%1/OpenWithProgids/%2")
                             .arg(ext, progId),
                         QString());
    }
    classes.sync();

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}
#else
bool registerForCurrentUser(const QString &)
{
    return false;
}
#endif

} // namespace FileAssociations
