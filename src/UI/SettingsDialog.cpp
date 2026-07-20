#include "SettingsDialog.h"

#include "Audio/AudioManager.h"
#include "Playback/PlaybackEngine.h"
#include "Settings/Settings.h"
#include "Subtitle/SubtitleManager.h"
#include "TTS/TtsManager.h"
#include "Theme/ThemeManager.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFontComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(PlaybackEngine *engine,
                               SubtitleManager *subtitles,
                               AudioManager *audio,
                               TtsManager *tts,
                               ThemeManager *theme,
                               Settings *settings,
                               QWidget *parent)
    : QDialog(parent)
    , m_engine(engine)
    , m_subtitles(subtitles)
    , m_audio(audio)
    , m_tts(tts)
    , m_theme(theme)
    , m_settings(settings)
{
    setWindowTitle(tr("RePlayer Settings"));
    setMinimumSize(520, 460);

    auto *tabs = new QTabWidget(this);
    tabs->addTab(buildGeneralTab(), tr("General"));
    tabs->addTab(buildSubtitleTab(), tr("Subtitles"));
    tabs->addTab(buildAudioTab(), tr("Audio"));
    if (TtsManager::isAvailable())
        tabs->addTab(buildTtsTab(), tr("Text to Speech"));
    tabs->addTab(buildThemeTab(), tr("Theme"));

    auto *closeButton = new QPushButton(tr("Close"), this);
    closeButton->setObjectName(QStringLiteral("accentButton"));
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(tabs, 1);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->addStretch();
    buttonRow->addWidget(closeButton);
    layout->addLayout(buttonRow);
}

// ---------------------------------------------------------------------------
QWidget *SettingsDialog::buildGeneralTab()
{
    auto *page = new QWidget(this);
    auto *form = new QFormLayout(page);
    form->setContentsMargins(16, 16, 16, 16);

    // Hardware decoding override (auto detection + fallback by default).
    // The list spans every platform; mpv ignores back-ends it cannot use and
    // falls back to software decoding.
    auto *hwdec = new QComboBox(page);
    hwdec->addItem(tr("Automatic (recommended)"), QStringLiteral("auto-safe"));
    hwdec->addItem(tr("D3D11VA (Windows)"), QStringLiteral("d3d11va"));
    hwdec->addItem(tr("DXVA2 (Windows)"), QStringLiteral("dxva2"));
    hwdec->addItem(tr("NVIDIA NVDEC"), QStringLiteral("nvdec"));
    hwdec->addItem(tr("Intel QuickSync"), QStringLiteral("qsv"));
    hwdec->addItem(tr("VideoToolbox (macOS)"), QStringLiteral("videotoolbox"));
    hwdec->addItem(tr("VA-API (Linux)"), QStringLiteral("vaapi"));
    hwdec->addItem(tr("Software decoding"), QStringLiteral("no"));
    const int hwIndex = hwdec->findData(m_settings->hardwareDecoding());
    hwdec->setCurrentIndex(hwIndex >= 0 ? hwIndex : 0);
    connect(hwdec, &QComboBox::activated, this, [this, hwdec](int index) {
        const QString value = hwdec->itemData(index).toString();
        m_settings->setHardwareDecoding(value);
        m_engine->setProperty(QStringLiteral("hwdec"), value);
    });
    form->addRow(tr("Hardware decoding"), hwdec);

    // HDR tone mapping curve.
    auto *tone = new QComboBox(page);
    for (const QString &curve : {QStringLiteral("auto"), QStringLiteral("bt.2390"),
                                 QStringLiteral("hable"), QStringLiteral("mobius"),
                                 QStringLiteral("reinhard"), QStringLiteral("clip")})
        tone->addItem(curve, curve);
    const int toneIndex = tone->findData(m_settings->toneMapping());
    tone->setCurrentIndex(toneIndex >= 0 ? toneIndex : 0);
    tone->setToolTip(tr("How HDR10 / HDR10+ content is mapped onto an SDR display."));
    connect(tone, &QComboBox::activated, this, [this, tone](int index) {
        const QString value = tone->itemData(index).toString();
        m_settings->setToneMapping(value);
        m_engine->setProperty(QStringLiteral("tone-mapping"), value);
    });
    form->addRow(tr("HDR tone mapping"), tone);

    // Screenshot directory
    auto *dirRow = new QWidget(page);
    auto *dirLayout = new QHBoxLayout(dirRow);
    dirLayout->setContentsMargins(0, 0, 0, 0);
    auto *dirEdit = new QLineEdit(m_settings->screenshotDirectory(), dirRow);
    auto *browse = new QPushButton(tr("Browse..."), dirRow);
    dirLayout->addWidget(dirEdit, 1);
    dirLayout->addWidget(browse);
    connect(browse, &QPushButton::clicked, this, [this, dirEdit] {
        const QString dir = QFileDialog::getExistingDirectory(
            this, tr("Screenshot folder"), dirEdit->text());
        if (!dir.isEmpty()) {
            dirEdit->setText(dir);
            m_settings->setScreenshotDirectory(dir);
        }
    });
    connect(dirEdit, &QLineEdit::editingFinished, this, [this, dirEdit] {
        m_settings->setScreenshotDirectory(dirEdit->text());
    });
    form->addRow(tr("Screenshot folder"), dirRow);

    // Screenshot format
    auto *format = new QComboBox(page);
    format->addItems({QStringLiteral("png"), QStringLiteral("jpg")});
    format->setCurrentText(m_settings->screenshotFormat());
    connect(format, &QComboBox::currentTextChanged, this,
            [this](const QString &value) {
                m_settings->setScreenshotFormat(value);
            });
    form->addRow(tr("Screenshot format"), format);

    return page;
}

// ---------------------------------------------------------------------------
QWidget *SettingsDialog::buildSubtitleTab()
{
    auto *page = new QWidget(this);
    auto *form = new QFormLayout(page);
    form->setContentsMargins(16, 16, 16, 16);

    auto *font = new QFontComboBox(page);
    font->setCurrentFont(QFont(m_subtitles->fontFamily()));
    connect(font, &QFontComboBox::currentFontChanged, this,
            [this](const QFont &f) { m_subtitles->setFontFamily(f.family()); });
    form->addRow(tr("Font"), font);

    auto *size = new QSpinBox(page);
    size->setRange(20, 120);
    size->setValue(m_subtitles->fontSize());
    connect(size, &QSpinBox::valueChanged,
            m_subtitles, &SubtitleManager::setFontSize);
    form->addRow(tr("Font size"), size);

    auto *position = new QSlider(Qt::Horizontal, page);
    position->setRange(0, 150);
    position->setValue(m_subtitles->position());
    position->setToolTip(tr("0 = top of the video, 100 = bottom"));
    connect(position, &QSlider::valueChanged,
            m_subtitles, &SubtitleManager::setPosition);
    form->addRow(tr("Vertical position"), position);

    auto *opacity = new QSlider(Qt::Horizontal, page);
    opacity->setRange(0, 100);
    opacity->setValue(m_subtitles->opacity());
    connect(opacity, &QSlider::valueChanged,
            m_subtitles, &SubtitleManager::setOpacity);
    form->addRow(tr("Opacity"), opacity);

    auto *outline = new QDoubleSpinBox(page);
    outline->setRange(0.0, 10.0);
    outline->setSingleStep(0.5);
    outline->setValue(m_subtitles->outlineSize());
    connect(outline, &QDoubleSpinBox::valueChanged,
            m_subtitles, &SubtitleManager::setOutlineSize);
    form->addRow(tr("Outline"), outline);

    auto *shadow = new QDoubleSpinBox(page);
    shadow->setRange(0.0, 10.0);
    shadow->setSingleStep(0.5);
    shadow->setValue(m_subtitles->shadowOffset());
    shadow->setToolTip(tr("0 disables the drop shadow."));
    connect(shadow, &QDoubleSpinBox::valueChanged,
            m_subtitles, &SubtitleManager::setShadowOffset);
    form->addRow(tr("Shadow"), shadow);

    auto *delay = new QDoubleSpinBox(page);
    delay->setRange(-60.0, 60.0);
    delay->setSingleStep(0.1);
    delay->setSuffix(tr(" s"));
    delay->setValue(m_subtitles->delay());
    connect(delay, &QDoubleSpinBox::valueChanged,
            m_subtitles, &SubtitleManager::setDelay);
    connect(m_subtitles, &SubtitleManager::delayChanged, delay,
            [delay](double value) {
                QSignalBlocker blocker(delay);
                delay->setValue(value);
            });
    form->addRow(tr("Delay"), delay);

    return page;
}

// ---------------------------------------------------------------------------
QWidget *SettingsDialog::buildAudioTab()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);

    auto *movieMode = new QCheckBox(tr("Movie Audio Mode"), page);
    movieMode->setChecked(m_audio->movieAudioMode());
    connect(movieMode, &QCheckBox::toggled,
            m_audio, &AudioManager::setMovieAudioMode);
    connect(m_audio, &AudioManager::movieAudioModeChanged,
            movieMode, &QCheckBox::setChecked);
    layout->addWidget(movieMode);

    auto *hint = new QLabel(
        tr("Reduces excessively loud effects while keeping dialogue clear\n"
           "(dynamic range compression + dialogue enhancement + smart "
           "normalization). Shortcut: M"),
        page);
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setWordWrap(true);
    layout->addWidget(hint);
    layout->addStretch();

    return page;
}

// ---------------------------------------------------------------------------
QWidget *SettingsDialog::buildTtsTab()
{
    auto *page = new QWidget(this);
    auto *form = new QFormLayout(page);
    form->setContentsMargins(16, 16, 16, 16);

    auto *enabled = new QCheckBox(tr("Read subtitles aloud"), page);
    enabled->setChecked(m_tts->isEnabled());
    connect(enabled, &QCheckBox::toggled, m_tts, &TtsManager::setEnabled);
    form->addRow(enabled);

    auto *voice = new QComboBox(page);
    voice->addItems(m_tts->availableVoices());
    voice->setCurrentIndex(m_tts->currentVoiceIndex());
    connect(voice, &QComboBox::activated, m_tts, &TtsManager::setVoiceIndex);
    form->addRow(tr("Voice"), voice);

    auto *rate = new QSlider(Qt::Horizontal, page);
    rate->setRange(-100, 100);
    rate->setValue(int(m_tts->rate() * 100));
    connect(rate, &QSlider::valueChanged, this,
            [this](int value) { m_tts->setRate(value / 100.0); });
    form->addRow(tr("Speech speed"), rate);

    auto *volume = new QSlider(Qt::Horizontal, page);
    volume->setRange(0, 100);
    volume->setValue(int(m_tts->volume() * 100));
    connect(volume, &QSlider::valueChanged, this,
            [this](int value) { m_tts->setVolume(value / 100.0); });
    form->addRow(tr("Speech volume"), volume);

    return page;
}

// ---------------------------------------------------------------------------
QWidget *SettingsDialog::buildThemeTab()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);

    layout->addWidget(new QLabel(tr("Accent color (applies instantly):"), page));

    auto *presetRow = new QHBoxLayout;
    const QList<QPair<QString, QString>> presets = {
        {tr("Green"), QStringLiteral("#00FF66")},
        {tr("Blue"), QStringLiteral("#3B82F6")},
        {tr("Purple"), QStringLiteral("#A855F7")},
        {tr("Red"), QStringLiteral("#EF4444")},
        {tr("Yellow"), QStringLiteral("#FACC15")},
    };
    for (const auto &[name, hex] : presets) {
        auto *swatch = new QPushButton(page);
        swatch->setFixedSize(36, 36);
        swatch->setToolTip(name);
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setStyleSheet(
            QStringLiteral("background-color: %1; border-radius: 18px;")
                .arg(hex));
        connect(swatch, &QPushButton::clicked, this,
                [this, hex] { m_theme->setAccent(QColor(hex)); });
        presetRow->addWidget(swatch);
    }
    presetRow->addStretch();
    layout->addLayout(presetRow);

    auto *custom = new QPushButton(tr("Custom color..."), page);
    connect(custom, &QPushButton::clicked, this, [this] {
        const QColor color = QColorDialog::getColor(
            m_theme->accent(), this, tr("Pick accent color"));
        if (color.isValid())
            m_theme->setAccent(color);
    });
    layout->addWidget(custom, 0, Qt::AlignLeft);
    layout->addStretch();

    return page;
}
