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
    void addFilesAppendsAndSkipsDuplicates();
    void addFilesRejectsUnsupportedTypes();
    void removeAtKeepsTheSelectionOnItsFile();
    void moveItemReordersAndKeepsSelection();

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

void TestPlaylistManager::addFilesAppendsAndSkipsDuplicates()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QDir dir(tmp.path());
    touch(dir, QStringLiteral("a.mkv"));
    touch(dir, QStringLiteral("b.mkv"));

    PlaylistManager playlist;
    playlist.buildFromFile(dir.filePath(QStringLiteral("a.mkv")));
    QCOMPARE(playlist.count(), 2);
    QVERIFY(!playlist.isUserModified());

    // Adding something already present must not duplicate it.
    playlist.addFiles({dir.filePath(QStringLiteral("a.mkv"))});
    QCOMPARE(playlist.count(), 2);

    QTemporaryDir other;
    QVERIFY(other.isValid());
    const QDir otherDir(other.path());
    touch(otherDir, QStringLiteral("outsider.mp4"));

    playlist.addFiles({otherDir.filePath(QStringLiteral("outsider.mp4"))});
    QCOMPARE(playlist.count(), 3);
    QVERIFY(playlist.isUserModified());
    QCOMPARE(QFileInfo(playlist.fileAt(2)).fileName(),
             QStringLiteral("outsider.mp4"));
}

void TestPlaylistManager::addFilesRejectsUnsupportedTypes()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QDir dir(tmp.path());
    touch(dir, QStringLiteral("a.mkv"));
    touch(dir, QStringLiteral("notes.txt"));

    PlaylistManager playlist;
    playlist.buildFromFile(dir.filePath(QStringLiteral("a.mkv")));
    playlist.addFiles({dir.filePath(QStringLiteral("notes.txt"))});

    QCOMPARE(playlist.count(), 1);
}

void TestPlaylistManager::removeAtKeepsTheSelectionOnItsFile()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QDir dir(tmp.path());
    touch(dir, QStringLiteral("1.mkv"));
    touch(dir, QStringLiteral("2.mkv"));
    touch(dir, QStringLiteral("3.mkv"));

    PlaylistManager playlist;
    playlist.buildFromFile(dir.filePath(QStringLiteral("3.mkv")));
    QCOMPARE(playlist.currentIndex(), 2);

    // Dropping an earlier entry shifts the playing file up a row.
    playlist.removeAt(0);
    QCOMPARE(playlist.count(), 2);
    QCOMPARE(playlist.currentIndex(), 1);
    QCOMPARE(QFileInfo(playlist.currentFile()).fileName(),
             QStringLiteral("3.mkv"));

    // Dropping the playing entry leaves nothing selected.
    playlist.removeAt(1);
    QCOMPARE(playlist.currentIndex(), -1);
}

void TestPlaylistManager::moveItemReordersAndKeepsSelection()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    const QDir dir(tmp.path());
    touch(dir, QStringLiteral("1.mkv"));
    touch(dir, QStringLiteral("2.mkv"));
    touch(dir, QStringLiteral("3.mkv"));

    PlaylistManager playlist;
    playlist.buildFromFile(dir.filePath(QStringLiteral("1.mkv")));
    QCOMPARE(playlist.currentIndex(), 0);

    // Move the playing file to the end: the selection follows it.
    playlist.moveItem(0, 2);
    QCOMPARE(QFileInfo(playlist.fileAt(2)).fileName(), QStringLiteral("1.mkv"));
    QCOMPARE(playlist.currentIndex(), 2);

    // And back upwards.
    playlist.moveItem(2, 0);
    QCOMPARE(QFileInfo(playlist.fileAt(0)).fileName(), QStringLiteral("1.mkv"));
    QCOMPARE(playlist.currentIndex(), 0);

    // Out-of-range moves are no-ops rather than crashes.
    playlist.moveItem(0, 99);
    playlist.moveItem(-1, 0);
    QCOMPARE(playlist.count(), 3);
    QCOMPARE(QFileInfo(playlist.fileAt(0)).fileName(), QStringLiteral("1.mkv"));
}

QTEST_MAIN(TestPlaylistManager)
#include "tst_playlistmanager.moc"
