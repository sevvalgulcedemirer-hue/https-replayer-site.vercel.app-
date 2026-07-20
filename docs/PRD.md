# RePlayer Product Requirements Document

Version: 1.0

## Product Name

RePlayer

## Vision

Create the most modern media player by combining:

- PotPlayer power
- VLC compatibility
- Apple TV simplicity
- Windows 11 design language

RePlayer should feel like a premium commercial application rather than an
open-source utility.

## Core Principles

Priority order — every decision follows it:

1. Stability
2. Performance
3. Media Compatibility
4. User Experience
5. Design
6. Scalability

## Target Users

Primary: movie enthusiasts, anime viewers, TV series viewers, power users,
content creators.

Secondary: general desktop users, casual video consumers.

## Value Proposition

Current media players are usually powerful but outdated, or modern but
limited. RePlayer combines both. Users should not need another player.

## Supported Platforms

Launch platform: Windows 10 / Windows 11, x64.

Secondary platforms: macOS 12+ (Apple Silicon and Intel) and Linux. These
share the entire codebase; only window chrome, file associations and
packaging differ. See `src/Platform/NativeWindow.*`.

## Core Playback Requirements

RePlayer must support all formats available through FFmpeg.

Video: MKV, MP4, AVI, MOV, WEBM, FLV, TS, M2TS, WMV, MPG, MPEG, OGV, ASF.

Audio: MP3, AAC, FLAC, WAV, OGG, OPUS, DTS, AC3.

Playback must be reliable even for very large files.

## Video Features

Required: play, pause, stop, seek, next, previous.

Advanced: frame step forward, frame step backward, accurate seeking, chapter
navigation.

Resolutions: 1080p, 1440p, 4K, 8K.

## Hardware Acceleration

Support DXVA2, D3D11VA, NVIDIA NVDEC, Intel QuickSync, AMD AMF, and on the
secondary platforms VideoToolbox (macOS) and VA-API (Linux).

Requirements: automatic detection, automatic fallback to software decoding,
user override in Settings.

## HDR Support

Required: HDR10, HDR10+, SDR tone mapping. The player adapts to display
capabilities automatically; the tone-mapping curve is user-selectable.

## Playback Speed

Range 0.1x - 10x. Presets: 0.25x, 0.5x, 0.75x, 1x, 1.25x, 1.5x, 2x, 3x, 4x,
5x, 10x. Custom values allowed. Audio pitch correction supported.

## Playlist System

When a media file is opened:

1. Detect current folder
2. Scan supported files
3. Create playlist automatically
4. Display playlist sidebar

Features: next file, previous file, double click play, auto refresh,
keyboard navigation. Ordering is natural ("Episode 2" before "Episode 10").
Playlist should behave similarly to PotPlayer.

## Media Library

Store recently opened files, watch history and favorites. Users can pin items
and reopen recent files.

## Subtitle System

Formats: SRT, ASS, SSA, VTT.

Features: auto detection, auto loading, drag and drop, delay adjustment, font
selection, font size, opacity, position adjustment, outline, shadow.

## Subtitle TTS

Allow subtitle text to be read aloud: enable/disable, voice selection, speech
speed, speech volume.

## Screenshot System

Formats: PNG, JPG. Original source resolution, no UI overlays, lossless
capture, hotkey support.

## Audio Features

Volume range 0% - 125%, audio boost 0% - 125%.

Movie Audio Mode improves dialogue clarity while reducing excessively loud
effects: dynamic range compression, dialogue enhancement, smart
normalization. Single-click activation.

## Audio Tracks

Multiple audio tracks, audio language switching, audio track information.

## Theme System

Default theme — background `#050505`, panels `#0D0D0D`, text `#FFFFFF`,
accent `#00FF66`.

Customizable: accent color, button color, highlight color. Presets: green,
blue, purple, red, yellow, custom RGB. Changes apply instantly.

## UI Design

References: Apple TV, Netflix, PotPlayer, Windows 11.

Goals: minimal, modern, fast, content-focused. Avoid visual clutter,
excessive menus and unnecessary panels.

## Main Window

Borderless, rounded corners, native feel. Controls auto-hide with smooth fade
animations.

## Sidebar

Collapsible sidebar containing playlist, audio tracks and subtitle tracks.
Must open and close instantly.

## Keyboard Shortcuts

| Key | Action |
|---|---|
| Space | Play / Pause |
| Left / Right | Seek back / forward |
| Up / Down | Volume up / down |
| N / P | Next / previous file |
| , / . | Frame step back / forward |
| S | Screenshot |
| F | Fullscreen |
| M | Movie Audio Mode |
| L | Playlist sidebar |
| PgUp / PgDn | Previous / next chapter |
| Ctrl+O | Open file |
| Esc | Leave fullscreen |

## File Associations

MKV, MP4, AVI, MOV, WEBM, FLV. User can make RePlayer the default player.

## Windows Integration

Open With, Start Menu, desktop shortcut, taskbar integration.

## Installer

Generate `RePlayerSetup.exe`: single installer, installs dependencies,
registers file associations, creates shortcuts, supports uninstall.

## Performance Targets

Startup under 2 seconds. Smooth 4K playback on modern hardware. Memory usage
as low as possible. Near-instant seeking.

## Release Criteria

Release-ready when there are no critical crashes and playback, subtitles,
playlist, installer, hardware acceleration, audio enhancement and OS
integration all work correctly.

## Long-Term Roadmap

Online subtitle search, plugin system, streaming support, YouTube URL
playback, cloud sync, AI subtitle translation, AI scene detection, media
server integration.
