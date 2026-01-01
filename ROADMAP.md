# KRAD ELITE: RetroDesktop Futurist Roadmap

**Vision**  
An interactive, synthwave-inspired desktop with tactile motion, neon geometry, and playful utility. Every surface responds, every action animates, and every module is pluggable.

---
## Current State (baseline)
- Window manager core, panel, tray, workspaces (8), plugins, compositing, multi-monitor
- Basic launcher, dialogs, switcher, tiling, effects, theming, Win3.1 mode
- What you see now: gray scalar desk, orange status marker, WS 1/8 in panel

---
## Immediate UX Upgrades (ship within 2 sprints)
1) **Interactive chrome**
   - Hover glows + press ripples on titlebars/buttons
   - Window drag magnetism to grid/snap zones with spring easing
2) **Panel & widgets**
   - Replace orange box with status tile showing CPU/temp/clock; hover reveals quick toggles
   - Add “Now” launcher button (Super+Space) with type-to-run and favorites row
3) **Ambient feel**
   - Dynamic neon gradient wallpaper that shifts with time/workspace
   - Subtle parallax dots in the background; toggle in tray
4) **Input & cues**
   - Corner hot-zones (top-left: launcher, top-right: switcher, bottom-left: desktop toggle, bottom-right: quick settings)
   - Elastic window resize cursors; edge snap previews
5) **Sound & haptics-lite**
   - Optional click/chord cues for open/close/focus; minimal, toggleable

---
## Krad Elite Milestones

### 3.0.0 “Pulse”
- **Reactive surfaces**: GPU-friendly shaders for panel/menu blur, light sweeps on focus
- **Command Palette** (Super+P): actions, settings, themes, scripts
- **Live tiles**: panel tiles for weather, system stats, music; plugin API hooks
- **Session recall**: persist/restore layouts per workspace

### 3.1.0 “Flux”
- **Touch/pen mode**: larger hit targets, gesture nav (3-finger swipe for workspaces)
- **Window choreography**: stack/tilt/workspace transitions with depth + motion blur
- **Quick actions shelf**: drag any window to shelf; recall with a chord
- **Per-monitor scenes**: unique theme+wallpaper+panel layout per display

### 3.2.0 “Neon Forge”
- **Theme foundry**: JSON+shader packs; live preview; community packs loader
- **Macro lanes**: record UI macros, bind to hotkeys/gestures; export as plugins
- **App surfaces**: mini-widgets for common apps (term, player, notes) embedded in panel/overlay
- **Security & trust**: signed plugins, sandboxing options, permission prompts

### 3.3.0 “Omni”
- **AI-assisted layout**: suggest tiling/grids based on active apps
- **Context modes**: Work/Play/Stream presets that re-theme, rebind hotkeys, load plugin sets
- **Cross-device**: optional remote control (phone as touchpad/launcher), encrypted
- **Perf guardian**: live FPS/latency monitor, auto-throttle effects under load

---
## Execution Tracks & Owners (suggested)
- **UX/Visual**: interactive chrome, gradients, parallax, sound cues
- **Core WM**: gestures, snap previews, session recall, perf guardian
- **Plugins/Platform**: live tiles, macro lanes, app surfaces, signing
- **DX/Tools**: theme foundry, command palette, telemetry opt-in (privacy-first)

---
## Next 2 Sprints (actionable)
- Replace orange box with system status tile + hover menu.
- Add launcher hotkey (Super+Space) and command palette stub (Super+P).
- Implement hover/press states on titlebars and panel buttons.
- Add parallax background layer with low-GPU mode toggle.
- Snap preview overlays + spring easing on drag/resize.
- Wire “Now” launcher favorites + recent list (in-memory).

---
## Tech Notes
- Keep Xephyr test path: `Xephyr :1 -screen 1280x800 & DISPLAY=:1 ./win31_wm`
- Add shaders/effects behind feature flags; degrade gracefully without GPU.
- Plugin API: expose tiles, macros, command palette providers; require manifest + optional signature.

---
## Keyboard & Gestures (planned)
| Shortcut / Gesture | Action |
|--------------------|--------|
| Super+Space        | “Now” launcher |
| Super+P            | Command palette |
| Alt+Tab            | Window cycler |
| F1–F8 / Ctrl+Alt+Arrow | Workspace switch |
| Super+Arrow        | Snap window |
| Ctrl+T             | Cycle theme |
| Ctrl+D             | Show desktop |
| Top-left hot zone  | Open launcher |
| Top-right hot zone | Switcher |
| Bottom-left hot zone | Toggle desktop |
| Bottom-right hot zone | Quick settings |

---
## Contribution Guidelines
- Small, focused PRs; include a demo GIF for UI changes.
- Add a feature flag for any new visual effect or gesture.
- Provide fallbacks when GPU/compositor is unavailable.
- Security: plugins must declare permissions; prefer sandboxing.

## License
[Specify your license here]
