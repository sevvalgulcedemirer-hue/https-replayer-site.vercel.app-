#pragma once

#include <QString>
#include <QStringList>

/**
 * Runtime helpers for Windows shell integration. The installer performs the
 * system-wide registration (see installer/RePlayer.iss); these functions
 * cover per-user "make RePlayer my default player" from inside the app.
 *
 * On macOS the equivalent is declared in the bundle's Info.plist and on Linux
 * in the .desktop file, so both are no-ops here.
 */
namespace FileAssociations
{
    /** Extensions RePlayer registers itself for. */
    QStringList associatedExtensions();

    /** True when this platform supports in-app association registration. */
    bool isSupported();

    /**
     * Registers per-user ProgIDs + "Open with" entries for the given
     * extensions (HKCU, no admin rights required) and notifies the shell.
     * Returns false on platforms where this does not apply.
     */
    bool registerForCurrentUser(const QString &executablePath);
}
