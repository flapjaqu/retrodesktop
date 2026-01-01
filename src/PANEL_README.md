# RetroFusion Panel System

## Overview

The RetroFusion Panel System is a comprehensive taskbar and desktop panel implementation for the RetroFusion window manager. It provides a modern, configurable interface for managing windows, workspaces, and system information.

## Features

### Core Functionality
- **Task Management**: Display and manage application windows
- **Window Icons**: Show application icons in the taskbar
- **Active Window Highlighting**: Visual indication of the focused window
- **Minimized State Support**: Visual feedback for minimized windows
- **Window Grouping**: Group similar applications together

### Configuration Options
- **Position**: Top, bottom, left, or right screen edge
- **Height**: Configurable panel height
- **Auto-hide**: Automatic hiding with configurable delays
- **Colors**: Customizable color scheme
- **Icons**: Toggle window icons on/off
- **Clock**: Show/hide system clock
- **Workspaces**: Workspace switcher integration
- **System Tray**: System tray area support
- **Window List**: Window list button

### Interactive Features
- **Window Preview**: Hover preview of windows
- **Close Buttons**: Quick close buttons for tasks
- **Animations**: Smooth show/hide animations
- **Hover Effects**: Visual feedback on hover

## Architecture

The panel system is organized into several modules:

### Core Modules

#### `panel_core.c`
Main panel functionality including:
- Panel initialization and cleanup
- Event handling (expose, button press, motion, enter/leave)
- Rendering and display updates
- Auto-hide logic

#### `panel_config.c`
Configuration management:
- Default configuration initialization
- Theme application
- Configuration loading/saving
- Geometry updates based on position
- Auto-hide toggle functionality

#### `panel_tasks.c`
Task management:
- Adding/removing tasks
- Task title updates
- Active/minimized state management
- Task geometry calculation
- Task rendering
- Click handling

#### `panel_utils.c`
Utility functions:
- Panel visibility control (show/hide/toggle)
- Task updates
- Active window setting

### Integration Modules

#### `panel_manager.c`
Window manager integration:
- Panel initialization within WM context
- Panel updates and event handling
- Window list synchronization
- Task title and focus updates

#### `window_callbacks.c`
Window event callbacks:
- Window map/unmap events
- Title change notifications
- Focus change handling
- Configuration updates
- Minimize/restore operations

## Data Structures

### Panel Structure
```c
typedef struct {
    Display *display;       // X11 display connection
    Window window;          // Panel window
    int screen;             // X11 screen
    int x, y;               // Panel position
    int width, height;      // Panel dimensions
    bool running;           // Is panel running?
    bool visible;           // Is panel currently visible?
    
    // Configuration
    PanelConfig config;     // Panel configuration
    
    // Taskbar
    PanelTask *tasks;       // Array of tasks
    int num_tasks;          // Number of tasks
    int max_tasks;          // Maximum number of tasks
    
    // Clock
    char time_str[64];      // Current time string
    time_t last_time;       // Last time the clock was updated
    
    // Appearance
    unsigned long bg_color;         // Background color
    unsigned long fg_color;         // Foreground/text color
    unsigned long active_color;     // Active item color
    unsigned long hover_color;      // Hover state color
    unsigned long border_color;     // Border color
    
    // Window preview
    Window preview_window;   // Window for showing previews
    bool show_preview;      // Whether to show window preview
    int preview_width;      // Width of preview window
    int preview_height;     // Height of preview window
    
    // Animation
    int target_y;           // Target Y position for animation
    int current_y;          // Current Y position for animation
    bool animating;         // Whether panel is currently animating
    
    // Callbacks
    void (*on_task_click)(Window window, void *userdata);
    void (*on_task_middle_click)(Window window, void *userdata);
    void (*on_task_right_click)(Window window, void *userdata);
    void (*on_task_close_click)(Window window, void *userdata);
    void *userdata;
} Panel;
```

### Panel Configuration
```c
typedef struct {
    int height;             // Panel height in pixels
    int icon_size;          // Size of icons in pixels
    int padding;            // Padding around elements
    int spacing;            // Spacing between elements
    bool auto_hide;         // Auto-hide the panel when not in use
    int hide_delay;         // Delay before hiding (ms)
    int show_delay;         // Delay before showing (ms)
    PanelPosition position; // Panel position on screen
    bool show_window_icons; // Show window icons in taskbar
    bool show_clock;        // Show the clock
    bool show_workspaces;   // Show workspace switcher
    bool show_system_tray;  // Show system tray
    bool show_window_list;  // Show window list button
} PanelConfig;
```

## Usage

### Initialization
```c
// Initialize panel
Panel panel;
if (!panel_init(&panel, display, screen, root, screen_width, screen_height)) {
    fprintf(stderr, "Failed to initialize panel\n");
    return false;
}

// Set up callbacks
panel.on_task_click = on_task_click_callback;
panel.userdata = wm;
```

### Configuration
```c
// Configure panel
panel.config.auto_hide = true;
panel.config.position = PANEL_POSITION_TOP;
panel.config.height = 36;
panel_update_geometry(&panel, screen_width, screen_height);
```

### Event Handling
```c
// Handle events in main loop
while (running) {
    XNextEvent(display, &ev);
    
    // Check if event is for panel
    if (panel.running && ev.xany.window == panel.window) {
        panel_handle_event(&panel, &ev);
    }
    
    // Update panel state
    panel_update(&panel);
}
```

### Task Management
```c
// Add a task
panel_add_task(&panel, window, "Application Title");

// Update task title
panel_update_task_title(&panel, window, "New Title");

// Set active window
panel_set_task_active(&panel, window, true);

// Remove task
panel_remove_task(&panel, window);
```

### Cleanup
```c
// Clean up when done
panel_cleanup(&panel);
```

## Building

The panel system is built as part of the RetroFusion window manager. Ensure all source files are included in CMakeLists.txt:

```cmake
add_executable(retrowave_wm
    # ... other sources ...
    panel/panel_core.c
    panel/panel_config.c
    panel/panel_tasks.c
    panel/panel_utils.c
    # ... other sources ...
)
```

## Testing

A comprehensive test suite is provided in `tests/panel_tests.c`. Run tests with:

```bash
make test
```

For memory leak detection:
```bash
make test-mem
```

## Future Enhancements

### Planned Features
- Drag and drop task reordering
- Multi-monitor support
- Plugin system for panel applets
- Custom themes and styling
- Internationalization support
- Accessibility features

### Performance Optimizations
- Double buffering for smoother rendering
- Efficient redraw optimization
- Memory pool for task allocation
- Lazy loading of window icons

## Troubleshooting

### Common Issues

1. **Panel not showing**
   - Check X11 display connection
   - Verify window creation succeeded
   - Ensure panel is mapped and raised

2. **Tasks not updating**
   - Verify window callbacks are registered
   - Check event mask includes PropertyChangeMask
   - Ensure panel_update() is called regularly

3. **Performance issues**
   - Reduce update frequency
   - Optimize redraw regions
   - Check for memory leaks

### Debug Mode

Enable debug output by defining DEBUG_PANEL during compilation:
```bash
gcc -DDEBUG_PANEL ...
```

## Contributing

When contributing to the panel system:

1. Follow the existing code style
2. Add tests for new features
3. Update documentation
4. Ensure backward compatibility
5. Test on multiple configurations

## License

This panel system is part of the RetroFusion Desktop Environment and follows the same license terms.
