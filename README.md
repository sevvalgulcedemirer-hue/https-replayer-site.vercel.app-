# RePlayer

Modern, production-grade media player. Combines PotPlayer's power, VLC's
compatibility, Apple TV's simplicity and the Windows 11 design language.

**Stack:** C++20 · Qt 6 · libmpv (FFmpeg) · CMake · Inno Setup. Fully native —
no Electron, no WebView.

Windows is the primary platform; macOS and Linux build from the same sources.

## Features

- libmpv playback: MKV, MP4, AVI, MOV, WEBM, FLV, TS, M2TS, WMV, MPG/MPEG and
  every other FFmpeg format; MP3/AAC/FLAC/WAV/OGG/OPUS/DTS/AC3 audio
- Hardware acceleration with automatic detection and software fallback
  (`hwdec=auto-safe`): D3D11VA, DXVA2, NVDEC, QuickSync, AMF, VideoToolbox,
  VA-API — overridable in Settings
- 1080p to 8K, HDR10/HDR10+ tone mapping with a selectable curve
- Frame-by-frame stepping, exact seeking (`hr-seek`), chapter navigation
- Playback speed 0.1x–10x (presets plus custom values, pitch corrected)
- **Automatic folder playlist** (PotPlayer style): opening a file scans its
  folder, builds a naturally sorted playlist, watches the folder for changes,
  auto-advances at end of file, plays on double click; animated collapsible
  sidebar
- Subtitles: SRT/ASS/SSA/VTT, fuzzy auto-loading, drag & drop, delay,
  font/size/position/opacity/outline
- **Subtitle TTS**: reads subtitles aloud (voice, rate, volume)
- Screenshots: PNG/JPG at source resolution, no UI overlay (`S`)
- Audio: 0–125% volume with boost, one-click **Movie Audio Mode** (dynamic
  range compression + dialogue enhancement + smart normalization)
- Theme: `#050505` background, `#0D0D0D` panels, `#00FF66` default accent —
  green/blue/purple/red/yellow presets plus a custom picker, applied instantly
- Collapsible sidebar with four tabs: playlist, audio tracks, subtitle tracks
  and a library of recent files with pinnable favorites
- Playlist editing: add files or a whole folder, remove entries (Delete key or
  right-click), reorder up/down — manual changes survive folder auto-refresh
- Resumes each file where you left off
- Borderless window with rounded corners; controls fade out in fullscreen
- Minimal control bar: transport centred, next/previous as arrows on the video
  edges, secondary actions behind a menu button
- Windows integration: file associations, Open With, Start menu, desktop
  shortcut, `RePlayerSetup.exe` via Inno Setup

## Keyboard shortcuts

| Key | Action |
|---|---|
| Space | Play / pause |
| ← / → | Seek 5s back / forward |
| ↑ / ↓ | Volume ±5 |
| N / P | Next / previous file |
| , / . | Frame step back / forward |
| S | Screenshot |
| F | Fullscreen |
| M | Movie Audio Mode |
| L | Sidebar |
| Menu button | Speed, Movie Audio Mode, frame step, stop, settings |
| PgUp / PgDn | Previous / next chapter |
| Ctrl+O | Open file |
| Esc | Leave fullscreen |

## Building

You need **CMake ≥ 3.21**, a **C++20 compiler**, **Qt 6.4+** (Widgets,
OpenGLWidgets, Svg, and optionally TextToSpeech) and **libmpv** development
headers. FFmpeg ships inside libmpv — no separate FFmpeg install is needed.

> Qt's TextToSpeech module is optional. If it is missing, the build succeeds
> and the subtitle-TTS feature is compiled out along with its settings tab.

### Windows (x64)

1. Visual Studio 2022 with the Desktop C++ workload
2. Qt 6.5+ MSVC x64, e.g. `C:\Qt\6.7.2\msvc2022_64`
3. libmpv dev package from
   [mpv-winbuild](https://github.com/shinchiro/mpv-winbuild-cmake/releases)
   (`mpv-dev-x86_64-*.7z`) extracted to `C:\libs\mpv`, so that
   `C:\libs\mpv\include\mpv\client.h` exists
4. Generate the MSVC import library once, from a VS Developer Command Prompt:
   ```
   cd C:\libs\mpv
   lib /def:libmpv-2.def /machine:x64 /out:mpv.lib
   ```

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-release
```

`windeployqt` and the `libmpv-2.dll` copy run automatically as post-build
steps, so `build\Release\RePlayer.exe` is directly runnable.

### macOS

```bash
brew install cmake ninja qt mpv
cmake --preset macos
cmake --build --preset macos-release
open build/RePlayer.app
```

If CMake cannot find Qt, point it at the Homebrew prefix explicitly:
`-DCMAKE_PREFIX_PATH="$(brew --prefix qt)"`.

### Linux

```bash
# Debian / Ubuntu
sudo apt install cmake ninja-build build-essential \
     qt6-base-dev qt6-svg-dev libqt6opengl6-dev \
     qt6-speech-dev libmpv-dev

cmake --preset linux
cmake --build --preset linux-release
./build/RePlayer
```

### Tests

```bash
cmake -S . -B build -DREPLAYER_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The suite covers `PlaylistManager` natural sorting / navigation and `Settings`
defaults and persistence. It is headless and does not need libmpv.

### Windows installer

```powershell
cd installer
iscc /DBuildDir=..\build\Release RePlayer.iss
```

Output: `installer\output\RePlayerSetup.exe` — bundles dependencies, registers
file associations, creates shortcuts and supports uninstall.

## Releases

Pushing a version tag builds both packages and publishes them as a GitHub
Release, which is the page people download from:

```bash
git tag v1.0.0
git push origin v1.0.0
```

`.github/workflows/release.yml` builds `RePlayerSetup.exe` on windows-latest
and `RePlayer-macos.dmg` on macos-latest, runs the test suite, and attaches
both to the release. Neither package is code-signed, so first-run OS warnings
are expected.

## Architecture

```
Application (composition root, dependency injection)
├── PlaybackEngine   single mpv_handle; events marshalled to the GUI thread
│   └── VideoWidget  QOpenGLWidget + mpv render API
├── PlaylistManager  QAbstractListModel + QFileSystemWatcher
├── SubtitleManager / AudioManager / TtsManager / ThemeManager / Settings
├── NativeWindow     per-platform window chrome, drag and resize
└── MainWindow       TitleBar + VideoWidget + Sidebar + ControlBar
```

Rules: RAII, smart pointers, no global mutable state, and all mpv access goes
through `PlaybackEngine`.

## Working with AI agents

This repository is set up for AI coding agents (Antigravity, Claude Code,
Gemini):

- **`AGENTS.md`** — agent instructions, architecture map, build/verify loop and
  the remaining roadmap.
- **`docs/PRD.md`** — the full product specification.
- **`references/player_ui.png`** — the target interface.

A good first prompt:

> "Read AGENTS.md and docs/PRD.md, then set up the build, compile the project
> and continue with the remaining roadmap items in AGENTS.md."

## License

libmpv and FFmpeg components are covered by their own licenses (LGPL/GPL).
Verify license compliance before distributing binaries.
