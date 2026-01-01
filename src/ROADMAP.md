# KRAD ELITE: RetroDesktop Futurist Roadmap (Engine Track)

**Vision**  
Interactive, neon-forward desktop where every surface responds: tactile chrome, animated panels, shader-graded backdrops, and pluggable experiences (tiles, macros, palettes).

---
## Current Baseline
- X11 core: WM loop, workspaces (8), panel, tray, launcher basics, plugins, compositing hooks, multi-monitor.
- Visuals: retro theme, gray desk, orange status marker, WS 1/8 indicator.
- Input: keyboard/mouse events, basic shortcuts.

---
## Phase Tracks (Engine & UX)

### Phase 4: Panel & Menu System (next up)
- [ ] Replace orange box with **status tile** (CPU/temp/clock) + hover quick toggles
- [ ] Application launcher menu (“Now”, Super+Space) with favorites + recent
- [ ] System tray area polish; consistent icon sizing + hover states
- [ ] Clock + indicators with subtle glow
- [ ] Quick access controls + corner hot-zones

### Phase 5: Compositor & Effects
- [ ] Basic compositor integration (feature-flagged)
- [ ] Transparency/blur layers with GPU fallback path
- [ ] Smooth transitions, spring easing on move/resize
- [ ] Retro effects: scanlines, CRT curve vignette, film grain toggle
- [ ] Performance guardrails and low-power mode

### Phase 6: Advanced Features
- [ ] Window tiling & snap previews (magnetism, grid hints)
- [ ] Keyboard shortcuts system with rebinding
- [ ] Config management (INI/JSON) with live reload
- [ ] Plugin system extensions: tiles, palette providers, macro lanes
- [ ] Multi-monitor per-scene layouts

---
## Technical Milestones

### Q1 2025: Foundation
- Harden Phase 1–3 core; CI/CD green; test suite coverage.
- Ship feature flags for compositor/effects.

### Q2 2025: User Interface
- Land Phase 4 (panel/menu/tiles) with interactive chrome states.
- Themes/assets pass; add parallax/gradient background toggle.

### Q3 2025: User Experience
- Begin Phase 5 compositor; ship snap previews and spring easing.
- Perf tuning: FPS/latency overlay; fallback paths verified.

### Q4 2025: Polish & Release
- Complete Phase 5 effects; deliver Phase 6 (tiling, rebinding, plugins, multi-monitor scenes).
- Docs, packaging, and 1.0.

---
## Dependencies & Technologies
- **Core**: X11, C
- **Graphics**: Cairo, Pango, OpenGL (effects behind flags)
- **Build**: CMake
- **Testing**: Custom test framework
- **Documentation**: Markdown

---
## Contributing Guidelines
- Follow existing code style; small, focused PRs.
- Add tests for new features; include a short demo/GIF for UI.
- Gate visual effects/gestures behind feature flags; provide fallbacks.
- Preserve retro aesthetic; prefer light, tasteful motion by default.

---
## Future Vision (Krad Elite)
- Wayland path (compat layer) and cross-platform display backends.
- Mobile companion as remote launcher/touchpad (encrypted channel).
- Cloud sync for settings/themes; community theme & shader packs.
- Signed plugin marketplace; permissions model for tiles/macros.
- Retro gaming “mode”: latency-aware, dim lights, pin widgets.
