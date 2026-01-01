#ifndef RETROWAVE_MATE_WORKSPACE_H
#define RETROWAVE_MATE_WORKSPACE_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Initialize workspace manager (MATE compatible)
bool mate_workspace_init(Display *dpy, Window root, int screen,
                         int num_workspaces, int screen_width, int screen_height);

// Cleanup workspace manager
void mate_workspace_cleanup(void);

// Window management
void mate_workspace_add_window(Window win, int workspace_id);
void mate_workspace_remove_window(Window win);
void mate_workspace_move_window(Window win, int target_workspace);

// Workspace switching
void mate_workspace_switch(int workspace_id, bool animate);
void mate_workspace_next(bool animate);
void mate_workspace_prev(bool animate);

// Queries
int mate_workspace_get_current(void);
int mate_workspace_get_count(void);
const char* mate_workspace_get_name(int workspace_id);
void mate_workspace_set_name(int workspace_id, const char *name);
int mate_workspace_get_windows(int workspace_id, Window *windows, int max_windows);
int mate_workspace_get_for_window(Window win);

// EWMH support
void mate_workspace_update_client_list(void);
bool mate_workspace_handle_client_message(XClientMessageEvent *ev);

// Show desktop toggle
void mate_workspace_toggle_show_desktop(void);
bool mate_workspace_is_showing_desktop(void);

#endif // RETROWAVE_MATE_WORKSPACE_H
