#include "Application.h"

#include "Audio/AudioManager.h"
#include "Playback/PlaybackEngine.h"
#include "Playlist/PlaylistManager.h"
#include "Settings/Settings.h"
#include "Subtitle/SubtitleManager.h"
#include "TTS/TtsManager.h"
#include "Theme/ThemeManager.h"
#include "UI/MainWindow.h"

#include <QCommandLineParser>
#include <QFileInfo>
#include <QFileOpenEvent>

Application::Application(int &argc, char **argv)
    : QApplication(argc, argv)
{
    setApplicationName(QStringLiteral("RePlayer"));
    setOrganizationName(QStringLiteral("RePlayer"));
    setApplicationVersion(QStringLiteral("1.0.0"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
}

Application::~Application() = default;

bool Application::event(QEvent *event)
{
    if (event->type() == QEvent::FileOpen) {
        const QString path =
            static_cast<QFileOpenEvent *>(event)->file();
        if (m_window)
            m_window->openMedia(path);
        else
            m_pendingFile = path;   // arrived before run() built the window
        return true;
    }
    return QApplication::event(event);
}

int Application::run()
{
    // --- Composition root -------------------------------------------------
    m_settings = std::make_unique<Settings>();
    m_theme = std::make_unique<ThemeManager>(m_settings.get());
    m_engine = std::make_unique<PlaybackEngine>(m_settings.get());
    m_playlist = std::make_unique<PlaylistManager>();
    m_subtitles = std::make_unique<SubtitleManager>(m_engine.get(), m_settings.get());
    m_audio = std::make_unique<AudioManager>(m_engine.get(), m_settings.get());
    m_tts = std::make_unique<TtsManager>(m_engine.get(), m_settings.get());

    m_theme->apply();

    m_window = std::make_unique<MainWindow>(
        m_engine.get(),
        m_playlist.get(),
        m_subtitles.get(),
        m_audio.get(),
        m_tts.get(),
        m_theme.get(),
        m_settings.get());

    m_window->show();

    // --- Command line: file passed by Explorer / "Open with" --------------
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("file"),
                                 QStringLiteral("Media file to open"));
    parser.process(*this);

    QString startupFile = m_pendingFile;
    const QStringList args = parser.positionalArguments();
    if (!args.isEmpty())
        startupFile = args.first();

    if (!startupFile.isEmpty()) {
        const QFileInfo info(startupFile);
        if (info.exists() && info.isFile())
            m_window->openMedia(info.absoluteFilePath());
    }

    return exec();
}
