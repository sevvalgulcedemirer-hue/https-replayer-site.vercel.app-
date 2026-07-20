# RePlayer — Claude Code Instructions

Read AGENTS.md — it is the canonical agent instruction file for this
repository (architecture map, build/verify loop, coding rules, roadmap).
docs/PRD.md contains the full product requirements.

Hard rules:
- C++20 / Qt 6 / libmpv / CMake / Inno Setup. No Electron, no WebView.
- Production-ready only: no mocks, demos or placeholder implementations.
- The project must always compile. Build and fix errors after every change.
- Windows is the reference platform; macOS and Linux share the same sources.
  Platform differences live in `src/Platform/` — never fork a widget per OS.
- Priority order: Stability > Performance > Compatibility > UX > Design > Scalability.
- If the toolchain is unavailable on the current machine, say the build was
  not verified. Never report an unrun build as passing.
