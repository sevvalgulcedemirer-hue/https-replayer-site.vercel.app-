#include "PlaylistManager.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>

#include <algorithm>

PlaylistManager::PlaylistManager(QObject *parent)
    : QAbstractListModel(parent)
{
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged,
            this, &PlaylistManager::onDirectoryChanged);
}

const QStringList &PlaylistManager::supportedExtensions()
{
    static const QStringList extensions = {
        // Video
        QStringLiteral("mkv"), QStringLiteral("mp4"), QStringLiteral("avi"),
        QStringLiteral("mov"), QStringLiteral("webm"), QStringLiteral("flv"),
        QStringLiteral("ts"), QStringLiteral("m2ts"), QStringLiteral("wmv"),
        QStringLiteral("mpg"), QStringLiteral("mpeg"), QStringLiteral("ogv"),
        QStringLiteral("asf"), QStringLiteral("m4v"), QStringLiteral("vob"),
        QStringLiteral("3gp"),
        // Audio
        QStringLiteral("mp3"), QStringLiteral("aac"), QStringLiteral("flac"),
        QStringLiteral("wav"), QStringLiteral("ogg"), QStringLiteral("opus"),
        QStringLiteral("dts"), QStringLiteral("ac3"), QStringLiteral("m4a"),
        QStringLiteral("wma"),
    };
    return extensions;
}

bool PlaylistManager::isSupportedFile(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    return supportedExtensions().contains(suffix);
}

void PlaylistManager::naturalSort(QStringList &paths)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(paths.begin(), paths.end(),
              [&collator](const QString &a, const QString &b) {
                  return collator.compare(QFileInfo(a).fileName(),
                                          QFileInfo(b).fileName()) < 0;
              });
}

// ---------------------------------------------------------------------------
// Model
// ---------------------------------------------------------------------------
int PlaylistManager::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_files.size());
}

QVariant PlaylistManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_files.size())
        return {};

    const QString &path = m_files.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
    case FileNameRole:
        return QFileInfo(path).fileName();
    case FilePathRole:
        return path;
    case IsCurrentRole:
        return index.row() == m_currentIndex;
    case Qt::ToolTipRole:
        return path;
    default:
        return {};
    }
}

QHash<int, QByteArray> PlaylistManager::roleNames() const
{
    return {
        {FilePathRole, "filePath"},
        {FileNameRole, "fileName"},
        {IsCurrentRole, "isCurrent"},
    };
}

// ---------------------------------------------------------------------------
// Playlist behaviour
// ---------------------------------------------------------------------------
void PlaylistManager::buildFromFile(const QString &mediaFile)
{
    const QFileInfo info(mediaFile);
    if (!info.exists())
        return;

    const QString folder = info.absolutePath();
    if (folder != m_folder) {
        if (!m_folder.isEmpty())
            m_watcher.removePath(m_folder);
        m_folder = folder;
        m_watcher.addPath(m_folder);
        scanFolder(m_folder);
    }

    const int index = int(m_files.indexOf(info.absoluteFilePath()));
    setCurrentIndex(index >= 0 ? index : 0);
}

void PlaylistManager::scanFolder(const QString &folder)
{
    beginResetModel();
    m_files.clear();

    QDir dir(folder);
    QStringList filters;
    for (const QString &ext : supportedExtensions())
        filters << QStringLiteral("*.") + ext;

    const QFileInfoList entries =
        dir.entryInfoList(filters, QDir::Files | QDir::Readable, QDir::Name);

    m_files.reserve(entries.size());
    for (const QFileInfo &entry : entries)
        m_files << entry.absoluteFilePath();

    naturalSort(m_files);

    endResetModel();
    emit playlistChanged();
}

void PlaylistManager::onDirectoryChanged(const QString &path)
{
    if (path != m_folder)
        return;

    const QString current = currentFile();
    scanFolder(m_folder);

    // Some editors/downloaders replace a directory rather than mutating it,
    // which silently drops the watch. Re-arm it.
    if (!m_watcher.directories().contains(m_folder) && QDir(m_folder).exists())
        m_watcher.addPath(m_folder);

    // Keep the currently playing file selected after a refresh.
    m_currentIndex = int(m_files.indexOf(current));
    emit currentIndexChanged(m_currentIndex);
}

QString PlaylistManager::currentFile() const
{
    return fileAt(m_currentIndex);
}

QString PlaylistManager::fileAt(int index) const
{
    if (index < 0 || index >= m_files.size())
        return {};
    return m_files.at(index);
}

bool PlaylistManager::hasNext() const
{
    return m_currentIndex >= 0 && m_currentIndex + 1 < m_files.size();
}

bool PlaylistManager::hasPrevious() const
{
    return m_currentIndex > 0;
}

void PlaylistManager::setCurrentIndex(int index)
{
    if (index == m_currentIndex || index < -1 || index >= m_files.size())
        return;

    const int old = m_currentIndex;
    m_currentIndex = index;

    if (old >= 0 && old < m_files.size())
        emit dataChanged(this->index(old), this->index(old), {IsCurrentRole});
    if (m_currentIndex >= 0)
        emit dataChanged(this->index(m_currentIndex), this->index(m_currentIndex),
                         {IsCurrentRole});

    emit currentIndexChanged(m_currentIndex);
}

void PlaylistManager::playIndex(int index)
{
    const QString path = fileAt(index);
    if (path.isEmpty())
        return;
    setCurrentIndex(index);
    emit playRequested(path);
}

QString PlaylistManager::next()
{
    if (!hasNext())
        return {};
    setCurrentIndex(m_currentIndex + 1);
    const QString path = currentFile();
    emit playRequested(path);
    return path;
}

QString PlaylistManager::previous()
{
    if (!hasPrevious())
        return {};
    setCurrentIndex(m_currentIndex - 1);
    const QString path = currentFile();
    emit playRequested(path);
    return path;
}

void PlaylistManager::clear()
{
    beginResetModel();
    m_files.clear();
    m_currentIndex = -1;
    if (!m_folder.isEmpty()) {
        m_watcher.removePath(m_folder);
        m_folder.clear();
    }
    endResetModel();
    emit playlistChanged();
}
