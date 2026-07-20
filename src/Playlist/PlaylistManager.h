#pragma once

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QSet>
#include <QStringList>

/**
 * PlaylistManager implements the PotPlayer-style behaviour required by the
 * PRD: when a media file is opened, the parent folder is scanned, every
 * supported media file becomes a playlist entry, and the folder is watched
 * for changes so the playlist auto-refreshes.
 */
class PlaylistManager : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        FilePathRole = Qt::UserRole + 1,
        FileNameRole,
        IsCurrentRole,
    };

    explicit PlaylistManager(QObject *parent = nullptr);

    /** Every media extension RePlayer will pick up while scanning. */
    static const QStringList &supportedExtensions();
    static bool isSupportedFile(const QString &path);

    /** Natural ordering used by the playlist ("Episode 2" < "Episode 10"). */
    static void naturalSort(QStringList &paths);

    // Model API ------------------------------------------------------------
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Playlist API ---------------------------------------------------------
    /** Scans the parent folder of @p mediaFile and selects it. */
    void buildFromFile(const QString &mediaFile);

    QString currentFile() const;
    int currentIndex() const { return m_currentIndex; }
    int count() const { return int(m_files.size()); }

    QString fileAt(int index) const;
    bool hasNext() const;
    bool hasPrevious() const;

    /**
     * True once the user has added, removed or reordered entries by hand.
     * From that point the folder watcher only appends newly appeared files
     * instead of rebuilding and re-sorting the list, so manual edits survive.
     */
    bool isUserModified() const { return m_userModified; }

public slots:
    void setCurrentIndex(int index);
    /** Selects @p index and asks for it to be played (double-click, etc.). */
    void playIndex(int index);

    // Manual playlist editing ----------------------------------------------
    /** Appends media files, skipping duplicates and unsupported types. */
    void addFiles(const QStringList &paths);
    /** Appends every supported media file found directly in @p folder. */
    void addFolder(const QString &folder);
    /** Drops the entry at @p index; it will not come back on a rescan. */
    void removeAt(int index);
    /** Moves the entry at @p from to @p to, keeping the current file selected. */
    void moveItem(int from, int to);
    QString next();      // returns file path or empty
    QString previous();  // returns file path or empty
    void clear();

signals:
    void currentIndexChanged(int index);
    void playlistChanged();
    /** Emitted when the user (or auto-advance) selects a file to play. */
    void playRequested(const QString &path);

private slots:
    void onDirectoryChanged(const QString &path);

private:
    void scanFolder(const QString &folder);
    /** Supported media files directly inside @p folder, naturally sorted. */
    static QStringList scanFolderFiles(const QString &folder);

    /** Re-selects @p path after the list was rebuilt, without replaying it. */
    void reselect(const QString &path);

    QStringList m_files;
    QString m_folder;
    int m_currentIndex = -1;
    QFileSystemWatcher m_watcher;

    /** Entries the user deleted; a folder rescan must not resurrect them. */
    QSet<QString> m_removed;
    bool m_userModified = false;
};
