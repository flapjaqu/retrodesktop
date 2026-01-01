# RetroDesktop Development Roadmap

## 🎯 Project Vision
Create a lightweight, customizable retro-style desktop environment with a focus on performance and nostalgia.

## 📅 Version 1.0.0 (MVP) ✅
- [x] **Core Window Management**
  - [x] Basic window creation and manipulation
  - [x] Window stacking and focus management
  - [x] Window decorations and controls
  - [x] Basic window resizing and moving

- [x] **Desktop Environment**
  - [x] Desktop background and theming
  - [x] Basic panel/launcher
  - [x] System tray integration
  - [x] Virtual workspaces

- [x] **Input Handling**
  - [x] Keyboard input
  - [x] Mouse input and cursor themes
  - [x] Basic keyboard shortcuts

- [x] **Application Support**
  - [x] Basic application launcher
  - [x] Window menu and controls
  - [x] Basic system dialogs (message boxes, input dialogs)

## 🚀 Future Versions

### 1.1.0 - Enhanced Features ✅
- [x] Window stacking and focus management
- [x] Window animations and effects (fluent animations)
- [x] Customizable hotkeys
- [x] Basic compositing support
- [x] Improved theming system (8 Win3.1 color schemes)

### 1.2.0 - Productivity ✅
- [x] Window tiling and snapping (corner/edge snapping)
- [x] Workspace management (MATE compatible)
- [x] Application switcher (grouped by app class)
- [x] Notification system
- [x] Desktop icons with drag-and-drop
- [x] Context menus

### 2.0.0 - Advanced Features ✅
- [x] Plugin system (dynamic .so loading)
- [x] Advanced compositing
- [x] Multi-monitor support (XRandR)
- [ ] Touch screen support

### 2.1.0 - Win3.1 Special Edition ✅
- [x] Authentic Windows 3.1 color palette
- [x] 3D bevel effects on all controls
- [x] Gradient title bars
- [x] 3-mode window sizing (original/custom/maximized)
- [x] INI-style configuration file
- [x] 8 classic color schemes (Hot Dog Stand, Bordeaux, etc.)

## 🔧 Development Setup
1. Build the Win3.1 WM: `./build_win31.sh`
2. Run demo in Xephyr: `./demo_win31.sh`
3. Or run directly: `Xephyr :1 -screen 1280x800 & DISPLAY=:1 ./win31_wm`

## 🎹 Keyboard Shortcuts
| Shortcut | Action |
|----------|--------|
| Alt+Tab | Window cycler |
| F1-F8 | Switch workspace |
| Ctrl+Alt+Arrow | Switch workspace |
| Super+Arrow | Snap window |
| Ctrl+T | Cycle theme |
| Ctrl+D | Show desktop |
| Ctrl+Return | Launch terminal |

## 🤝 Contributing
Contributions are welcome! Please refer to the CONTRIBUTING.md for guidelines.

## 📝 License
[Specify your license here]
