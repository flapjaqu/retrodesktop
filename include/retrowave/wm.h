#ifndef RETROWAVE_WM_H
#define RETROWAVE_WM_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include "retrowave/workspace.h"
#include "retrowave/menu.h"
#include "retrowave/panel.h"
#include "retrowave/effects.h"
#include "retrowave/resize.h"
#include "retrowave/theme.h"
#include "retrowave/transitions.h"
#include "retrowave/tray.h"
#include "retrowave/tiling.h"
#include "retrowave/dialogs.h"
#include "retrowave/switcher.h"
#include "retrowave/monitor.h"
#include "retrowave/plugin.h"

// Core window manager structure
typedef struct {
    Display* display;
    int screen;
    Window root;
    Window overlay; // For fullscreen menu
    Window background; // Desktop background window
    bool running;
    int current_workspace;
    int num_workspaces;
    Window* workspaces; // Array of workspace windows
    ResizeContext resize_ctx; // Window resizing context
    WorkspaceManager workspace_manager; // Workspace management
    Panel panel; // Taskbar panel
    FullscreenMenu menu; // Fullscreen menu
    Transition3D transition; // 3D workspace transitions
    bool transitions_enabled; // Whether transitions are enabled
    EffectSystem effects; // Visual effects system
    SystemTray tray; // System tray
    TilingManager tiling; // Tiling window manager
    DialogManager dialog_manager; // System dialog manager
    SwitcherManager switcher_manager; // Application switcher manager
    PluginManager plugin_manager; // Plugin system manager
    MonitorManager monitor_manager; // Multi-monitor support manager
} WindowManager;

// Initialize the window manager
bool wm_init(WindowManager* wm);

// Main event loop
void wm_run(WindowManager* wm);

// Cleanup resources
void wm_cleanup(WindowManager* wm);

// Workspace management
void wm_switch_workspace(WindowManager* wm, int workspace);
void wm_move_window_to_workspace(WindowManager* wm, Window win, int workspace);

// Fullscreen menu
void wm_toggle_menu(WindowManager* wm);
void wm_render_menu(WindowManager* wm);

// Window management
void wm_map_request(WindowManager* wm, XEvent* e);
void wm_configure_request(WindowManager* wm, XEvent* e);
void wm_destroy_notify(WindowManager* wm, XEvent* e);

// Compositing
void wm_redraw(WindowManager* wm);
void wm_apply_effects(Window window, bool active);

// Window resizing
void wm_handle_resize_motion(WindowManager* wm, XEvent* e);
void wm_handle_resize_button_press(WindowManager* wm, XEvent* e);
void wm_handle_resize_button_release(WindowManager* wm, XEvent* e);

// Workspace management
void wm_switch_workspace(WindowManager* wm, int workspace_id);
void wm_add_window_to_workspace(WindowManager* wm, Window win);
void wm_remove_window_from_workspace(WindowManager* wm, Window win);
void wm_move_window_to_workspace(WindowManager* wm, Window win, int target_workspace);

// Panel management
void wm_init_panel(WindowManager* wm);
void wm_update_panel(WindowManager* wm);
void wm_handle_panel_events(WindowManager* wm, XEvent* e);

// Menu management
void wm_init_menu(WindowManager* wm);
void wm_toggle_menu(WindowManager* wm);
void wm_handle_menu_events(WindowManager* wm, XEvent* e);

// Transition management
void wm_init_transitions(WindowManager* wm);
void wm_start_workspace_transition(WindowManager* wm, int from_workspace, int to_workspace, TransitionType type);
void wm_update_transitions(WindowManager* wm);
void wm_set_transitions_enabled(WindowManager* wm, bool enabled);

// Tiling management
void wm_init_tiling(WindowManager* wm);
void wm_handle_tiling_events(WindowManager* wm, XEvent* e);
void wm_add_window_to_tiling(WindowManager* wm, Window win);
void wm_remove_window_from_tiling(WindowManager* wm, Window win);

// Window cycling and focus management
void wm_cycle_windows(WindowManager* wm, bool forward);
Window wm_get_focused_window(WindowManager* wm);
void wm_set_focus(WindowManager* wm, Window window);

// Application launching
void wm_launch_terminal(WindowManager* wm);
void wm_toggle_desktop(WindowManager* wm);

// Desktop background and theming
void wm_set_desktop_background(WindowManager* wm);
void wm_change_theme(WindowManager* wm, Theme* theme);
void wm_redraw_all_windows(WindowManager* wm);
void wm_decorate_window(WindowManager* wm, Window window);

// Dialog management
void wm_init_dialogs(WindowManager* wm);
void wm_handle_dialog_events(WindowManager* wm, XEvent* e);
DialogResult wm_show_message_dialog(WindowManager* wm, MessageType type, const char* title, const char* message);
DialogResult wm_show_file_dialog(WindowManager* wm, const char* title, const char* default_path);
DialogResult wm_show_color_dialog(WindowManager* wm, const char* title, unsigned long default_color);
DialogResult wm_show_input_dialog(WindowManager* wm, const char* title, const char* message, const char* default_text);

// Switcher management
void wm_init_switcher(WindowManager* wm);
bool wm_handle_switcher_events(WindowManager* wm, XEvent* e);
void wm_toggle_switcher(WindowManager* wm);
bool wm_is_switcher_active(WindowManager* wm);

// Plugin management
void wm_init_plugins(WindowManager* wm);
void wm_cleanup_plugins(WindowManager* wm);
void wm_update_plugins(WindowManager* wm, double delta_time);
void wm_render_plugins(WindowManager* wm);
void wm_broadcast_plugin_event(WindowManager* wm, PluginEventType type, Window window, void* data, size_t data_size);

// Monitor management
void wm_init_monitors(WindowManager* wm);
void wm_cleanup_monitors(WindowManager* wm);
bool wm_handle_monitor_events(WindowManager* wm, XEvent* e);
Monitor* wm_get_primary_monitor(WindowManager* wm);
Monitor* wm_get_monitor_at(WindowManager* wm, int x, int y);
int wm_get_monitor_count(WindowManager* wm);

#endif // RETROWAVE_WM_H
