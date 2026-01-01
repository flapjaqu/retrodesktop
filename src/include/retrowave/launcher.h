#ifndef RETROWAVE_LAUNCHER_H
#define RETROWAVE_LAUNCHER_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Application entry structure
typedef struct {
    char *name;           // Display name
    char *exec;           // Command to execute
    char *icon_name;      // Icon name for the application
    char *comment;        // Optional description
    char *categories;     // Semicolon-separated categories
} AppEntry;

// Launcher menu structure
typedef struct {
    Display *display;     // X11 display
    Window window;        // Launcher window
    Window parent;        // Parent window (panel)
    
    // Geometry
    int x, y;             // Position
    int width, height;    // Size
    bool visible;         // Is menu visible?
    
    // Applications
    AppEntry *apps;       // Array of applications
    int num_apps;         // Number of applications
    int selected;         // Currently selected app (-1 for none)
    int scroll_offset;    // For scrolling through apps
    
    // Visuals
    unsigned long bg_color;     // Background color
    unsigned long fg_color;     // Text color
    unsigned long hover_color;  // Hover highlight color
    unsigned long border_color; // Border color
    
    // Callbacks
    void (*on_app_selected)(const char *exec, void *data);
    void *user_data;
} LauncherMenu;

// Launcher menu functions
LauncherMenu* launcher_menu_create(Display *dpy, Window parent, int x, int y, int width, int height);
void launcher_menu_destroy(LauncherMenu *menu);
void launcher_menu_show(LauncherMenu *menu);
void launcher_menu_hide(LauncherMenu *menu);
void launcher_menu_set_position(LauncherMenu *menu, int x, int y);
void launcher_menu_set_size(LauncherMenu *menu, int width, int height);
void launcher_menu_set_colors(LauncherMenu *menu, 
                             unsigned long bg, 
                             unsigned long fg, 
                             unsigned long hover, 
                             unsigned long border);
void launcher_menu_set_apps(LauncherMenu *menu, const AppEntry *apps, int count);
void launcher_menu_set_app_selected_callback(LauncherMenu *menu, 
                                           void (*callback)(const char *exec, void *data),
                                           void *user_data);

// Desktop file parsing
int launcher_parse_desktop_files(const char *dir_path, AppEntry **apps);
void launcher_free_apps(AppEntry *apps, int count);

// Event handling
void launcher_menu_handle_event(LauncherMenu *menu, XEvent *event);

#endif // RETROWAVE_LAUNCHER_H
