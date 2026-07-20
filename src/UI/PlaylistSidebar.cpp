#include "PlaylistSidebar.h"

#include "Playlist/PlaylistManager.h"

#include <QLabel>
#include <QListView>
#include <QPropertyAnimation>
#include <QVBoxLayout>

namespace {
constexpr int kSidebarWidth = 280;
}

PlaylistSidebar::PlaylistSidebar(PlaylistManager *playlist, QWidget *parent)
    : QWidget(parent)
    , m_playlist(playlist)
{
    setObjectName(QStringLiteral("sidebar"));
    setFixedWidth(0);
    setVisible(false);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_header = new QLabel(tr("Playlist"), this);
    m_header->setObjectName(QStringLiteral("titleLabel"));
    m_header->setContentsMargins(14, 12, 14, 12);
    layout->addWidget(m_header);

    m_view = new QListView(this);
    m_view->setModel(m_playlist);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setUniformItemSizes(true);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setTextElideMode(Qt::ElideMiddle);
    layout->addWidget(m_view, 1);

    // Double-click plays the entry (PRD requirement).
    connect(m_view, &QListView::doubleClicked, this,
            [this](const QModelIndex &index) {
                m_playlist->playIndex(index.row());
            });

    // Keep the selection in sync with the currently playing file.
    connect(m_playlist, &PlaylistManager::currentIndexChanged, this,
            [this](int row) {
                if (row >= 0) {
                    const QModelIndex index = m_playlist->index(row);
                    m_view->setCurrentIndex(index);
                    m_view->scrollTo(index);
                }
                updateHeader();
            });
    connect(m_playlist, &PlaylistManager::playlistChanged,
            this, &PlaylistSidebar::updateHeader);

    updateHeader();
}

void PlaylistSidebar::updateHeader()
{
    const int count = m_playlist->count();
    m_header->setText(count > 0 ? tr("Playlist  -  %1 of %2")
                                      .arg(m_playlist->currentIndex() + 1)
                                      .arg(count)
                                : tr("Playlist"));
}

void PlaylistSidebar::toggle()
{
    setSidebarVisible(!m_open);
}

void PlaylistSidebar::setSidebarVisible(bool visible)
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
