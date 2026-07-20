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
#include "UI/PlaylistSidebar.h"
#include "UI/SettingsDialog.h"
#include "UI/TitleBar.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMimeData>
#include <QMouseEvent>
#include <QShortcut>
#include <QTimer>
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

    m_sidebar = new PlaylistSidebar(m_playlist, central);
    contentRow->addWidget(m_sidebar);

    rootLayout->addLayout(contentRow, 1);

    m_controls = new ControlBar(central);
    rootLayout->addWidget(m_controls);

    setCentralWidget(central);

    // Auto-hide timer for cursor/controls in fullscreen.
    m_hideTimer = new QTimer(this);
    m_hideTimer->setInterval(kCursorHideDelayMs);
    m_hideTimer->setSingleShot(true);
    connect(m_hideTimer, &QTimer::timeout, this, &MainWindow::hideControlsIfIdle);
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
    connect(m_controls, &ControlBar::stopClicked,
            m_engine, &PlaybackEngine::stop);
    connect(m_controls, &ControlBar::previousClicked,
            m_playlist, &PlaylistManager::previous);
    connect(m_controls, &ControlBar::nextClicked,
            m_playlist, &PlaylistManager::next);
    connect(m_controls, &ControlBar::frameBackClicked,
            m_engine, &PlaybackEngine::frameStepBackward);
    connect(m_controls, &ControlBar::frameForwardClicked,
            m_engine, &PlaybackEngine::frameStepForward);
    connect(m_controls, &ControlBar::seekRequested,
            m_engine, &PlaybackEngine::seekAbsolute);
    connect(m_controls, &ControlBar::volumeRequested,
            m_audio, &AudioManager::setVolume);
    connect(m_controls, &ControlBar::muteToggled,
            m_audio, &AudioManager::toggleMute);
    connect(m_controls, &ControlBar::speedRequested,
            m_engine, &PlaybackEngine::setSpeed);
    connect(m_controls, &ControlBar::movieAudioToggled,
            m_audio, &AudioManager::toggleMovieAudioMode);
    connect(m_controls, &ControlBar::screenshotClicked,
            this, &MainWindow::takeScreenshot);
    connect(m_controls, &ControlBar::playlistToggled,
            m_sidebar, &PlaylistSidebar::toggle);
    connect(m_controls, &ControlBar::fullscreenToggled,
            this, &MainWindow::toggleFullscreen);
    connect(m_controls, &ControlBar::subtitleClicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(
            this, tr("Load subtitle"), QString(),
            tr("Subtitles (*.srt *.ass *.ssa *.vtt *.sub)"));
        if (!file.isEmpty())
            m_subtitles->loadSubtitleFile(file);
    });
    connect(m_controls, &ControlBar::settingsClicked, this, [this] {
        SettingsDialog dialog(m_engine, m_subtitles, m_audio, m_tts,
                              m_theme, m_settings, this);
        dialog.exec();
    });

    // Playlist -> playback
    connect(m_playlist, &PlaylistManager::playRequested,
            m_engine, &PlaybackEngine::loadFile);

    // Video area interactions
    connect(m_video, &VideoWidget::doubleClicked,
            this, &MainWindow::toggleFullscreen);
    connect(m_video, &VideoWidget::mouseMoved,
            this, &MainWindow::onCursorActivity);

    // Title bar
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
        m_controls->setVisible(true);
        unsetCursor();
        m_hideTimer->stop();
    }
    m_controls->setFullscreenActive(m_fullscreen);
}

void MainWindow::onCursorActivity()
{
    if (!m_fullscreen)
        return;

    m_controls->setVisible(true);
    unsetCursor();
    m_hideTimer->start();
}

void MainWindow::hideControlsIfIdle()
{
    if (!m_fullscreen)
        return;

    m_controls->setVisible(false);
    setCursor(Qt::BlankCursor);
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
