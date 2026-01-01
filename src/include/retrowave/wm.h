#ifndef RETROWAVE_WM_H
#define RETROWAVE_WM_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include "retrowave/panel.h"
#include "retrowave/menu.h"
#include "retrowave/theme.h"
#include "retrowave/icons.h"
#include "retrowave/tray.h"
#include "retrowave/tiling.h"
#include "retrowave/animations.h"
#include "retrowave/effects.h"
#include "retrowave/dialogs.h"
#include "retrowave/switcher.h"
#include "retrowave/plugins.h"

// Maximum number of windows and workspaces
#define MAX_WINDOWS 256
#define MAX_WORKSPACES 8

// Window frame structure
typedef struct {
    Window window;
    Window frame;
    Window titlebar;
    Window buttons[3]; // minimize, maximize, close
    int x, y;
    int width, height;
    bool decorated;
    bool focused;
} WindowFrame;

// WindowManager structure
typedef struct {
    Display *display;
    int screen;
    Window root;
    
    // Screen dimensions
    int screen_width;
    int screen_height;
    
    // Panel, menu, and launcher
    Panel panel;                    // Main panel instance
    bool panel_visible;             // Is the panel currently visible?
    bool panel_auto_hide;           // Should the panel auto-hide?
    FullscreenMenu menu;
    Launcher *launcher;             // Application launcher
    
    // Window management
    WindowFrame *windows[MAX_WINDOWS];
    int num_windows;
    WindowFrame *drag_window;
    int drag_start_x, drag_start_y;
    bool running;
    
    // Workspace management
    Window *workspaces;
    int num_workspaces;
    int current_workspace;
    
    // Window tracking
    WindowFrame *window_frames;
    int num_window_frames;
    int max_window_frames;
    
    // Focus management
    Window focused_window;
    
    // Theme and effects
    Theme *current_theme;
    Effects effects;
    bool transitions_enabled;
    
    // System tray
    SystemTray tray;
    
    // Tiling manager
    TilingManager tiling;
    
    // Dialog manager
    DialogManager dialogs;
    
    // Switcher manager
    SwitcherManager switcher;
    
    // Plugin manager
    PluginManager plugins;
    
    // Background window
    Window background;
    
    // Animation and transition state
    AnimationManager animations;
    Transition transition;
    
    // Event handling
    bool running;
    
} WindowManager;

// Core window manager functions
bool wm_init(WindowManager *wm);
void wm_run(WindowManager *wm);
void wm_cleanup(WindowManager *wm);

// Event handling
void wm_handle_events(WindowManager *wm);
void wm_map_request(WindowManager *wm, XEvent *e);
void wm_configure_request(WindowManager *wm, XEvent *e);
void wm_destroy_notify(WindowManager *wm, XEvent *e);
void wm_redraw(WindowManager *wm);

// Window management
void wm_decorate_window(WindowManager *wm, Window win);
void wm_redraw_all_windows(WindowManager *wm);
void wm_set_focus(WindowManager *wm, Window window);
Window wm_get_focused_window(WindowManager *wm);
void wm_cycle_windows(WindowManager *wm, bool forward);

// Workspace management
void wm_switch_workspace(WindowManager *wm, int workspace_id);
void wm_add_window_to_workspace(WindowManager *wm, Window win);
void wm_remove_window_from_workspace(WindowManager *wm, Window win);
void wm_move_window_to_workspace(WindowManager *wm, Window win, int target_workspace);

// Panel management
void wm_init_panel(WindowManager *wm);
void wm_update_panel(WindowManager *wm);
void wm_handle_panel_events(WindowManager *wm, XEvent *e);
void wm_cleanup_panel(WindowManager *wm);
void wm_show_panel(WindowManager *wm);
void wm_hide_panel(WindowManager *wm);
void wm_toggle_panel(WindowManager *wm);
void wm_update_panel_windows(WindowManager *wm);
void wm_update_task_title(WindowManager *wm, Window window);
void wm_update_focused_window(WindowManager *wm, Window old_win, Window new_win);

// Menu management
void wm_init_menu(WindowManager *wm);
void wm_toggle_menu(WindowManager *wm);
void wm_handle_menu_events(WindowManager *wm, XEvent *e);
void wm_render_menu(WindowManager *wm);

// Launcher management
bool wm_init_launcher(WindowManager *wm);
void wm_cleanup_launcher(WindowManager *wm);
void wm_show_launcher(WindowManager *wm);
void wm_hide_launcher(WindowManager *wm);
void wm_toggle_launcher(WindowManager *wm);
void wm_handle_launcher_events(WindowManager *wm, XEvent *e);
void wm_update_launcher(WindowManager *wm);
void wm_refresh_launcher(WindowManager *wm);

// Utility functions
void wm_launch_terminal(WindowManager *wm);
void wm_toggle_desktop(WindowManager *wm);
void wm_set_desktop_background(WindowManager *wm);
void wm_change_theme(WindowManager *wm, Theme *theme);

// Tiling management
void wm_init_tiling(WindowManager *wm);
void wm_handle_tiling_events(WindowManager *wm, XEvent *e);
void wm_add_window_to_tiling(WindowManager *wm, Window win);
void wm_remove_window_from_tiling(WindowManager *wm, Window win);

// Dialog management
void wm_init_dialogs(WindowManager *wm);
void wm_handle_dialog_events(WindowManager *wm, XEvent *e);
DialogResult wm_show_message_dialog(WindowManager *wm, MessageType type, const char *title, const char *message);
DialogResult wm_show_file_dialog(WindowManager *wm, const char *title, const char *default_path);
DialogResult wm_show_color_dialog(WindowManager *wm, const char *title, unsigned long default_color);
DialogResult wm_show_input_dialog(WindowManager *wm, const char *title, const char *message, const char *default_text);

// Switcher management
void wm_init_switcher(WindowManager *wm);
bool wm_handle_switcher_events(WindowManager *wm, XEvent *e);
void wm_toggle_switcher(WindowManager *wm);
bool wm_is_switcher_active(WindowManager *wm);

// Plugin management
void wm_init_plugins(WindowManager *wm);
void wm_cleanup_plugins(WindowManager *wm);
void wm_update_plugins(WindowManager *wm, double delta_time);
void wm_render_plugins(WindowManager *wm);
void wm_broadcast_plugin_event(WindowManager *wm, PluginEventType type, Window window, void *data, size_t data_size);

// Transition management
void wm_init_transitions(WindowManager *wm);
void wm_start_workspace_transition(WindowManager *wm, int from_workspace, int to_workspace, TransitionType type);
void wm_update_transitions(WindowManager *wm);
void wm_set_transitions_enabled(WindowManager *wm, bool enabled);

// Window management functions
void wm_focus_window(WindowManager *wm, WindowFrame *frame);
void wm_run(WindowManager *wm);

#endif // RETROWAVE_WM_H
