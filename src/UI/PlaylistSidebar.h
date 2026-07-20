#pragma once

#include <QWidget>

class QListView;
class QLabel;
class PlaylistManager;

/**
 * Collapsible sidebar hosting the auto-built folder playlist.
 * Opens/closes instantly with a subtle width animation.
 */
class PlaylistSidebar : public QWidget
{
    Q_OBJECT

public:
    explicit PlaylistSidebar(PlaylistManager *playlist,
                             QWidget *parent = nullptr);

    bool isOpen() const { return m_open; }

public slots:
    void toggle();
    void setSidebarVisible(bool visible);

private slots:
    void updateHeader();

private:
    PlaylistManager *m_playlist = nullptr;
    QListView *m_view = nullptr;
    QLabel *m_header = nullptr;
    bool m_open = false;
};
