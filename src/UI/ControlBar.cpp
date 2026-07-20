#include "ControlBar.h"

#include "SeekBar.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSlider>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
constexpr int kSeekResolution = 100000;
}

ControlBar::ControlBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("controlBar"));
    setFixedHeight(92);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 8, 14, 8);
    root->setSpacing(6);

    // --- Seek bar ---------------------------------------------------------
    m_seekBar = new SeekBar(this);
    m_seekBar->setRange(0, kSeekResolution);
    connect(m_seekBar, &SeekBar::seekRequested, this, [this](int value) {
        if (m_duration > 0.0) {
            const double seconds = m_duration * value / kSeekResolution;
            emit seekRequested(seconds);
        }
    });
    root->addWidget(m_seekBar);

    // --- Buttons row ------------------------------------------------------
    auto *row = new QHBoxLayout;
    row->setSpacing(4);

    auto *prev = makeButton(QStringLiteral("prev"), tr("Previous file (P)"));
    connect(prev, &QToolButton::clicked, this, &ControlBar::previousClicked);
    row->addWidget(prev);

    auto *frameBack = makeButton(QStringLiteral("frame-back"),
                                 tr("Frame step backward (,)"));
    connect(frameBack, &QToolButton::clicked, this, &ControlBar::frameBackClicked);
    row->addWidget(frameBack);

    m_playButton = makeButton(QStringLiteral("play"), tr("Play / Pause (Space)"));
    m_playButton->setIconSize(QSize(28, 28));
    connect(m_playButton, &QToolButton::clicked, this, &ControlBar::playPauseClicked);
    row->addWidget(m_playButton);

    auto *frameFwd = makeButton(QStringLiteral("frame-forward"),
                                tr("Frame step forward (.)"));
    connect(frameFwd, &QToolButton::clicked, this, &ControlBar::frameForwardClicked);
    row->addWidget(frameFwd);

    auto *next = makeButton(QStringLiteral("next"), tr("Next file (N)"));
    connect(next, &QToolButton::clicked, this, &ControlBar::nextClicked);
    row->addWidget(next);

    auto *stop = makeButton(QStringLiteral("stop"), tr("Stop"));
    connect(stop, &QToolButton::clicked, this, &ControlBar::stopClicked);
    row->addWidget(stop);

    m_timeLabel = new QLabel(QStringLiteral("00:00 / 00:00"), this);
    m_timeLabel->setObjectName(QStringLiteral("timeLabel"));
    row->addSpacing(10);
    row->addWidget(m_timeLabel);

    row->addStretch();

    // --- Right cluster ----------------------------------------------------
    m_muteButton = makeButton(QStringLiteral("volume"), tr("Mute"));
    connect(m_muteButton, &QToolButton::clicked, this, &ControlBar::muteToggled);
    row->addWidget(m_muteButton);

    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_volumeSlider->setRange(0, 125);
    m_volumeSlider->setValue(100);
    m_volumeSlider->setFixedWidth(110);
    m_volumeSlider->setToolTip(tr("Volume (0-125%)"));
    connect(m_volumeSlider, &QSlider::valueChanged,
            this, &ControlBar::volumeRequested);
    row->addWidget(m_volumeSlider);

    m_speedCombo = new QComboBox(this);
    m_speedCombo->setEditable(true);
    m_speedCombo->setFixedWidth(84);
    m_speedCombo->setToolTip(tr("Playback speed"));
    const QList<double> speeds = {0.1, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5,
                                  2.0, 3.0, 4.0, 5.0, 10.0};
    for (double s : speeds)
        m_speedCombo->addItem(QStringLiteral("%1x").arg(s), s);
    m_speedCombo->setCurrentIndex(4); // 1x
    connect(m_speedCombo, &QComboBox::activated, this, [this](int index) {
        emit speedRequested(m_speedCombo->itemData(index).toDouble());
    });
    connect(m_speedCombo->lineEdit(), &QLineEdit::returnPressed, this, [this] {
        QString text = m_speedCombo->currentText();
        text.remove(QLatin1Char('x'));
        bool ok = false;
        const double v = text.toDouble(&ok);
        if (ok)
            emit speedRequested(v);
    });
    row->addWidget(m_speedCombo);

    row->addSpacing(8);

    m_movieAudioButton = makeButton(QStringLiteral("movie-audio"),
                                    tr("Movie Audio Mode (M)"), true);
    connect(m_movieAudioButton, &QToolButton::clicked,
            this, &ControlBar::movieAudioToggled);
    row->addWidget(m_movieAudioButton);

    auto *subtitle = makeButton(QStringLiteral("subtitle"), tr("Subtitles"));
    connect(subtitle, &QToolButton::clicked, this, &ControlBar::subtitleClicked);
    row->addWidget(subtitle);

    auto *screenshot = makeButton(QStringLiteral("screenshot"),
                                  tr("Screenshot (S)"));
    connect(screenshot, &QToolButton::clicked, this, &ControlBar::screenshotClicked);
    row->addWidget(screenshot);

    auto *playlist = makeButton(QStringLiteral("playlist"),
                                tr("Playlist sidebar (L)"));
    connect(playlist, &QToolButton::clicked, this, &ControlBar::playlistToggled);
    row->addWidget(playlist);

    auto *settings = makeButton(QStringLiteral("settings"), tr("Settings"));
    connect(settings, &QToolButton::clicked, this, &ControlBar::settingsClicked);
    row->addWidget(settings);

    m_fullscreenButton = makeButton(QStringLiteral("fullscreen"),
                                    tr("Fullscreen (F)"));
    connect(m_fullscreenButton, &QToolButton::clicked,
            this, &ControlBar::fullscreenToggled);
    row->addWidget(m_fullscreenButton);

    root->addLayout(row);
}

QToolButton *ControlBar::makeButton(const QString &iconName,
                                    const QString &tooltip, bool checkable)
{
    auto *button = new QToolButton(this);
    button->setIcon(QIcon(QStringLiteral(":/icons/%1.svg").arg(iconName)));
    button->setIconSize(QSize(20, 20));
    button->setToolTip(tooltip);
    button->setCheckable(checkable);
    button->setCursor(Qt::PointingHandCursor);
    button->setAutoRaise(true);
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
    m_playButton->setIcon(QIcon(paused ? QStringLiteral(":/icons/play.svg")
                                       : QStringLiteral(":/icons/pause.svg")));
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
    m_timeLabel->setText(formatTime(m_position) + QStringLiteral(" / ")
                         + formatTime(m_duration));
}

void ControlBar::setDuration(double seconds)
{
    m_duration = seconds;
    setPosition(m_position);
}

void ControlBar::setVolume(int volume)
{
    QSignalBlocker blocker(m_volumeSlider);
    m_volumeSlider->setValue(volume);
}

void ControlBar::setMuted(bool muted)
{
    m_muteButton->setIcon(QIcon(muted ? QStringLiteral(":/icons/volume-mute.svg")
                                      : QStringLiteral(":/icons/volume.svg")));
}

void ControlBar::setSpeed(double speed)
{
    QSignalBlocker blocker(m_speedCombo);
    m_speedCombo->setCurrentText(QStringLiteral("%1x").arg(speed));
}

void ControlBar::setMovieAudioActive(bool active)
{
    m_movieAudioButton->setChecked(active);
}

void ControlBar::setFullscreenActive(bool active)
{
    m_fullscreenButton->setIcon(
        QIcon(active ? QStringLiteral(":/icons/fullscreen-exit.svg")
                     : QStringLiteral(":/icons/fullscreen.svg")));
}
