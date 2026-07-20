#include "Settings/Settings.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

class TestSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void defaultsMatchTheSpec();
    void valuesRoundTrip();
    void recentFilesAreDeduplicatedAndCapped();
    void changedSignalCarriesTheKey();
};

void TestSettings::initTestCase()
{
    // Keep the test suite out of the developer's real config directory.
    QStandardPaths::setTestModeEnabled(true);
    Settings settings;
    settings.clearRecentFiles();
}

void TestSettings::defaultsMatchTheSpec()
{
    Settings settings;
    QCOMPARE(settings.accentColor(), QStringLiteral("#00FF66"));
    QCOMPARE(settings.hardwareDecoding(), QStringLiteral("auto-safe"));
    QCOMPARE(settings.toneMapping(), QStringLiteral("auto"));
    QCOMPARE(settings.screenshotFormat(), QStringLiteral("png"));
}

void TestSettings::valuesRoundTrip()
{
    Settings settings;
    settings.setAccentColor(QStringLiteral("#3B82F6"));
    settings.setHardwareDecoding(QStringLiteral("videotoolbox"));
    settings.setScreenshotFormat(QStringLiteral("jpg"));

    // A second instance reads the same backing store, which is what makes a
    // preference survive a restart.
    Settings reopened;
    QCOMPARE(reopened.accentColor(), QStringLiteral("#3B82F6"));
    QCOMPARE(reopened.hardwareDecoding(), QStringLiteral("videotoolbox"));
    QCOMPARE(reopened.screenshotFormat(), QStringLiteral("jpg"));

    settings.setAccentColor(QStringLiteral("#00FF66"));
    settings.setHardwareDecoding(QStringLiteral("auto-safe"));
    settings.setScreenshotFormat(QStringLiteral("png"));
}

void TestSettings::recentFilesAreDeduplicatedAndCapped()
{
    Settings settings;
    settings.clearRecentFiles();

    for (int i = 0; i < 25; ++i)
        settings.addRecentFile(QStringLiteral("/media/file%1.mkv").arg(i));

    QCOMPARE(settings.recentFiles().size(), 20);
    QCOMPARE(settings.recentFiles().first(),
             QStringLiteral("/media/file24.mkv"));

    // Re-adding an existing entry moves it to the front instead of duplicating.
    settings.addRecentFile(QStringLiteral("/media/file20.mkv"));
    const QStringList recent = settings.recentFiles();
    QCOMPARE(recent.size(), 20);
    QCOMPARE(recent.first(), QStringLiteral("/media/file20.mkv"));
    QCOMPARE(recent.count(QStringLiteral("/media/file20.mkv")), 1);

    settings.clearRecentFiles();
}

void TestSettings::changedSignalCarriesTheKey()
{
    Settings settings;
    QSignalSpy spy(&settings, &Settings::changed);
    settings.setValue(QStringLiteral("audio/volume"), 80);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().toString(), QStringLiteral("audio/volume"));
}

QTEST_MAIN(TestSettings)
#include "tst_settings.moc"
