#pragma once

#include <QWidget>

class QListView;
class QListWidget;
class QTabWidget;
class PlaylistManager;
class PlaybackEngine;
class Settings;

/**
 * Collapsible right-hand sidebar. Opens and closes with a width animation.
 *
 * Tabs, per the PRD:
 *   Playlist  - the auto-built folder playlist
 *   Audio     - audio tracks of the current file, click to switch language
 *   Subtitles - subtitle tracks, plus an explicit "Off" entry
 *   Library   - recently opened files and pinned favorites
 */
class Sidebar : public QWidget
{
    Q_OBJECT

public:
    Sidebar(PlaylistManager *playlist,
            PlaybackEngine *engine,
            Settings *settings,
            QWidget *parent = nullptr);

    bool isOpen() const { return m_open; }

public slots:
    void toggle();
    void setSidebarVisible(bool visible);
    /** Rebuilds the Library tab from Settings (recent files + favorites). */
    void refreshLibrary();
    /** Opens the sidebar on the Library tab (title bar back chevron). */
    void showLibrary();

signals:
    /** A Library entry was activated and should be opened. */
    void openFileRequested(const QString &path);

private slots:
    void updatePlaylistHeader();
    void refreshTracks();

private:
    QWidget *buildPlaylistTab();
    QWidget *buildAudioTab();
    QWidget *buildSubtitleTab();
    QWidget *buildLibraryTab();

    PlaylistManager *m_playlist = nullptr;
    PlaybackEngine *m_engine = nullptr;
    Settings *m_settings = nullptr;

    QTabWidget *m_tabs = nullptr;
    QListView *m_playlistView = nullptr;
    QListWidget *m_audioList = nullptr;
    QListWidget *m_subtitleList = nullptr;
    QListWidget *m_libraryList = nullptr;

    bool m_open = false;
};
