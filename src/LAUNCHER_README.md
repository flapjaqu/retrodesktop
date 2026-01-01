# RetroFusion Application Launcher

## Overview

The RetroFusion Application Launcher is a comprehensive application launcher that provides fast access to installed applications through an intuitive, retro-styled interface. It supports desktop file parsing, search functionality, categorization, and smooth animations.

## Features

### Core Functionality
- **Desktop File Support**: Full compliance with freedesktop.org .desktop specification
- **Application Database**: Efficient indexing of all installed applications
- **Real-time Search**: Instant search as you type with fuzzy matching
- **Category Browsing**: Applications organized by standard categories
- **Favorites System**: Quick access to frequently used applications
- **Recent Applications**: Track and show recently launched apps

### User Interface
- **Retro Styling**: Consistent with RetroFusion aesthetic
- **Smooth Animations**: Fade in/out transitions
- **Keyboard Navigation**: Full keyboard support
- **Mouse Support**: Click to launch applications
- **Search Bar**: Integrated search with instant results
- **Category Sidebar**: Quick category switching

### Performance
- **Fast Startup**: Optimized database loading
- **Efficient Search**: Indexed search for instant results
- **Low Memory**: Minimal memory footprint
- **Responsive UI**: Smooth 60 FPS animations

## Architecture

### Components

#### Desktop Parser (`launcher/desktop.c`)
- Parses .desktop files from standard locations
- Handles localization and multiple languages
- Extracts metadata (name, icon, categories, etc.)
- Validates and filters invalid entries

#### Launcher Core (`launcher/launcher.c`)
- Main launcher implementation
- UI rendering and event handling
- Search functionality
- Animation system

#### Launcher Manager (`core/launcher_manager.c`)
- Integration with window manager
- Event routing
- Callback handling
- State management

### Data Flow

```
Desktop Files → Parser → Database → Launcher UI → User → Launch
     ↓              ↓          ↓           ↓         ↓
  .desktop → DesktopEntry → Array → Render → Event → Execute
```

## Usage

### Basic Usage

1. **Show Launcher**: Press `Alt+F1` or call `wm_toggle_launcher()`
2. **Navigate**: Use arrow keys or mouse to select applications
3. **Search**: Type to instantly search applications
4. **Launch**: Press Enter or double-click to launch
5. **Hide**: Press Esc or click outside launcher

### Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| Alt+F1 | Toggle launcher |
| ↑/↓ | Navigate items |
| Enter | Launch selected |
| Esc | Hide launcher |
| Type | Search applications |
| Backspace | Delete search character |

### Mouse Controls

| Action | Result |
|---------|---------|
| Click | Select item |
| Double-click | Launch application |
| Hover | Highlight item |

## Configuration

### Launcher Configuration Structure

```c
typedef struct {
    int width;                   // Launcher window width
    int height;                  // Launcher window height
    int item_height;              // Height of each item
    int icon_size;               // Icon size
    int padding;                 // Padding around items
    int max_items;               // Maximum items to show
    bool show_categories;         // Show category sidebar
    bool show_search;             // Show search bar
    bool show_favorites;         // Show favorites section
    bool show_recent;             // Show recent applications
    bool enable_animations;       // Enable UI animations
    char font_name[64];          // Font name for text
    unsigned long bg_color;       // Background color
    unsigned long fg_color;       // Text color
    unsigned long sel_color;      // Selection color
    unsigned long cat_color;      // Category color
} LauncherConfig;
```

### Default Configuration

- **Size**: 600x400 pixels
- **Item Height**: 40 pixels
- **Icon Size**: 32x32 pixels
- **Font**: Sans-serif
- **Colors**: Dark theme with blue selection
- **Animations**: Enabled

## API Reference

### Initialization

```c
// Initialize launcher
bool launcher_init(Launcher *launcher, Display *display, int screen, Window root);

// Clean up launcher
void launcher_cleanup(Launcher *launcher);
```

### Visibility Control

```c
// Show launcher
bool launcher_show(Launcher *launcher);

// Hide launcher
void launcher_hide(Launcher *launcher);

// Toggle visibility
void launcher_toggle(Launcher *launcher);
```

### Event Handling

```c
// Handle X11 events
void launcher_handle_event(Launcher *launcher, XEvent *event);

// Update launcher state
void launcher_update(Launcher *launcher);
```

### Search and Navigation

```c
// Perform search
void launcher_search(Launcher *launcher, const char *query);

// Navigate items
void launcher_select_next(Launcher *launcher);
void launcher_select_previous(Launcher *launcher);

// Launch application
bool launcher_launch_selected(Launcher *launcher);
bool launcher_launch_app(Launcher *launcher, DesktopEntry *app);
```

### Callbacks

```c
// Set callbacks
void launcher_set_callbacks(Launcher *launcher,
                         void (*on_app_launch)(DesktopEntry *app, void *userdata),
                         void (*on_close)(void *userdata),
                         void *userdata);
```

## Desktop File Support

### Supported Locations

- `/usr/share/applications`
- `/usr/local/share/applications`
- `~/.local/share/applications`
- `/var/lib/snapd/desktop/applications`

### Supported Keys

- **Required**: `Type`, `Name`, `Exec`
- **Optional**: `GenericName`, `Comment`, `Icon`, `Categories`, `Keywords`
- **Control**: `NoDisplay`, `Hidden`, `Terminal`, `StartupNotify`

### Categories

Standard categories supported:
- Audio & Video
- Audio
- Video
- Development
- Education
- Games
- Graphics
- Network
- Office
- Science
- Settings
- System
- Utilities

## Integration with Window Manager

### Initialization

```c
// In wm_init()
if (!wm_init_launcher(wm)) {
    fprintf(stderr, "Failed to initialize launcher\n");
}
```

### Event Handling

```c
// In main event loop
if (wm->launcher) {
    wm_handle_launcher_events(wm, &ev);
}
```

### Updates

```c
// In main loop
wm_update_launcher(wm);
```

### Cleanup

```c
// In wm_cleanup()
wm_cleanup_launcher(wm);
```

## Testing

### Build Test

```bash
./build_launcher_test.sh
```

### Run Test

```bash
./build/tests/launcher_test
```

### Test Features

- Application loading
- Search functionality
- Category browsing
- Keyboard navigation
- Mouse interaction
- Animation performance

## Performance Considerations

### Database Loading
- Lazy loading of desktop files
- Caching of parsed entries
- Incremental updates

### Search Performance
- Pre-built search index
- Fuzzy matching algorithm
- Result limiting

### Rendering
- Double buffering
- Dirty region updates
- Frame rate limiting

## Future Enhancements

### Planned Features
- [ ] Application icons loading
- [ ] Drag and drop support
- [ ] Custom categories
- [ ] Application usage statistics
- [ ] Command history
- [ ] Plugin system for extensions

### Performance Improvements
- [ ] Background database updates
- [ ] Search result caching
- [ ] GPU-accelerated rendering
- [ ] Lazy icon loading

### UI Enhancements
- [ ] Theme support
- [ ] Customizable layout
- [ ] Multiple view modes
- [ ] Touch screen support

## Troubleshooting

### Common Issues

1. **Applications not showing**
   - Check .desktop file locations
   - Verify file permissions
   - Check for syntax errors in .desktop files

2. **Search not working**
   - Ensure database is loaded
   - Check search query encoding
   - Verify category assignments

3. **Performance issues**
   - Reduce number of applications
   - Disable animations
   - Check memory usage

### Debug Mode

Enable debug output by defining DEBUG_LAUNCHER:
```bash
gcc -DDEBUG_LAUNCHER ...
```

## Contributing

When contributing to the launcher:

1. Follow existing code style
2. Add tests for new features
3. Update documentation
4. Ensure .desktop file compliance
5. Test with various applications

## License

This launcher system is part of the RetroFusion Desktop Environment and follows the same license terms.
