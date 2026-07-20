#pragma once

#include <QDialog>

class PlaybackEngine;
class SubtitleManager;
class AudioManager;
class TtsManager;
class ThemeManager;
class Settings;

/**
 * Tabbed settings dialog:
 *   General  - hardware decoding, HDR tone mapping, screenshot folder/format
 *   Subtitle - font, size, position, opacity, outline, delay
 *   Audio    - movie audio mode
 *   TTS      - enable, voice, rate, volume (hidden when Qt TextToSpeech
 *              was not available at build time)
 *   Theme    - accent color presets + custom picker (applies instantly)
 */
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    SettingsDialog(PlaybackEngine *engine,
                   SubtitleManager *subtitles,
                   AudioManager *audio,
                   TtsManager *tts,
                   ThemeManager *theme,
                   Settings *settings,
                   QWidget *parent = nullptr);

private:
    QWidget *buildGeneralTab();
    QWidget *buildSubtitleTab();
    QWidget *buildAudioTab();
    QWidget *buildTtsTab();
    QWidget *buildThemeTab();

    PlaybackEngine *m_engine = nullptr;
    SubtitleManager *m_subtitles = nullptr;
    AudioManager *m_audio = nullptr;
    TtsManager *m_tts = nullptr;
    ThemeManager *m_theme = nullptr;
    Settings *m_settings = nullptr;
};
