#include "Sidebar.h"

#include "Playback/PlaybackEngine.h"
#include "Playlist/PlaylistManager.h"
#include "Settings/Settings.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QListView>
#include <QListWidget>
#include <QMenu>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QShortcut>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {
constexpr int kSidebarWidth = 300;

/** Role holding the absolute file path on Library items. */
constexpr int kPathRole = Qt::UserRole + 1;
/** Role holding the mpv track id on Audio/Subtitle items. */
constexpr int kTrackIdRole = Qt::UserRole + 2;

QListWidget *makeList(QWidget *parent)
{
    auto *list = new QListWidget(parent);
    list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setTextElideMode(Qt::ElideMiddle);
    return list;
}
} // namespace

Sidebar::Sidebar(PlaylistManager *playlist,
                 PlaybackEngine *engine,
                 Settings *settings,
                 QWidget *parent)
    : QWidget(parent)
    , m_playlist(playlist)
    , m_engine(engine)
    , m_settings(settings)
{
    setObjectName(QStringLiteral("sidebar"));
    setFixedWidth(0);
    setVisible(false);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(buildPlaylistTab(), tr("Playlist"));
    m_tabs->addTab(buildAudioTab(), tr("Audio"));
    m_tabs->addTab(buildSubtitleTab(), tr("Subtitles"));
    m_tabs->addTab(buildLibraryTab(), tr("Library"));
    layout->addWidget(m_tabs);

    // Track lists follow whatever mpv reports for the current file.
    connect(m_engine, &PlaybackEngine::tracksChanged,
            this, &Sidebar::refreshTracks);
    connect(m_engine, &PlaybackEngine::fileLoaded,
            this, &Sidebar::refreshLibrary);

    refreshTracks();
    refreshLibrary();
}

// ---------------------------------------------------------------------------
// Playlist
// ---------------------------------------------------------------------------
QWidget *Sidebar::buildPlaylistTab()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(6);

    auto *addFiles = new QPushButton(tr("Add files"), page);
    addFiles->setCursor(Qt::PointingHandCursor);
    connect(addFiles, &QPushButton::clicked, this, [this] {
        QStringList filters;
        for (const QString &ext : PlaylistManager::supportedExtensions())
            filters << QStringLiteral("*.") + ext;
        const QStringList files = QFileDialog::getOpenFileNames(
            this, tr("Add to playlist"), QString(),
            tr("Media files (%1);;All files (*)")
                .arg(filters.join(QLatin1Char(' '))));
        if (!files.isEmpty())
            m_playlist->addFiles(files);
    });
    buttons->addWidget(addFiles);

    auto *addFolder = new QPushButton(tr("Add folder"), page);
    addFolder->setCursor(Qt::PointingHandCursor);
    connect(addFolder, &QPushButton::clicked, this, [this] {
        const QString folder = QFileDialog::getExistingDirectory(
            this, tr("Add folder to playlist"));
        if (!folder.isEmpty())
            m_playlist->addFolder(folder);
    });
    buttons->addWidget(addFolder);
    buttons->addStretch();

    layout->addLayout(buttons);

    m_playlistView = new QListView(page);
    m_playlistView->setModel(m_playlist);
    m_playlistView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_playlistView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_playlistView->setUniformItemSizes(true);
    m_playlistView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_playlistView->setTextElideMode(Qt::ElideMiddle);

    // Double-click plays the entry (PRD requirement).
    connect(m_playlistView, &QListView::doubleClicked, this,
            [this](const QModelIndex &index) {
                m_playlist->playIndex(index.row());
            });

    // Keep the selection in sync with the currently playing file.
    connect(m_playlist, &PlaylistManager::currentIndexChanged, this,
            [this](int row) {
                if (row >= 0) {
                    const QModelIndex index = m_playlist->index(row);
                    m_playlistView->setCurrentIndex(index);
                    m_playlistView->scrollTo(index);
                }
                updatePlaylistHeader();
            });
    connect(m_playlist, &PlaylistManager::playlistChanged,
            this, &Sidebar::updatePlaylistHeader);

    // Reordering and removal live in a context menu; the same actions are on
    // the keyboard so a long list can be tidied without the mouse.
    m_playlistView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_playlistView, &QListView::customContextMenuRequested, this,
            [this](const QPoint &pos) {
                const QModelIndex index = m_playlistView->indexAt(pos);
                if (!index.isValid())
                    return;
                const int row = index.row();

                QMenu menu(this);
                QAction *play = menu.addAction(tr("Play"));
                menu.addSeparator();
                QAction *up = menu.addAction(tr("Move up"));
                QAction *down = menu.addAction(tr("Move down"));
                up->setEnabled(row > 0);
                down->setEnabled(row < m_playlist->count() - 1);
                menu.addSeparator();
                QAction *remove = menu.addAction(tr("Remove from playlist"));

                QAction *chosen = menu.exec(
                    m_playlistView->viewport()->mapToGlobal(pos));
                if (chosen == play)
                    m_playlist->playIndex(row);
                else if (chosen == up)
                    m_playlist->moveItem(row, row - 1);
                else if (chosen == down)
                    m_playlist->moveItem(row, row + 1);
                else if (chosen == remove)
                    m_playlist->removeAt(row);
            });

    auto *removeShortcut = new QShortcut(QKeySequence::Delete, m_playlistView);
    removeShortcut->setContext(Qt::WidgetShortcut);
    connect(removeShortcut, &QShortcut::activated, this, [this] {
        const QModelIndex index = m_playlistView->currentIndex();
        if (index.isValid())
            m_playlist->removeAt(index.row());
    });

    layout->addWidget(m_playlistView, 1);
    return page;
}

void Sidebar::updatePlaylistHeader()
{
    const int count = m_playlist->count();
    m_tabs->setTabText(0, count > 0
        ? tr("Playlist (%1)").arg(count)
        : tr("Playlist"));
}

// ---------------------------------------------------------------------------
// Audio / subtitle tracks
// ---------------------------------------------------------------------------
QWidget *Sidebar::buildAudioTab()
{
    m_audioList = makeList(this);
    connect(m_audioList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) {
                m_engine->setAudioTrack(item->data(kTrackIdRole).toLongLong());
            });
    return m_audioList;
}

QWidget *Sidebar::buildSubtitleTab()
{
    m_subtitleList = makeList(this);
    connect(m_subtitleList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) {
                m_engine->setSubtitleTrack(item->data(kTrackIdRole).toLongLong());
            });
    return m_subtitleList;
}

void Sidebar::refreshTracks()
{
    const auto fill = [](QListWidget *list, const QVector<TrackInfo> &tracks,
                         const QString &emptyText) {
        list->clear();
        for (const TrackInfo &track : tracks) {
            auto *item = new QListWidgetItem(track.displayName(), list);
            item->setData(kTrackIdRole, track.id);
            if (track.selected)
                list->setCurrentItem(item);
        }
        if (tracks.isEmpty()) {
            auto *item = new QListWidgetItem(emptyText, list);
            item->setFlags(Qt::NoItemFlags);   // placeholder, not selectable
        }
    };

    const QVector<TrackInfo> audio = m_engine->audioTracks();
    fill(m_audioList, audio, tr("No audio tracks"));
    m_tabs->setTabText(1, audio.isEmpty() ? tr("Audio")
                                          : tr("Audio (%1)").arg(audio.size()));

    const QVector<TrackInfo> subs = m_engine->subtitleTracks();
    fill(m_subtitleList, subs, tr("No subtitle tracks"));
    // "Off" always makes sense, even with no embedded tracks.
    auto *off = new QListWidgetItem(tr("Off"));
    off->setData(kTrackIdRole, qint64(-1));
    m_subtitleList->insertItem(0, off);
    m_tabs->setTabText(2, subs.isEmpty() ? tr("Subtitles")
                                         : tr("Subtitles (%1)").arg(subs.size()));
}

// ---------------------------------------------------------------------------
// Library
// ---------------------------------------------------------------------------
QWidget *Sidebar::buildLibraryTab()
{
    m_libraryList = makeList(this);
    m_libraryList->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(m_libraryList, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
                const QString path = item->data(kPathRole).toString();
                if (!path.isEmpty())
                    emit openFileRequested(path);
            });

    connect(m_libraryList, &QListWidget::customContextMenuRequested, this,
            [this](const QPoint &pos) {
                QListWidgetItem *item = m_libraryList->itemAt(pos);
                if (!item)
                    return;
                const QString path = item->data(kPathRole).toString();
                if (path.isEmpty())
                    return;

                const bool pinned = m_settings->isFavorite(path);
                QMenu menu(this);
                QAction *open = menu.addAction(tr("Open"));
                QAction *pin = menu.addAction(pinned ? tr("Unpin") : tr("Pin"));
                QAction *chosen =
                    menu.exec(m_libraryList->viewport()->mapToGlobal(pos));

                if (chosen == open) {
                    emit openFileRequested(path);
                } else if (chosen == pin) {
                    m_settings->setFavorite(path, !pinned);
                    refreshLibrary();
                }
            });

    return m_libraryList;
}

void Sidebar::refreshLibrary()
{
    if (!m_libraryList)
        return;

    m_libraryList->clear();

    const QStringList favorites = m_settings->favorites();
    QStringList recent = m_settings->recentFiles();

    // Pinned entries lead and are not repeated further down the list.
    for (const QString &path : favorites)
        recent.removeAll(path);

    const auto addEntry = [this](const QString &path, bool pinned) {
        const QFileInfo info(path);
        auto *item = new QListWidgetItem(
            (pinned ? QStringLiteral("* ") : QString()) + info.fileName(),
            m_libraryList);
        item->setData(kPathRole, path);
        item->setToolTip(path);
        // A file can be deleted or live on an unmounted drive; show it, but
        // make it obvious that opening it will not work.
        if (!info.exists()) {
            item->setForeground(Qt::gray);
            item->setToolTip(tr("%1\n(missing)").arg(path));
        }
    };

    for (const QString &path : favorites)
        addEntry(path, true);
    for (const QString &path : recent)
        addEntry(path, false);

    if (m_libraryList->count() == 0) {
        auto *item = new QListWidgetItem(tr("No recent files yet"), m_libraryList);
        item->setFlags(Qt::NoItemFlags);
    }
}

// ---------------------------------------------------------------------------
// Show / hide
// ---------------------------------------------------------------------------
void Sidebar::showLibrary()
{
    setSidebarVisible(true);
    m_tabs->setCurrentIndex(3);
    refreshLibrary();
}

void Sidebar::toggle()
{
    setSidebarVisible(!m_open);
}

void Sidebar::setSidebarVisible(bool visible)
{
    if (visible == m_open)
        return;

    m_open = visible;

    // maximumWidth is animated rather than fixedWidth so the layout can
    // reflow the video area smoothly alongside it.
    auto *animation = new QPropertyAnimation(this, "maximumWidth", this);
    animation->setDuration(160);
    animation->setEasingCurve(QEasingCurve::OutCubic);

    if (visible) {
        setVisible(true);
        setMinimumWidth(0);
        animation->setStartValue(0);
        animation->setEndValue(kSidebarWidth);
        connect(animation, &QPropertyAnimation::finished, this, [this] {
            setFixedWidth(kSidebarWidth);
        });
    } else {
        animation->setStartValue(width());
        animation->setEndValue(0);
        connect(animation, &QPropertyAnimation::finished, this, [this] {
            setVisible(false);
            setFixedWidth(0);
        });
    }

    animation->start(QAbstractAnimation::DeleteWhenStopped);
}
