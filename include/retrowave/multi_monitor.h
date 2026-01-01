#ifndef RETROWAVE_MULTI_MONITOR_H
#define RETROWAVE_MULTI_MONITOR_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Initialize multi-monitor support
bool multi_monitor_init(Display *dpy, Window root, int screen);

// Cleanup multi-monitor support
void multi_monitor_cleanup(void);

// Handle XRandR events
bool multi_monitor_handle_event(XEvent *ev);

// Monitor queries
int multi_monitor_count(void);
bool multi_monitor_get_info(int index, int *x, int *y, int *width, int *height);
const char* multi_monitor_get_name(int index);
int multi_monitor_get_primary(void);
int multi_monitor_at_point(int x, int y);
int multi_monitor_for_window(Window win);

// Workarea (accounting for panels)
void multi_monitor_get_workarea(int index, int *x, int *y, int *width, int *height);
void multi_monitor_get_total_size(int *width, int *height);

// Window operations
void multi_monitor_move_window_to(Window win, int monitor_index);
void multi_monitor_maximize_on_current(Window win);
void multi_monitor_snap_to_edge(Window win, int edge);

// Debug
void multi_monitor_print_info(void);

#endif // RETROWAVE_MULTI_MONITOR_H
