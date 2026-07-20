#include "PlaybackEngine.h"

#include "Settings/Settings.h"

#include <mpv/client.h>

#include <QFileInfo>
#include <QMetaObject>

#include <stdexcept>

// ---------------------------------------------------------------------------
// TrackInfo
// ---------------------------------------------------------------------------
QString TrackInfo::displayName() const
{
    QString name = QStringLiteral("#%1").arg(id);
    if (!lang.isEmpty())
        name += QStringLiteral(" [%1]").arg(lang);
    if (!title.isEmpty())
        name += QStringLiteral(" %1").arg(title);
    return name;
}

// ---------------------------------------------------------------------------
// Construction / initialisation
// ---------------------------------------------------------------------------
PlaybackEngine::PlaybackEngine(Settings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    initialize();
}

PlaybackEngine::~PlaybackEngine()
{
    if (m_mpv) {
        mpv_set_wakeup_callback(m_mpv, nullptr, nullptr);
        mpv_terminate_destroy(m_mpv);
        m_mpv = nullptr;
    }
}

void PlaybackEngine::initialize()
{
    m_mpv = mpv_create();
    if (!m_mpv)
        throw std::runtime_error("Failed to create mpv instance");

    applyStartupOptions();

    if (mpv_initialize(m_mpv) < 0)
        throw std::runtime_error("Failed to initialize mpv");

    // Observe every property the UI cares about.
    mpv_observe_property(m_mpv, 0, "pause", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "time-pos", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "duration", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "volume", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "mute", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "speed", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "track-list", MPV_FORMAT_NODE);
    mpv_observe_property(m_mpv, 0, "sub-text", MPV_FORMAT_STRING);
    mpv_observe_property(m_mpv, 0, "media-title", MPV_FORMAT_STRING);
    // Note: "eof-reached" is deliberately NOT observed. With keep-open=yes it
    // fires alongside MPV_EVENT_END_FILE, and two endReached() signals would
    // advance the playlist twice, silently skipping a file.

    // Marshal mpv events onto the GUI thread.
    mpv_set_wakeup_callback(m_mpv, [](void *ctx) {
        auto *self = static_cast<PlaybackEngine *>(ctx);
        QMetaObject::invokeMethod(self, "processEvents", Qt::QueuedConnection);
    }, this);
}

void PlaybackEngine::applyStartupOptions()
{
    auto opt = [this](const char *name, const char *value) {
        mpv_set_option_string(m_mpv, name, value);
    };

    // We render through the libmpv render API (see VideoWidget).
    opt("vo", "libmpv");

    // Hardware acceleration: auto-safe covers D3D11VA, DXVA2, NVDEC,
    // QuickSync, AMF and VideoToolbox with automatic software fallback.
    const QString hwdec = m_settings->hardwareDecoding();
    opt("hwdec", hwdec.toUtf8().constData());

    // Stability / UX defaults
    opt("keep-open", "yes");               // do not close file at EOF
    opt("input-default-bindings", "no");   // we own all shortcuts
    opt("osc", "no");                      // custom UI, no built-in OSC
    opt("osd-level", "0");
    opt("audio-pitch-correction", "yes");  // clean audio at non-1x speeds
    opt("volume-max", "125");              // spec: volume/boost up to 125%
    opt("sub-auto", "fuzzy");              // auto-load matching subtitles
    opt("screenshot-high-bit-depth", "no");
    opt("hr-seek", "yes");                 // accurate seeking

    // HDR: tone-map HDR10/HDR10+ down to SDR displays, pass through when the
    // display supports it.
    const QString toneMapping = m_settings->toneMapping();
    opt("tone-mapping", toneMapping.toUtf8().constData());
    opt("target-colorspace-hint", "yes");

    // Performance
    opt("cache", "yes");
    opt("demuxer-max-bytes", "256MiB");
}

// ---------------------------------------------------------------------------
// Event pump (always runs on the GUI thread)
// ---------------------------------------------------------------------------
void PlaybackEngine::processEvents()
{
    if (!m_mpv)
        return;

    while (true) {
        mpv_event *event = mpv_wait_event(m_mpv, 0.0);
        if (!event || event->event_id == MPV_EVENT_NONE)
            break;

        switch (event->event_id) {
        case MPV_EVENT_FILE_LOADED:
            emit fileLoaded(m_currentFile);
            break;

        case MPV_EVENT_END_FILE: {
            const auto *ef = static_cast<mpv_event_end_file *>(event->data);
            if (ef->reason == MPV_END_FILE_REASON_EOF)
                emit endReached();
            else if (ef->reason == MPV_END_FILE_REASON_ERROR)
                emit errorOccurred(QString::fromUtf8(
                    mpv_error_string(ef->error)));
            break;
        }

        case MPV_EVENT_PROPERTY_CHANGE: {
            const auto *prop = static_cast<mpv_event_property *>(event->data);
            QVariant value;
            if (prop->data) {
                switch (prop->format) {
                case MPV_FORMAT_FLAG:
                    value = *static_cast<int *>(prop->data) != 0;
                    break;
                case MPV_FORMAT_DOUBLE:
                    value = *static_cast<double *>(prop->data);
                    break;
                case MPV_FORMAT_INT64:
                    value = qint64(*static_cast<int64_t *>(prop->data));
                    break;
                case MPV_FORMAT_STRING: {
                    const char *str = *static_cast<char **>(prop->data);
                    value = str ? QString::fromUtf8(str) : QString();
                    break;
                }
                case MPV_FORMAT_NODE:
                    value = nodeToVariant(static_cast<mpv_node *>(prop->data));
                    break;
                default:
                    break;
                }
            }
            handlePropertyChange(QString::fromUtf8(prop->name), value);
            break;
        }

        case MPV_EVENT_LOG_MESSAGE:
        default:
            break;
        }
    }
}

void PlaybackEngine::handlePropertyChange(const QString &name, const QVariant &value)
{
    if (name == QLatin1String("pause")) {
        m_paused = value.toBool();
        emit pausedChanged(m_paused);
    } else if (name == QLatin1String("time-pos")) {
        if (value.isValid()) {
            m_position = value.toDouble();
            emit positionChanged(m_position);
        }
    } else if (name == QLatin1String("duration")) {
        if (value.isValid()) {
            m_duration = value.toDouble();
            emit durationChanged(m_duration);
        }
    } else if (name == QLatin1String("volume")) {
        if (value.isValid())
            emit volumeChanged(int(value.toDouble()));
    } else if (name == QLatin1String("mute")) {
        emit mutedChanged(value.toBool());
    } else if (name == QLatin1String("speed")) {
        if (value.isValid())
            emit speedChanged(value.toDouble());
    } else if (name == QLatin1String("track-list")) {
        refreshTracks(value);
    } else if (name == QLatin1String("sub-text")) {
        emit subtitleTextChanged(value.toString());
    } else if (name == QLatin1String("media-title")) {
        emit mediaTitleChanged(value.toString());
    }
}

void PlaybackEngine::refreshTracks(const QVariant &trackListNode)
{
    m_tracks.clear();
    const QVariantList list = trackListNode.toList();
    m_tracks.reserve(list.size());
    for (const QVariant &entry : list) {
        const QVariantMap map = entry.toMap();
        TrackInfo info;
        info.id = map.value(QStringLiteral("id")).toLongLong();
        info.type = map.value(QStringLiteral("type")).toString();
        info.title = map.value(QStringLiteral("title")).toString();
        info.lang = map.value(QStringLiteral("lang")).toString();
        info.selected = map.value(QStringLiteral("selected")).toBool();
        m_tracks.push_back(info);
    }
    emit tracksChanged();
}

QVector<TrackInfo> PlaybackEngine::audioTracks() const
{
    QVector<TrackInfo> result;
    for (const TrackInfo &t : m_tracks)
        if (t.type == QLatin1String("audio"))
            result.push_back(t);
    return result;
}

QVector<TrackInfo> PlaybackEngine::subtitleTracks() const
{
    QVector<TrackInfo> result;
    for (const TrackInfo &t : m_tracks)
        if (t.type == QLatin1String("sub"))
            result.push_back(t);
    return result;
}

// ---------------------------------------------------------------------------
// mpv node -> QVariant
// ---------------------------------------------------------------------------
QVariant PlaybackEngine::nodeToVariant(const mpv_node *node)
{
    if (!node)
        return {};

    switch (node->format) {
    case MPV_FORMAT_STRING:
        return QString::fromUtf8(node->u.string);
    case MPV_FORMAT_FLAG:
        return node->u.flag != 0;
    case MPV_FORMAT_INT64:
        return qint64(node->u.int64);
    case MPV_FORMAT_DOUBLE:
        return node->u.double_;
    case MPV_FORMAT_NODE_ARRAY: {
        QVariantList list;
        for (int i = 0; i < node->u.list->num; ++i)
            list.append(nodeToVariant(&node->u.list->values[i]));
        return list;
    }
    case MPV_FORMAT_NODE_MAP: {
        QVariantMap map;
        for (int i = 0; i < node->u.list->num; ++i) {
            map.insert(QString::fromUtf8(node->u.list->keys[i]),
                       nodeToVariant(&node->u.list->values[i]));
        }
        return map;
    }
    default:
        return {};
    }
}

// ---------------------------------------------------------------------------
// Generic helpers
// ---------------------------------------------------------------------------
void PlaybackEngine::setProperty(const QString &name, const QVariant &value)
{
    if (!m_mpv)
        return;

    const QByteArray nameUtf8 = name.toUtf8();

    switch (value.typeId()) {
    case QMetaType::Bool: {
        int flag = value.toBool() ? 1 : 0;
        mpv_set_property(m_mpv, nameUtf8.constData(), MPV_FORMAT_FLAG, &flag);
        break;
    }
    case QMetaType::Int:
    case QMetaType::LongLong: {
        int64_t v = value.toLongLong();
        mpv_set_property(m_mpv, nameUtf8.constData(), MPV_FORMAT_INT64, &v);
        break;
    }
    case QMetaType::Double: {
        double v = value.toDouble();
        mpv_set_property(m_mpv, nameUtf8.constData(), MPV_FORMAT_DOUBLE, &v);
        break;
    }
    default: {
        const QByteArray utf8 = value.toString().toUtf8();
        mpv_set_property_string(m_mpv, nameUtf8.constData(), utf8.constData());
        break;
    }
    }
}

QVariant PlaybackEngine::getProperty(const QString &name) const
{
    if (!m_mpv)
        return {};

    mpv_node node;
    if (mpv_get_property(m_mpv, name.toUtf8().constData(),
                         MPV_FORMAT_NODE, &node) < 0)
        return {};

    const QVariant result = nodeToVariant(&node);
    mpv_free_node_contents(&node);
    return result;
}

void PlaybackEngine::command(const QStringList &args)
{
    if (!m_mpv || args.isEmpty())
        return;

    QVector<QByteArray> storage;
    storage.reserve(args.size());
    QVector<const char *> argv;
    argv.reserve(args.size() + 1);

    for (const QString &arg : args) {
        storage.push_back(arg.toUtf8());
        argv.push_back(storage.last().constData());
    }
    argv.push_back(nullptr);

    mpv_command(m_mpv, argv.data());
}

// ---------------------------------------------------------------------------
// Playback control
// ---------------------------------------------------------------------------
void PlaybackEngine::loadFile(const QString &path)
{
    m_currentFile = QFileInfo(path).absoluteFilePath();
    command({QStringLiteral("loadfile"), m_currentFile});
    setPaused(false);
}

void PlaybackEngine::togglePause()
{
    setPaused(!m_paused);
}

void PlaybackEngine::setPaused(bool paused)
{
    setProperty(QStringLiteral("pause"), paused);
}

void PlaybackEngine::stop()
{
    command({QStringLiteral("stop")});
    m_currentFile.clear();
    m_position = 0.0;
    m_duration = 0.0;
    emit positionChanged(0.0);
    emit durationChanged(0.0);
}

void PlaybackEngine::seekAbsolute(double seconds)
{
    command({QStringLiteral("seek"), QString::number(seconds),
             QStringLiteral("absolute+exact")});
}

void PlaybackEngine::seekRelative(double seconds)
{
    command({QStringLiteral("seek"), QString::number(seconds),
             QStringLiteral("relative")});
}

void PlaybackEngine::frameStepForward()
{
    command({QStringLiteral("frame-step")});
}

void PlaybackEngine::frameStepBackward()
{
    command({QStringLiteral("frame-back-step")});
}

void PlaybackEngine::chapterNext()
{
    command({QStringLiteral("add"), QStringLiteral("chapter"), QStringLiteral("1")});
}

void PlaybackEngine::chapterPrevious()
{
    command({QStringLiteral("add"), QStringLiteral("chapter"), QStringLiteral("-1")});
}

void PlaybackEngine::setSpeed(double speed)
{
    speed = qBound(0.1, speed, 10.0);
    setProperty(QStringLiteral("speed"), speed);
}

// ---------------------------------------------------------------------------
// Audio
// ---------------------------------------------------------------------------
void PlaybackEngine::setVolume(int volume)
{
    volume = qBound(0, volume, 125);
    setProperty(QStringLiteral("volume"), double(volume));
}

void PlaybackEngine::setMuted(bool muted)
{
    setProperty(QStringLiteral("mute"), muted);
}

void PlaybackEngine::setAudioTrack(qint64 id)
{
    if (id < 0)
        setProperty(QStringLiteral("aid"), QStringLiteral("no"));
    else
        setProperty(QStringLiteral("aid"), id);
}

void PlaybackEngine::setAudioFilter(const QString &filterGraph)
{
    if (filterGraph.isEmpty())
        command({QStringLiteral("af"), QStringLiteral("clr"), QString()});
    else
        command({QStringLiteral("af"), QStringLiteral("set"), filterGraph});
}

// ---------------------------------------------------------------------------
// Subtitles
// ---------------------------------------------------------------------------
void PlaybackEngine::setSubtitleTrack(qint64 id)
{
    if (id < 0)
        setProperty(QStringLiteral("sid"), QStringLiteral("no"));
    else
        setProperty(QStringLiteral("sid"), id);
}

void PlaybackEngine::addSubtitleFile(const QString &path)
{
    command({QStringLiteral("sub-add"), path, QStringLiteral("select")});
}

void PlaybackEngine::setSubtitleDelay(double seconds)
{
    setProperty(QStringLiteral("sub-delay"), seconds);
}

// ---------------------------------------------------------------------------
// Screenshot
// ---------------------------------------------------------------------------
bool PlaybackEngine::takeScreenshot(const QString &filePath, const QString &format)
{
    if (!hasMedia())
        return false;

    setProperty(QStringLiteral("screenshot-format"), format);
    // "video" flag = original resolution, no OSD/subtitle overlay burn-in.
    command({QStringLiteral("screenshot-to-file"), filePath,
             QStringLiteral("video")});
    return true;
}
