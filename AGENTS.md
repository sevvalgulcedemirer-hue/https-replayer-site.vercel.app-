# RePlayer — Agent Instructions (Antigravity / Gemini / Claude Code)

> This file is the single source of truth for any AI coding agent working on
> this repository. Read it fully before touching code. `docs/PRD.md` contains
> the complete product requirements; `references/player_ui.png` is the UI
> reference (dark #050505 background, #00FF66 accent, bottom control bar,
> right-hand playlist sidebar).

## What this project is

RePlayer is a **production-grade native media player** (C++20 / Qt 6 / libmpv)
designed to compete with PotPlayer, MPC-HC and VLC with a cleaner, modern UX
(Apple TV × Netflix × Windows 11 design language).

Windows is the primary and reference platform. macOS and Linux build from the
same sources; only window chrome, file associations and packaging differ.

**This is not a prototype. No mocks, no placeholders, no demos.** Every change
must be production-ready and the project must always compile.

## Tech stack (mandatory)

| Layer | Technology |
|---|---|
| Language | C++20 (RAII, smart pointers, no global mutable state) |
| UI | Qt 6 Widgets (+ OpenGLWidgets, Svg, optional TextToSpeech) |
| Playback | libmpv (FFmpeg statically included in libmpv-2.dll) |
| Build | CMake ≥ 3.21 |
| Installer | Inno Setup 6 (`installer/RePlayer.iss` → `RePlayerSetup.exe`) |

**Forbidden:** Electron, WebView/Chromium wrappers, any web-based desktop tech.

## Repository map

```
CMakeLists.txt              Root build; cmake/FindLibmpv.cmake locates libmpv
CMakePresets.json           windows-msvc / macos / linux presets
src/main.cpp                Entry point (C locale + OpenGL 3.3 core surface)
src/Core/Application.*      Composition root — all services wired here via DI
src/Playback/PlaybackEngine.*  mpv_handle wrapper; events marshalled to GUI thread
src/Playback/VideoWidget.*  QOpenGLWidget + mpv render API (render_gl.h)
src/Playlist/PlaylistManager.* QAbstractListModel; folder auto-scan + watcher
src/Subtitle/SubtitleManager.* SRT/ASS/SSA/VTT settings (size/pos/opacity/delay)
src/Audio/AudioManager.*    Volume 0–125%, Movie Audio Mode (acompressor+dynaudnorm)
src/TTS/TtsManager.*        Reads mpv "sub-text" aloud via QTextToSpeech
src/Settings/Settings.*     Injectable QSettings wrapper (INI, per-user)
src/Theme/ThemeManager.*    Generates app-wide QSS; instant accent switching
src/Platform/NativeWindow.* Per-platform window chrome, drag and resize
src/UI/MainWindow.*         Borderless window; fullscreen auto-hide controls
src/UI/{ControlBar,SeekBar,TitleBar,Sidebar,SettingsDialog}.*
src/WindowsIntegration/FileAssociations.*  HKCU runtime registration
resources/                  resources.qrc, SVG icons, replayer.ico, app.rc
installer/RePlayer.iss      Inno Setup script (file assoc, shortcuts, uninstall)
tests/                      Qt Test suite (PlaylistManager, Settings)
.github/workflows/release.yml  Tagged build -> Windows installer + macOS dmg
docs/PRD.md                 Full product requirements — treat as the spec
```

## Build & verify loop (run after every meaningful change)

Full per-platform prerequisites are in `README.md`. The short version:

```powershell
# Windows (primary)
cmake --preset windows-msvc
cmake --build --preset windows-release
build\Release\RePlayer.exe          # smoke test: open an mkv/mp4
iscc /DBuildDir=..\build\Release installer\RePlayer.iss   # -> RePlayerSetup.exe
```

```bash
# macOS / Linux
cmake --preset macos        # or: --preset linux
cmake --build --preset macos-release

# Tests (headless, no libmpv required)
cmake -S . -B build -DREPLAYER_BUILD_TESTS=ON && cmake --build build
ctest --test-dir build --output-on-failure
```

**Rule: never leave a compile or linker error unresolved.** If a build fails,
fix it before implementing anything else. If you are working on a machine
without the toolchain, say so plainly rather than claiming a verified build.

## Agent behaviour rules

1. Work autonomously. Do not stop after planning, architecture or folder
   creation — continue straight into implementation.
2. When a feature is complete: **build → fix errors → verify → continue**.
3. Follow the priority order for every decision:
   Stability > Performance > Media Compatibility > UX > Design > Scalability.
4. Keep the modular architecture. New features get their own module folder
   under `src/`; wiring happens only in `Core/Application.cpp`.
5. All mpv interaction goes through `PlaybackEngine` — never create a second
   `mpv_handle` and never call mpv from outside the GUI thread.
6. UI stays minimal and content-focused. Analyze `references/player_ui.png`
   before any UI change. Theme values come from `ThemeManager`, never
   hard-code colors in widgets.
7. Persist every user-facing preference through `Settings`.
8. Keep platform differences behind `src/Platform/` or an `#ifdef` inside a
   single file. Never fork a widget per platform, and never regress the
   Windows behaviour to make another platform work.

## Current implementation status

Implemented:
- libmpv playback core + OpenGL rendering, hwdec auto-safe (D3D11VA/DXVA2/
  NVDEC/QSV/VideoToolbox/VA-API with automatic fallback), HDR tone mapping
  with a user-selectable curve
- Play/pause/stop/seek (exact), frame step fwd/back, chapters, speed 0.1–10x
  with pitch correction, presets in UI
- Folder auto-playlist (natural sort, filesystem watcher, auto-advance,
  double-click play), collapsible animated sidebar
- Subtitles: auto-load (fuzzy), drag&drop, external load, delay, font/size/
  position/opacity/outline
- TTS of subtitle lines (enable, voice, rate, volume); compiled out and
  hidden from Settings when Qt TextToSpeech is unavailable
- Audio: volume 0–125%, mute, one-click Movie Audio Mode
- Screenshots: PNG/JPG, source resolution, no OSD (mpv `screenshot-to-file`)
- Theme system: #050505/#0D0D0D/#FFFFFF + instant accent switching (presets +
  custom picker), full QSS generation with a cross-platform font stack
- Borderless rounded window on all platforms: WM_NCHITTEST drag/resize on
  Windows (keeps Aero Snap), Qt system move/resize elsewhere; fullscreen
  auto-hide controls + cursor, keyboard shortcuts per PRD
- Windows integration: runtime HKCU associations + Inno Setup installer with
  associations, shortcuts, uninstall
- Sidebar with four tabs: Playlist, Audio tracks, Subtitle tracks (with an
  explicit Off entry), and Library (recent files + pinned favorites)
- Media library: recent files, pin/unpin favorites, per-file resume position
- Manual playlist editing: add files/folder, remove, reorder. Once the user
  edits by hand the folder watcher stops re-sorting and only appends newly
  appeared files, so manual order and removals survive a rescan
  (`PlaylistManager::isUserModified()`)
- Controls fade in and out instead of cutting (QGraphicsOpacityEffect)
- Reference-matched control bar: transport centred, menu + screenshot on the
  left, subtitles/volume/fullscreen on the right, elapsed and total flanking
  the seek bar. Speed, Movie Audio Mode, frame stepping, stop and Settings
  moved behind the menu button so the bar stays sparse
- Previous/next file as circular arrows floating over the video edges,
  vertically centred; hidden when there is nowhere to go, and they fade with
  the rest of the chrome in fullscreen
- Title bar carries only a back chevron (opens the Library) and the window
  buttons; the file name goes to the window title instead
- Subtitle drop shadow alongside the outline control
- Qt Test suite for PlaylistManager natural sort/navigation and Settings
  defaults, persistence and recent-file capping

## Remaining roadmap (pick up from here)

- [ ] Thumbnail seek preview on the seek bar
- [ ] HDR passthrough validation on real HDR displays
- [ ] Taskbar thumbnail buttons + progress (ITaskbarList3)
- [ ] Linux packaging: `.desktop` file + AppImage
- [ ] Info.plist document types so macOS offers RePlayer in "Open With"
- [ ] Verify `.github/workflows/release.yml` on a real tag push - it has never
      been executed, so treat the first run as a debugging session
- [ ] Release optimization pass (LTO, startup profiling < 2 s target)

## Definition of done for any task

- Compiles cleanly (`/W4` on MSVC, `-Wall -Wextra` elsewhere, no new warnings)
- No mocks/TODO stubs in shipped code paths
- Preference changes persist across restarts
- UI matches the theme spec and reference image
- Tests still pass (`ctest`) and new logic that can be tested headlessly is
- `CLAUDE.md` / this file updated if architecture or commands changed
