#include "MainWindow.h"

#include "Audio/AudioManager.h"
#include "Platform/NativeWindow.h"
#include "Playback/PlaybackEngine.h"
#include "Playback/VideoWidget.h"
#include "Playlist/PlaylistManager.h"
#include "Settings/Settings.h"
#include "Subtitle/SubtitleManager.h"
#include "TTS/TtsManager.h"
#include "Theme/ThemeManager.h"
#include "UI/ControlBar.h"
#include "UI/Sidebar.h"
#include "UI/SettingsDialog.h"
#include "UI/TitleBar.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QMimeData>
#include <QMenu>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QShortcut>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#endif

namespace {
constexpr int kCursorHideDelayMs = 2500;
constexpr int kResizeBorder = 6;
} // namespace

MainWindow::MainWindow(PlaybackEngine *engine,
                       PlaylistManager *playlist,
                       SubtitleManager *subtitles,
                       AudioManager *audio,
                       TtsManager *tts,
                       ThemeManager *theme,
                       Settings *settings,
                       QWidget *parent)
    : QMainWindow(parent)
    , m_engine(engine)
    , m_playlist(playlist)
    , m_subtitles(subtitles)
    , m_audio(audio)
    , m_tts(tts)
    , m_theme(theme)
    , m_settings(settings)
{
    setupUi();
    setupShortcuts();
    connectSignals();
}

// ---------------------------------------------------------------------------
// UI construction
// ---------------------------------------------------------------------------
void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("RePlayer"));
    resize(1180, 700);
    setAcceptDrops(true);
    setMouseTracking(true);

    // Borderless on every platform; the chrome (rounded corners, dark mode)
    // and the drag/resize plumbing are platform-specific, see NativeWindow.
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);

    auto *central = new QWidget(this);
    central->setMouseTracking(true);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    m_titleBar = new TitleBar(central);
    rootLayout->addWidget(m_titleBar);

    auto *contentRow = new QHBoxLayout;
    contentRow->setContentsMargins(0, 0, 0, 0);
    contentRow->setSpacing(0);

    m_video = new VideoWidget(m_engine, central);
    contentRow->addWidget(m_video, 1);

    m_sidebar = new Sidebar(m_playlist, m_engine, m_settings, central);
    contentRow->addWidget(m_sidebar);

    rootLayout->addLayout(contentRow, 1);

    m_controls = new ControlBar(central);
    rootLayout->addWidget(m_controls);

    setCentralWidget(central);

    setupNavOverlay();

    // Auto-hide timer for cursor/controls in fullscreen.
    m_hideTimer = new QTimer(this);
    m_hideTimer->setInterval(kCursorHideDelayMs);
    m_hideTimer->setSingleShot(true);
    connect(m_hideTimer, &QTimer::timeout, this, &MainWindow::hideControlsIfIdle);

    // Smooth fade for the auto-hiding controls (PRD: no hard cuts). The effect
    // sits on the control bar only - never on the video widget, since an
    // opacity effect on a QOpenGLWidget forces a slow software composite.
    m_controlsOpacity = new QGraphicsOpacityEffect(m_controls);
    m_controlsOpacity->setOpacity(1.0);
    m_controls->setGraphicsEffect(m_controlsOpacity);

    m_controlsFade = new QPropertyAnimation(m_controlsOpacity, "opacity", this);
    m_controlsFade->setDuration(220);
    m_controlsFade->setEasingCurve(QEasingCurve::InOutQuad);
    connect(m_controlsFade, &QPropertyAnimation::finished, this, [this] {
        if (qFuzzyIsNull(m_controlsOpacity->opacity())) {
            m_controls->setVisible(false);
            updateNavOverlay();
        }
    });
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);

    // The native handle only exists once the window has been shown, and the
    // chrome must be applied exactly once.
    if (!m_chromeApplied) {
        m_chromeApplied = true;
        NativeWindow::applyChrome(this);
    }
}

void MainWindow::setupShortcuts()
{
    auto add = [this](const QKeySequence &sequence, auto slot) {
        auto *shortcut = new QShortcut(sequence, this);
        connect(shortcut, &QShortcut::activated, this, slot);
    };

    add(Qt::Key_Space, [this] { m_engine->togglePause(); });
    add(Qt::Key_Left,  [this] { m_engine->seekRelative(-5.0); });
    add(Qt::Key_Right, [this] { m_engine->seekRelative(5.0); });
    add(Qt::Key_Up,    [this] { m_audio->setVolume(m_audio->volume() + 5); });
    add(Qt::Key_Down,  [this] { m_audio->setVolume(m_audio->volume() - 5); });
    add(Qt::Key_N,     [this] { m_playlist->next(); });
    add(Qt::Key_P,     [this] { m_playlist->previous(); });
    add(Qt::Key_S,     [this] { takeScreenshot(); });
    add(Qt::Key_F,     [this] { toggleFullscreen(); });
    add(Qt::Key_M,     [this] { m_audio->toggleMovieAudioMode(); });
    add(Qt::Key_L,     [this] { m_sidebar->toggle(); });
    add(Qt::Key_Comma, [this] { m_engine->frameStepBackward(); });
    add(Qt::Key_Period,[this] { m_engine->frameStepForward(); });
    add(Qt::Key_PageUp,   [this] { m_engine->chapterPrevious(); });
    add(Qt::Key_PageDown, [this] { m_engine->chapterNext(); });
    add(QKeySequence::Open, [this] { openFileDialog(); });
    add(Qt::Key_Escape, [this] {
        if (m_fullscreen)
            toggleFullscreen();
    });
}

void MainWindow::connectSignals()
{
    // Engine -> UI
    connect(m_engine, &PlaybackEngine::pausedChanged,
            m_controls, &ControlBar::setPaused);
    connect(m_engine, &PlaybackEngine::positionChanged,
            m_controls, &ControlBar::setPosition);
    connect(m_engine, &PlaybackEngine::durationChanged,
            m_controls, &ControlBar::setDuration);
    connect(m_engine, &PlaybackEngine::speedChanged,
            m_controls, &ControlBar::setSpeed);
    connect(m_engine, &PlaybackEngine::mediaTitleChanged,
            m_titleBar, &TitleBar::setTitle);
    connect(m_engine, &PlaybackEngine::endReached, this, [this] {
        // Auto-advance to the next playlist entry.
        m_playlist->next();
    });

    // Audio -> UI
    connect(m_audio, &AudioManager::volumeChanged,
            m_controls, &ControlBar::setVolume);
    connect(m_audio, &AudioManager::mutedChanged,
            m_controls, &ControlBar::setMuted);
    connect(m_audio, &AudioManager::movieAudioModeChanged,
            m_controls, &ControlBar::setMovieAudioActive);
    m_controls->setVolume(m_audio->volume());
    m_controls->setMovieAudioActive(m_audio->movieAudioMode());

    // Controls -> logic
    connect(m_controls, &ControlBar::playPauseClicked,
            m_engine, &PlaybackEngine::togglePause);
    connect(m_controls, &ControlBar::previousClicked,
            m_playlist, &PlaylistManager::previous);
    connect(m_controls, &ControlBar::nextClicked,
            m_playlist, &PlaylistManager::next);
    connect(m_controls, &ControlBar::seekBackClicked, this, [this] {
        m_engine->seekRelative(-10.0);
    });
    connect(m_controls, &ControlBar::seekForwardClicked, this, [this] {
        m_engine->seekRelative(10.0);
    });
    connect(m_controls, &ControlBar::seekRequested,
            m_engine, &PlaybackEngine::seekAbsolute);
    connect(m_controls, &ControlBar::volumeRequested,
            m_audio, &AudioManager::setVolume);
    connect(m_controls, &ControlBar::muteToggled,
            m_audio, &AudioManager::toggleMute);
    connect(m_controls, &ControlBar::screenshotClicked,
            this, &MainWindow::takeScreenshot);
    connect(m_controls, &ControlBar::fullscreenToggled,
            this, &MainWindow::toggleFullscreen);
    connect(m_controls, &ControlBar::menuRequested,
            this, &MainWindow::showMainMenu);
    connect(m_controls, &ControlBar::subtitleClicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(
            this, tr("Load subtitle"), QString(),
            tr("Subtitles (*.srt *.ass *.ssa *.vtt *.sub)"));
        if (!file.isEmpty())
            m_subtitles->loadSubtitleFile(file);
    });

    // Playlist -> playback
    connect(m_playlist, &PlaylistManager::playRequested,
            m_engine, &PlaybackEngine::loadFile);

    // Library entry activated in the sidebar
    connect(m_sidebar, &Sidebar::openFileRequested,
            this, &MainWindow::openMedia);

    // Resume where this file was last stopped.
    connect(m_engine, &PlaybackEngine::fileLoaded, this,
            [this](const QString &path) {
                const double resume = m_settings->watchPosition(path);
                if (resume > 0.0)
                    m_engine->seekAbsolute(resume);
            });

    // Video area interactions
    connect(m_video, &VideoWidget::doubleClicked,
            this, &MainWindow::toggleFullscreen);
    connect(m_video, &VideoWidget::mouseMoved,
            this, &MainWindow::onCursorActivity);

    // Title bar
    connect(m_titleBar, &TitleBar::backClicked,
            m_sidebar, &Sidebar::showLibrary);
    connect(m_titleBar, &TitleBar::minimizeClicked,
            this, &MainWindow::showMinimized);
    connect(m_titleBar, &TitleBar::maximizeClicked, this, [this] {
        isMaximized() ? showNormal() : showMaximized();
    });
    connect(m_titleBar, &TitleBar::closeClicked, this, &MainWindow::close);
}

// ---------------------------------------------------------------------------
// Media handling
// ---------------------------------------------------------------------------
void MainWindow::openMedia(const QString &path)
{
    if (!PlaylistManager::isSupportedFile(path))
        return;

    saveWatchPosition();   // for the file being replaced
    m_playlist->buildFromFile(path);
    m_engine->loadFile(path);
    m_settings->addRecentFile(path);
}

void MainWindow::openFileDialog()
{
    QStringList filters;
    for (const QString &ext : PlaylistManager::supportedExtensions())
        filters << QStringLiteral("*.") + ext;

    const QString file = QFileDialog::getOpenFileName(
        this, tr("Open media"), QString(),
        tr("Media files (%1);;All files (*)").arg(filters.join(QLatin1Char(' '))));
    if (!file.isEmpty())
        openMedia(file);
}

void MainWindow::takeScreenshot()
{
    const QString dirPath = m_settings->screenshotDirectory();
    QDir().mkpath(dirPath);

    const QString format = m_settings->screenshotFormat();
    const QString base = QFileInfo(m_engine->currentFile()).completeBaseName();
    const QString stamp =
        QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-hhmmsszzz"));
    const QString path = QStringLiteral("%1/%2-%3.%4")
                             .arg(dirPath,
                                  base.isEmpty() ? QStringLiteral("shot") : base,
                                  stamp, format);

    m_engine->takeScreenshot(path, format);
}

void MainWindow::toggleFullscreen()
{
    m_fullscreen = !m_fullscreen;

    m_titleBar->setVisible(!m_fullscreen);
    if (m_fullscreen) {
        showFullScreen();
        m_hideTimer->start();
    } else {
        showNormal();
        fadeControls(true);
        unsetCursor();
        m_hideTimer->stop();
    }
    m_controls->setFullscreenActive(m_fullscreen);
}

void MainWindow::onCursorActivity()
{
    if (!m_fullscreen)
        return;

    fadeControls(true);
    unsetCursor();
    m_hideTimer->start();
}

void MainWindow::hideControlsIfIdle()
{
    if (!m_fullscreen)
        return;

    fadeControls(false);
    setCursor(Qt::BlankCursor);
}

void MainWindow::showMainMenu(const QPoint &globalPos)
{
    QMenu menu(this);

    QAction *open = menu.addAction(tr("Open file..."));
    open->setShortcut(QKeySequence::Open);
    connect(open, &QAction::triggered, this, &MainWindow::openFileDialog);

    QAction *sidebar = menu.addAction(tr("Playlist sidebar"));
    sidebar->setShortcut(Qt::Key_L);
    connect(sidebar, &QAction::triggered, m_sidebar, &Sidebar::toggle);

    menu.addSeparator();

    // Speed presets, per the PRD range of 0.1x to 10x.
    QMenu *speed = menu.addMenu(tr("Playback speed"));
    const double current = m_engine->getProperty(QStringLiteral("speed")).toDouble();
    for (double value : {0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0, 3.0, 4.0, 5.0, 10.0}) {
        QAction *action = speed->addAction(QStringLiteral("%1x").arg(value));
        action->setCheckable(true);
        action->setChecked(qFuzzyCompare(current, value));
        connect(action, &QAction::triggered, this, [this, value] {
            m_engine->setSpeed(value);
        });
    }

    QAction *movieAudio = menu.addAction(tr("Movie Audio Mode"));
    movieAudio->setCheckable(true);
    movieAudio->setChecked(m_audio->movieAudioMode());
    movieAudio->setShortcut(Qt::Key_M);
    connect(movieAudio, &QAction::triggered,
            m_audio, &AudioManager::toggleMovieAudioMode);

    menu.addSeparator();

    QAction *frameBack = menu.addAction(tr("Frame step backward"));
    frameBack->setShortcut(Qt::Key_Comma);
    connect(frameBack, &QAction::triggered,
            m_engine, &PlaybackEngine::frameStepBackward);

    QAction *frameForward = menu.addAction(tr("Frame step forward"));
    frameForward->setShortcut(Qt::Key_Period);
    connect(frameForward, &QAction::triggered,
            m_engine, &PlaybackEngine::frameStepForward);

    QAction *stop = menu.addAction(tr("Stop"));
    connect(stop, &QAction::triggered, m_engine, &PlaybackEngine::stop);

    menu.addSeparator();

    QAction *settings = menu.addAction(tr("Settings..."));
    connect(settings, &QAction::triggered, this, [this] {
        SettingsDialog dialog(m_engine, m_subtitles, m_audio, m_tts,
                              m_theme, m_settings, this);
        dialog.exec();
    });

    menu.exec(globalPos);
}

void MainWindow::setupNavOverlay()
{
    // The arrows are children of the video widget so they sit on top of the
    // picture and move with it; they are positioned by hand in
    // updateNavOverlay() rather than by a layout.
    const auto make = [this](const QString &icon, const QString &tip) {
        auto *button = new QToolButton(m_video);
        button->setObjectName(QStringLiteral("navButton"));
        button->setIcon(QIcon(QStringLiteral(":/icons/%1.svg").arg(icon)));
        button->setIconSize(QSize(26, 26));
        button->setFixedSize(52, 52);
        button->setToolTip(tip);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
        button->hide();
        return button;
    };

    m_prevOverlay = make(QStringLiteral("chevron-left"), tr("Previous file (P)"));
    m_nextOverlay = make(QStringLiteral("chevron-right"), tr("Next file (N)"));

    connect(m_prevOverlay, &QToolButton::clicked,
            m_playlist, &PlaylistManager::previous);
    connect(m_nextOverlay, &QToolButton::clicked,
            m_playlist, &PlaylistManager::next);

    // Follow the video area as the window resizes.
    m_video->installEventFilter(this);

    connect(m_playlist, &PlaylistManager::playlistChanged,
            this, &MainWindow::updateNavOverlay);
    connect(m_playlist, &PlaylistManager::currentIndexChanged,
            this, [this] { updateNavOverlay(); });

    updateNavOverlay();
}

void MainWindow::updateNavOverlay()
{
    if (!m_prevOverlay || !m_nextOverlay)
        return;

    constexpr int margin = 18;
    const int y = (m_video->height() - m_prevOverlay->height()) / 2;

    m_prevOverlay->move(margin, y);
    m_nextOverlay->move(m_video->width() - m_nextOverlay->width() - margin, y);

    // An arrow that cannot go anywhere is clutter, so it is hidden outright.
    // In fullscreen the arrows come and go with the rest of the chrome.
    const bool chromeVisible = m_controls->isVisible();
    m_prevOverlay->setVisible(chromeVisible && m_playlist->hasPrevious());
    m_nextOverlay->setVisible(chromeVisible && m_playlist->hasNext());
    m_prevOverlay->raise();
    m_nextOverlay->raise();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_video && event->type() == QEvent::Resize)
        updateNavOverlay();
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::fadeControls(bool visible)
{
    m_controlsFade->stop();
    if (visible)
        m_controls->setVisible(true);   // must be mapped before it can fade in
    m_controlsFade->setStartValue(m_controlsOpacity->opacity());
    m_controlsFade->setEndValue(visible ? 1.0 : 0.0);
    m_controlsFade->start();
    updateNavOverlay();
}

void MainWindow::saveWatchPosition()
{
    const QString file = m_engine->currentFile();
    const double position = m_engine->position();
    // Near the very start or the very end there is nothing worth resuming.
    if (file.isEmpty() || position < 15.0)
        return;
    const double duration = m_engine->duration();
    if (duration > 0.0 && position > duration - 15.0)
        m_settings->setWatchPosition(file, 0.0);
    else
        m_settings->setWatchPosition(file, position);
}

// ---------------------------------------------------------------------------
// Drag & drop (media + subtitles)
// ---------------------------------------------------------------------------
void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    for (const QUrl &url : urls) {
        const QString path = url.toLocalFile();
        if (SubtitleManager::isSubtitleFile(path))
            m_subtitles->loadSubtitleFile(path);
        else if (PlaylistManager::isSupportedFile(path))
            openMedia(path);
    }
    event->acceptProposedAction();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveWatchPosition();
    m_engine->stop();
    QMainWindow::closeEvent(event);
}

// ---------------------------------------------------------------------------
// Frameless resizing
// ---------------------------------------------------------------------------
bool MainWindow::resizable() const
{
    return !m_fullscreen && !isMaximized();
}

Qt::Edges MainWindow::edgesAt(const QPoint &pos) const
{
    Qt::Edges edges;
    if (pos.x() < kResizeBorder)
        edges |= Qt::LeftEdge;
    if (pos.x() > width() - kResizeBorder)
        edges |= Qt::RightEdge;
    if (pos.y() < kResizeBorder)
        edges |= Qt::TopEdge;
    if (pos.y() > height() - kResizeBorder)
        edges |= Qt::BottomEdge;
    return edges;
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    // Windows routes this through WM_NCHITTEST instead; see nativeEvent().
    if (!NativeWindow::usesNativeHitTest() && resizable()
        && event->button() == Qt::LeftButton) {
        const Qt::Edges edges = edgesAt(event->position().toPoint());
        if (edges) {
            NativeWindow::startSystemResize(this, edges);
            event->accept();
            return;
        }
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (!NativeWindow::usesNativeHitTest() && resizable() && !m_fullscreen) {
        const Qt::Edges edges = edgesAt(event->position().toPoint());
        const bool left = edges.testFlag(Qt::LeftEdge);
        const bool right = edges.testFlag(Qt::RightEdge);
        const bool top = edges.testFlag(Qt::TopEdge);
        const bool bottom = edges.testFlag(Qt::BottomEdge);

        if ((top && left) || (bottom && right))
            setCursor(Qt::SizeFDiagCursor);
        else if ((top && right) || (bottom && left))
            setCursor(Qt::SizeBDiagCursor);
        else if (left || right)
            setCursor(Qt::SizeHorCursor);
        else if (top || bottom)
            setCursor(Qt::SizeVerCursor);
        else
            unsetCursor();
    }
    QMainWindow::mouseMoveEvent(event);
}

// ---------------------------------------------------------------------------
// Native window: resize borders + draggable custom title bar (Windows)
// ---------------------------------------------------------------------------
#ifdef Q_OS_WIN
bool MainWindow::nativeEvent(const QByteArray &eventType, void *message,
                             qintptr *result)
{
    if (eventType != "windows_generic_MSG")
        return QMainWindow::nativeEvent(eventType, message, result);

    MSG *msg = static_cast<MSG *>(message);
    if (msg->message == WM_NCHITTEST && resizable()) {
        const LONG x = GET_X_LPARAM(msg->lParam);
        const LONG y = GET_Y_LPARAM(msg->lParam);
        const QPoint global(x, y);
        const QPoint local = mapFromGlobal(global);

        const bool left = local.x() < kResizeBorder;
        const bool right = local.x() > width() - kResizeBorder;
        const bool top = local.y() < kResizeBorder;
        const bool bottom = local.y() > height() - kResizeBorder;

        if (top && left)     { *result = HTTOPLEFT; return true; }
        if (top && right)    { *result = HTTOPRIGHT; return true; }
        if (bottom && left)  { *result = HTBOTTOMLEFT; return true; }
        if (bottom && right) { *result = HTBOTTOMRIGHT; return true; }
        if (left)            { *result = HTLEFT; return true; }
        if (right)           { *result = HTRIGHT; return true; }
        if (top)             { *result = HTTOP; return true; }
        if (bottom)          { *result = HTBOTTOM; return true; }

        // Title bar drag region, minus its caption buttons. widgetAt() returns
        // null when the cursor is over another application's window during a
        // drag, so it must be null-checked before use.
        if (m_titleBar->isVisible() && local.y() < m_titleBar->height()) {
            const QWidget *under = qApp->widgetAt(global);
            if (!under || !under->inherits("QToolButton")) {
                *result = HTCAPTION;
                return true;
            }
        }
    }

    return QMainWindow::nativeEvent(eventType, message, result);
}
#endif
