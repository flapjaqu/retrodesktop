#ifndef RETROWAVE_PANEL_H
#define RETROWAVE_PANEL_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include <time.h>

// Task structure for the taskbar
typedef struct {
    Window window;          // The actual window
    char *title;            // Window title
    int x;                  // X position in the panel
    int width;              // Width of the task button
    bool active;            // Is this the active window?
    bool minimized;         // Is this window minimized?
} PanelTask;

// Panel position
typedef enum {
    PANEL_POSITION_TOP,
    PANEL_POSITION_BOTTOM,
    PANEL_POSITION_LEFT,
    PANEL_POSITION_RIGHT
} PanelPosition;

// Panel configuration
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

// Main panel structure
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

// Window callback functions (implemented in window_callbacks.c)
void wm_on_window_map(WindowManager *wm, Window window);
void wm_on_window_unmap(WindowManager *wm, Window window);
void wm_on_window_title_change(WindowManager *wm, Window window);
void wm_on_focus_change(WindowManager *wm, Window old_win, Window new_win);
void wm_on_configure_notify(WindowManager *wm, XConfigureEvent *ev);
void wm_on_window_minimize(WindowManager *wm, Window window);
void wm_on_window_restore(WindowManager *wm, Window window);

// Function declarations

/**
 * Initialize the panel
 * @param panel Pointer to the Panel structure to initialize
 * @param dpy X11 display connection
 * @param root Root window
 * @param screen X11 screen number
 * @param width Width of the panel
 */
void panel_init(Panel *panel, Display *dpy, Window root, int screen, int width);

/**
 * Add a task to the panel
 * @param panel Panel structure
 * @param window Window to add
 * @param title Window title
 */
void panel_add_task(Panel *panel, Window window, const char *title);

/**
 * Remove a task from the panel
 * @param panel Panel structure
 * @param window Window to remove
 */
void panel_remove_task(Panel *panel, Window window);

/**
 * Update a task's title
 * @param panel Panel structure
 * @param window Window to update
 * @param title New window title
 */
void panel_update_task(Panel *panel, Window window, const char *title);

/**
 * Set a task as active/inactive
 * @param panel Panel structure
 * @param window Window to update
 * @param active Whether the window is active
 */
void panel_set_task_active(Panel *panel, Window window, bool active);

/**
 * Render the panel
 * @param panel Panel structure
 */
void panel_render(Panel *panel);

/**
 * Handle X11 events
 * @param panel Panel structure
 * @param ev X11 event
 */
void panel_handle_event(Panel *panel, XEvent *ev);

/**
 * Clean up panel resources
 * @param panel Panel structure
 */
void panel_cleanup(Panel *panel);

/**
 * Set the task click callback
 * @param panel Panel structure
 * @param callback Callback function
 * @param userdata User data to pass to the callback
 */
void panel_set_task_click_callback(Panel *panel, 
                                  void (*callback)(Window, void*), 
                                  void *userdata);

/**
 * Check if the panel is running
 * @param panel Panel structure
 * @return true if running, false otherwise
 */
bool panel_is_running(const Panel *panel);

/**
 * Show the panel
 * @param panel Panel structure
 */
void panel_show(Panel *panel);

/**
 * Hide the panel
 * @param panel Panel structure
 */
void panel_hide(Panel *panel);

/**
 * Toggle panel visibility
 * @param panel Panel structure
 */
void panel_toggle_visibility(Panel *panel);

#endif // RETROWAVE_PANEL_H
