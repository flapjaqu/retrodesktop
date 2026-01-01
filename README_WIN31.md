# Win3.1 Style Window Manager

A modern window manager with authentic Windows 3.1 aesthetics, featuring smooth animations and contemporary window management features.

## Features

### Visual Style
- **Authentic Win3.1 Colors**: Classic teal desktop, navy blue title bars, gray 3D beveled controls
- **3D Bevel Effects**: Raised/sunken borders on all UI elements
- **Gradient Title Bars**: Smooth color transitions like classic Windows
- **System Font Styling**: Clean, readable text rendering
- **8 Classic Color Schemes**: Including Hot Dog Stand, Bordeaux, Ocean, and more!

### Modern Window Management
- **Fluent Animations**: Smooth, modern animations for all window operations
- **Window Snapping**: Drag to edges/corners for half/quarter screen layouts
  - Left/Right edges: Half screen
  - Corners: Quarter screen
  - Top edge: Maximize
- **3-Mode Window Sizing**: Double-click title bar cycles through:
  1. Original size (when window first opened)
  2. Custom size (user-resized)
  3. Maximized (full screen)

### Multi-Workspace Support
- **4 Workspaces** by default (expandable to 8)
- **MATE Desktop Compatible**: Full EWMH compliance
- **Animated Transitions**: Smooth slide animations between workspaces
- **Workspace Indicator**: Visual panel showing current workspace

### Window Cycling
- **Alt+Tab Switcher**: Win3.1 styled window picker
- **Visual Previews**: Mini window representations
- **Keyboard Navigation**: Arrow keys and Tab to navigate

### Desktop Icons
- **Classic Icon Style**: Win3.1 styled desktop icons
- **Drag and Drop**: Move icons freely on desktop
- **Grid Snapping**: Icons align to grid when dropped
- **Double-click Launch**: Open applications with double-click

### Context Menus
- **Right-click Desktop**: Access desktop options
- **Right-click Icons**: Icon-specific actions
- **Win3.1 Styling**: 3D beveled menu appearance

### Configuration
- **INI-style Config File**: `~/.config/win31wm/win31wm.ini`
- **Persistent Settings**: Theme, workspace count, animations, etc.
- **Hot-reload Themes**: Change themes without restart

## Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| `Alt+Tab` | Open window cycler |
| `F1-F8` | Switch to workspace 1-8 |
| `Ctrl+Alt+Left/Right` | Previous/Next workspace |
| `Super+Left` | Snap window to left half |
| `Super+Right` | Snap window to right half |
| `Super+Up` | Maximize window |
| `Super+Down` | Restore/unsnap window |
| `Ctrl+D` | Show desktop (minimize all) |
| `Ctrl+T` | Cycle to next theme |
| `Ctrl+Shift+T` | Cycle to previous theme |
| `Ctrl+Return` | Launch terminal |
| `Ctrl+Alt+Escape` | Quit window manager |

## Mouse Actions

| Action | Result |
|--------|--------|
| Drag title bar | Move window |
| Drag window edges | Resize window |
| Double-click title bar | Cycle window size mode |
| Drag to screen edge | Show snap preview |
| Release at edge | Snap window |
| Click workspace button | Switch workspace |
| Right-click desktop | Show context menu |
| Double-click icon | Launch application |

## Available Themes

1. **Windows 3.1 Classic** - The original teal and navy
2. **Hot Dog Stand** - Infamous red and yellow high contrast
3. **Bordeaux** - Elegant burgundy and purple
4. **Ocean** - Calming blue tones
5. **Monochrome** - Black and white simplicity
6. **Emerald City** - Green forest theme
7. **Plasma Power Saver** - Neon CRT style
8. **Windows 95 Preview** - Forward-looking silver

## Building

### Dependencies
```bash
# Ubuntu/Debian
sudo apt install build-essential libx11-dev libxrandr-dev

# Fedora
sudo dnf install gcc libX11-devel libXrandr-devel

# Arch
sudo pacman -S base-devel libx11 libxrandr
```

### Compile
```bash
./build_win31.sh
```

## Running

### In a Nested X Session (Recommended for Testing)
```bash
./demo_win31.sh
```

This launches the WM in Xephyr with demo applications.

### As Your Main Window Manager
Add to your `.xinitrc`:
```bash
exec /path/to/win31_wm
```

Or select "Win3.1 WM" from your display manager's session menu after installing the desktop entry.

## Architecture

```
src/core/
├── win31_wm.c           # Main window manager
├── win31_theme.c        # Win3.1 color palette and styling
├── win31_decorations.c  # Window frame rendering
├── fluent_animations.c  # Smooth animation system
├── snap.c               # Window snapping logic
├── mate_workspace.c     # EWMH workspace management
└── window_cycler.c      # Alt+Tab window switcher

include/retrowave/
├── win31_theme.h
├── win31_decorations.h
├── fluent_animations.h
├── snap.h
├── mate_workspace.h
└── window_cycler.h
```

## License

Part of the RetroDesktop project.
