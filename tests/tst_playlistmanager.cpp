#include "Playlist/PlaylistManager.h"

#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TestPlaylistManager : public QObject
{
    Q_OBJECT

private slots:
    void naturalSortOrdersEpisodesNumerically();
    void naturalSortIsCaseInsensitive();
    void supportedFileDetection();
    void buildFromFileSelectsTheOpenedFile();
    void nextAndPreviousWalkThePlaylist();

private:
    static void touch(const QDir &dir, const QString &name)
    {
        QFile file(dir.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("x");
    }
};

void TestPlaylistManager::naturalSortOrdersEpisodesNumerically()
{
    // Lexicographic sorting puts "Episode 10" before "Episode 2"; natural
    // sorting is the whole reason this helper exists.
    QStringList files = {
        QStringLiteral("/s/Episode 10.mkv"),
        QStringLiteral("/s/Episode 2.mkv"),
        QStringLiteral("/s/Episode 1.mkv"),
    };
    PlaylistManager::naturalSort(files);

    QCOMPARE(files, QStringList({
        QStringLiteral("/s/Episode 1.mkv"),
        QStringLiteral("/s/Episode 2.mkv"),
        QStringLiteral("/s/Episode 10.mkv"),
    }));
}

void TestPlaylistManager::naturalSortIsCaseInsensitive()
{
    QStringList files = {
        QStringLiteral("/s/beta.mp4"),
        QStringLiteral("/s/Alpha.mp4"),
    };
    PlaylistManager::naturalSort(files);

    QCOMPARE(files.first(), QStringLiteral("/s/Alpha.mp4"));
}

void TestPlaylistManager::supportedFileDetection()
{
    QVERIFY(PlaylistManager::isSupportedFile(QStringLiteral("a.mkv")));
    QVERIFY(PlaylistManager::isSupportedFile(QStringLiteral("a.MP4")));
    QVERIFY(PlaylistManager::isSupportedFile(QStringLiteral("a.flac")));
    QVERIFY(!PlaylistManager::isSupportedFile(QStringLiteral("a.srt")));
    QVERIFY(!PlaylistManager::isSupportedFile(QStringLiteral("a.txt")));
    QVERIFY(!PlaylistManager::isSupportedFile(QStringLiteral("noextension")));
}

void TestPlaylistManager::buildFromFileSelectsTheOpenedFile()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QDir dir(tmp.path());

    touch(dir, QStringLiteral("Show 1.mkv"));
    touch(dir, QStringLiteral("Show 2.mkv"));
    touch(dir, QStringLiteral("Show 10.mkv"));
    touch(dir, QStringLiteral("notes.txt"));   // must be ignored

    PlaylistManager playlist;
    playlist.buildFromFile(dir.filePath(QStringLiteral("Show 2.mkv")));

    QCOMPARE(playlist.count(), 3);
    QCOMPARE(playlist.currentIndex(), 1);
    QCOMPARE(QFileInfo(playlist.currentFile()).fileName(),
             QStringLiteral("Show 2.mkv"));
}

void TestPlaylistManager::nextAndPreviousWalkThePlaylist()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QDir dir(tmp.path());

    touch(dir, QStringLiteral("a.mkv"));
    touch(dir, QStringLiteral("b.mkv"));

    PlaylistManager playlist;
    playlist.buildFromFile(dir.filePath(QStringLiteral("a.mkv")));

    QVERIFY(playlist.hasNext());
    QVERIFY(!playlist.hasPrevious());

    QSignalSpy spy(&playlist, &PlaylistManager::playRequested);
    QCOMPARE(QFileInfo(playlist.next()).fileName(), QStringLiteral("b.mkv"));
    QCOMPARE(spy.count(), 1);

    QVERIFY(!playlist.hasNext());
    QVERIFY(playlist.hasPrevious());
    QCOMPARE(playlist.next(), QString());   // past the end: no move, no signal
    QCOMPARE(spy.count(), 1);

    QCOMPARE(QFileInfo(playlist.previous()).fileName(), QStringLiteral("a.mkv"));
}

QTEST_MAIN(TestPlaylistManager)
#include "tst_playlistmanager.moc"
