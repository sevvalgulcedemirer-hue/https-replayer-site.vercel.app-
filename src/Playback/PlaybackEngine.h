#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVector>

struct mpv_handle;
struct mpv_node;

/** Lightweight description of an audio/subtitle/video track. */
struct TrackInfo
{
    qint64 id = -1;
    QString type;     // "audio" | "sub" | "video"
    QString title;
    QString lang;
    bool selected = false;

    QString displayName() const;
};

/**
 * PlaybackEngine wraps a single mpv_handle and exposes a Qt-friendly API.
 * All mpv events are marshalled onto the GUI thread.
 *
 * Rendering is done by VideoWidget which shares the same handle through
 * mpvHandle().
 */
class PlaybackEngine : public QObject
{
    Q_OBJECT

public:
    explicit PlaybackEngine(class Settings *settings, QObject *parent = nullptr);
    ~PlaybackEngine() override;

    mpv_handle *mpvHandle() const { return m_mpv; }

    // ---- State accessors -------------------------------------------------
    bool isPaused() const { return m_paused; }
    bool hasMedia() const { return !m_currentFile.isEmpty(); }
    double duration() const { return m_duration; }
    double position() const { return m_position; }
    QString currentFile() const { return m_currentFile; }
    QVector<TrackInfo> audioTracks() const;
    QVector<TrackInfo> subtitleTracks() const;

    // ---- Generic property helpers ----------------------------------------
    void setProperty(const QString &name, const QVariant &value);
    QVariant getProperty(const QString &name) const;
    void command(const QStringList &args);

public slots:
    // Playback
    void loadFile(const QString &path);
    void togglePause();
    void setPaused(bool paused);
    void stop();
    void seekAbsolute(double seconds);
    void seekRelative(double seconds);
    void frameStepForward();
    void frameStepBackward();
    void chapterNext();
    void chapterPrevious();
    void setSpeed(double speed);

    // Audio
    void setVolume(int volume);        // 0..125
    void setMuted(bool muted);
    void setAudioTrack(qint64 id);
    void setAudioFilter(const QString &filterGraph);

    // Subtitles
    void setSubtitleTrack(qint64 id);  // -1 disables
    void addSubtitleFile(const QString &path);
    void setSubtitleDelay(double seconds);

    // Screenshot (original resolution, no OSD)
    bool takeScreenshot(const QString &filePath, const QString &format);

signals:
    void fileLoaded(const QString &path);
    void endReached();
    void pausedChanged(bool paused);
    void positionChanged(double seconds);
    void durationChanged(double seconds);
    void volumeChanged(int volume);
    void mutedChanged(bool muted);
    void speedChanged(double speed);
    void tracksChanged();
    void subtitleTextChanged(const QString &text);
    void mediaTitleChanged(const QString &title);
    void errorOccurred(const QString &message);

private:
    void initialize();
    void applyStartupOptions();
    Q_INVOKABLE void processEvents();
    void handlePropertyChange(const QString &name, const QVariant &value);
    void refreshTracks(const QVariant &trackListNode);

    static QVariant nodeToVariant(const mpv_node *node);

    mpv_handle *m_mpv = nullptr;
    class Settings *m_settings = nullptr;

    // Cached state (GUI thread only)
    bool m_paused = true;
    double m_position = 0.0;
    double m_duration = 0.0;
    QString m_currentFile;
    QVector<TrackInfo> m_tracks;
};
