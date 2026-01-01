#ifndef RETROWAVE_WINDOW_CYCLER_H
#define RETROWAVE_WINDOW_CYCLER_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Initialize window cycler
void window_cycler_init(Display *dpy, Window root, int screen,
                        int screen_width, int screen_height);

// Cleanup window cycler
void window_cycler_cleanup(void);

// Show/hide cycler
void window_cycler_show(void);
void window_cycler_hide(void);

// Navigation
void window_cycler_next(void);
void window_cycler_prev(void);

// Event handling
bool window_cycler_handle_key(XKeyEvent *ev);
void window_cycler_handle_expose(XExposeEvent *ev);

// State queries
bool window_cycler_is_visible(void);
Window window_cycler_get_selected(void);

#endif // RETROWAVE_WINDOW_CYCLER_H
