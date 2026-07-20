#pragma once

#include <QMainWindow>

class QTimer;
class PlaybackEngine;
class PlaylistManager;
class SubtitleManager;
class AudioManager;
class TtsManager;
class ThemeManager;
class Settings;
class VideoWidget;
class ControlBar;
class TitleBar;
class Sidebar;
class QToolButton;
class QGraphicsOpacityEffect;
class QPropertyAnimation;

/**
 * Borderless, rounded-corner main window:
 *
 *  [TitleBar                                   ]
 *  [ VideoWidget                    | Sidebar  ]
 *  [ ControlBar (auto-hide overlay in FS)      ]
 *
 * Window dragging and resizing go through the platform: WM_NCHITTEST on
 * Windows (keeps Aero Snap), Qt's system move/resize handles elsewhere.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(PlaybackEngine *engine,
               PlaylistManager *playlist,
               SubtitleManager *subtitles,
               AudioManager *audio,
               TtsManager *tts,
               ThemeManager *theme,
               Settings *settings,
               QWidget *parent = nullptr);

public slots:
    /** Opens a media file: builds the folder playlist and starts playback. */
    void openMedia(const QString &path);
    void openFileDialog();
    void toggleFullscreen();
    /** Builds and shows the control bar's overflow menu at @p globalPos. */
    void showMainMenu(const QPoint &globalPos);
    void takeScreenshot();

protected:
    void showEvent(QShowEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
#ifdef Q_OS_WIN
    bool nativeEvent(const QByteArray &eventType, void *message,
                     qintptr *result) override;
#endif

private slots:
    void onCursorActivity();
    void hideControlsIfIdle();

private:
    void setupUi();
    /** Stores the current playback position so the file can resume later. */
    void saveWatchPosition();
    void fadeControls(bool visible);
    /** Creates the previous/next arrows that float over the video edges. */
    void setupNavOverlay();
    /** Re-centres the arrows on the video and hides them when unusable. */
    void updateNavOverlay();
    void setupShortcuts();
    void connectSignals();

    /** Which window edges the given window-local point sits on, if any. */
    Qt::Edges edgesAt(const QPoint &pos) const;
    bool resizable() const;

    PlaybackEngine *m_engine = nullptr;
    PlaylistManager *m_playlist = nullptr;
    SubtitleManager *m_subtitles = nullptr;
    AudioManager *m_audio = nullptr;
    TtsManager *m_tts = nullptr;
    ThemeManager *m_theme = nullptr;
    Settings *m_settings = nullptr;

    VideoWidget *m_video = nullptr;
    ControlBar *m_controls = nullptr;
    TitleBar *m_titleBar = nullptr;
    Sidebar *m_sidebar = nullptr;
    QTimer *m_hideTimer = nullptr;
    QGraphicsOpacityEffect *m_controlsOpacity = nullptr;
    QPropertyAnimation *m_controlsFade = nullptr;
    QToolButton *m_prevOverlay = nullptr;
    QToolButton *m_nextOverlay = nullptr;

    bool m_fullscreen = false;
    bool m_chromeApplied = false;
};
