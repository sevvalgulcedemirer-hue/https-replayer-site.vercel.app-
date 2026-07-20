#pragma once

#include <QApplication>

#include <memory>

class PlaybackEngine;
class PlaylistManager;
class SubtitleManager;
class AudioManager;
class Settings;
class ThemeManager;
class TtsManager;
class MainWindow;

/**
 * Application owns every top-level service (composition root) and wires
 * them together via constructor injection. There is no global mutable
 * state anywhere else in the code base.
 */
class Application : public QApplication
{
    Q_OBJECT

public:
    Application(int &argc, char **argv);
    ~Application() override;

    int run();

protected:
    /** Handles Finder / dock "open with" on macOS (QFileOpenEvent). */
    bool event(QEvent *event) override;

private:
    std::unique_ptr<Settings> m_settings;
    std::unique_ptr<ThemeManager> m_theme;
    std::unique_ptr<PlaybackEngine> m_engine;
    std::unique_ptr<PlaylistManager> m_playlist;
    std::unique_ptr<SubtitleManager> m_subtitles;
    std::unique_ptr<AudioManager> m_audio;
    std::unique_ptr<TtsManager> m_tts;
    std::unique_ptr<MainWindow> m_window;

    /** File requested before the window existed (macOS launch-by-open). */
    QString m_pendingFile;
};
