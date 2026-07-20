#include "ControlBar.h"

#include "SeekBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QSlider>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>

namespace {
constexpr int kSeekResolution = 100000;
constexpr int kSkipSeconds = 10;
}

ControlBar::ControlBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("controlBar"));
    setFixedHeight(104);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 6, 20, 10);
    root->setSpacing(10);

    // --- Seek row: elapsed | slider | total -------------------------------
    auto *seekRow = new QHBoxLayout;
    seekRow->setSpacing(14);

    m_elapsedLabel = new QLabel(QStringLiteral("00:00"), this);
    m_elapsedLabel->setObjectName(QStringLiteral("timeLabel"));
    seekRow->addWidget(m_elapsedLabel);

    m_seekBar = new SeekBar(this);
    m_seekBar->setRange(0, kSeekResolution);
    connect(m_seekBar, &SeekBar::seekRequested, this, [this](int value) {
        if (m_duration > 0.0)
            emit seekRequested(m_duration * value / kSeekResolution);
    });
    seekRow->addWidget(m_seekBar, 1);

    m_totalLabel = new QLabel(QStringLiteral("00:00"), this);
    m_totalLabel->setObjectName(QStringLiteral("timeLabel"));
    seekRow->addWidget(m_totalLabel);

    root->addLayout(seekRow);

    // --- Button row: [menu shot] ... [transport] ... [subs vol full] ------
    auto *row = new QHBoxLayout;
    row->setSpacing(8);

    auto *menu = makeButton(QStringLiteral("menu"), tr("Menu"));
    connect(menu, &QToolButton::clicked, this, [this, menu] {
        emit menuRequested(menu->mapToGlobal(menu->rect().bottomLeft()));
    });
    row->addWidget(menu);

    auto *shot = makeButton(QStringLiteral("screenshot"), tr("Screenshot (S)"));
    connect(shot, &QToolButton::clicked, this, &ControlBar::screenshotClicked);
    row->addWidget(shot);

    row->addStretch(1);

    auto *prev = makeButton(QStringLiteral("skip-prev"), tr("Previous file (P)"));
    connect(prev, &QToolButton::clicked, this, &ControlBar::previousClicked);
    row->addWidget(prev);

    auto *back10 = makeButton(QStringLiteral("replay-10"),
                              tr("Back %1 seconds").arg(kSkipSeconds));
    connect(back10, &QToolButton::clicked, this, &ControlBar::seekBackClicked);
    row->addWidget(back10);

    // The play button is the visual anchor of the bar, so it is larger and
    // carries its own outlined circle.
    m_playButton = makeButton(QStringLiteral("play-circle"),
                              tr("Play / Pause (Space)"), 44);
    connect(m_playButton, &QToolButton::clicked, this, &ControlBar::playPauseClicked);
    row->addSpacing(6);
    row->addWidget(m_playButton);
    row->addSpacing(6);

    auto *fwd10 = makeButton(QStringLiteral("forward-10"),
                             tr("Forward %1 seconds").arg(kSkipSeconds));
    connect(fwd10, &QToolButton::clicked, this, &ControlBar::seekForwardClicked);
    row->addWidget(fwd10);

    auto *next = makeButton(QStringLiteral("skip-next"), tr("Next file (N)"));
    connect(next, &QToolButton::clicked, this, &ControlBar::nextClicked);
    row->addWidget(next);

    row->addStretch(1);

    auto *subtitle = makeButton(QStringLiteral("subtitle"), tr("Subtitles"));
    connect(subtitle, &QToolButton::clicked, this, &ControlBar::subtitleClicked);
    row->addWidget(subtitle);

    // Volume: the bar only shows an icon; the slider lives in a popup so the
    // layout stays as sparse as the reference design.
    m_volumeButton = makeButton(QStringLiteral("volume"), tr("Volume"));
    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_volumeSlider->setRange(0, 125);
    m_volumeSlider->setValue(100);
    m_volumeSlider->setFixedWidth(150);
    connect(m_volumeSlider, &QSlider::valueChanged,
            this, &ControlBar::volumeRequested);

    auto *volumeMenu = new QMenu(this);
    auto *sliderHost = new QWidget(volumeMenu);
    auto *sliderLayout = new QHBoxLayout(sliderHost);
    sliderLayout->setContentsMargins(12, 8, 12, 8);
    sliderLayout->addWidget(m_volumeSlider);
    auto *sliderAction = new QWidgetAction(volumeMenu);
    sliderAction->setDefaultWidget(sliderHost);
    volumeMenu->addAction(sliderAction);
    volumeMenu->addSeparator();
    QAction *muteAction = volumeMenu->addAction(tr("Mute"));
    connect(muteAction, &QAction::triggered, this, &ControlBar::muteToggled);

    connect(m_volumeButton, &QToolButton::clicked, this, [this, volumeMenu, muteAction] {
        muteAction->setText(m_muted ? tr("Unmute") : tr("Mute"));
        volumeMenu->exec(m_volumeButton->mapToGlobal(
            QPoint(0, -volumeMenu->sizeHint().height())));
    });
    row->addWidget(m_volumeButton);

    m_fullscreenButton = makeButton(QStringLiteral("fullscreen"), tr("Fullscreen (F)"));
    connect(m_fullscreenButton, &QToolButton::clicked,
            this, &ControlBar::fullscreenToggled);
    row->addWidget(m_fullscreenButton);

    root->addLayout(row);
}

QToolButton *ControlBar::makeButton(const QString &iconName,
                                    const QString &tooltip, int size)
{
    auto *button = new QToolButton(this);
    button->setIcon(QIcon(QStringLiteral(":/icons/%1.svg").arg(iconName)));
    button->setIconSize(QSize(size, size));
    button->setToolTip(tooltip);
    button->setCursor(Qt::PointingHandCursor);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    return button;
}

QString ControlBar::formatTime(double seconds)
{
    if (seconds < 0)
        seconds = 0;
    const int total = int(seconds);
    const int h = total / 3600;
    const int m = (total % 3600) / 60;
    const int s = total % 60;
    if (h > 0)
        return QStringLiteral("%1:%2:%3")
            .arg(h)
            .arg(m, 2, 10, QLatin1Char('0'))
            .arg(s, 2, 10, QLatin1Char('0'));
    return QStringLiteral("%1:%2")
        .arg(m, 2, 10, QLatin1Char('0'))
        .arg(s, 2, 10, QLatin1Char('0'));
}

void ControlBar::setPaused(bool paused)
{
    m_playButton->setIcon(QIcon(paused ? QStringLiteral(":/icons/play-circle.svg")
                                       : QStringLiteral(":/icons/pause-circle.svg")));
}

void ControlBar::setPosition(double seconds)
{
    m_position = seconds;
    // Never move the handle out from under a scrubbing user.
    if (m_duration > 0.0 && !m_seekBar->isDragging()) {
        const int value = int(seconds / m_duration * kSeekResolution);
        QSignalBlocker blocker(m_seekBar);
        m_seekBar->setValue(value);
    }
    m_elapsedLabel->setText(formatTime(m_position));
}

void ControlBar::setDuration(double seconds)
{
    m_duration = seconds;
    m_totalLabel->setText(formatTime(seconds));
    setPosition(m_position);
}

void ControlBar::setVolume(int volume)
{
    QSignalBlocker blocker(m_volumeSlider);
    m_volumeSlider->setValue(volume);
}

void ControlBar::setMuted(bool muted)
{
    m_muted = muted;
    m_volumeButton->setIcon(QIcon(muted ? QStringLiteral(":/icons/volume-mute.svg")
                                        : QStringLiteral(":/icons/volume.svg")));
}

void ControlBar::setSpeed(double speed)
{
    // Speed lives in the menu now; the bar only reflects it in the tooltip.
    m_playButton->setToolTip(qFuzzyCompare(speed, 1.0)
        ? tr("Play / Pause (Space)")
        : tr("Play / Pause (Space) - %1x").arg(speed));
}

void ControlBar::setMovieAudioActive(bool active)
{
    m_volumeButton->setProperty("movieAudio", active);
    // A dynamic property only takes effect once the style is re-polished.
    m_volumeButton->style()->unpolish(m_volumeButton);
    m_volumeButton->style()->polish(m_volumeButton);
}

void ControlBar::setFullscreenActive(bool active)
{
    m_fullscreenButton->setIcon(
        QIcon(active ? QStringLiteral(":/icons/fullscreen-exit.svg")
                     : QStringLiteral(":/icons/fullscreen.svg")));
}
