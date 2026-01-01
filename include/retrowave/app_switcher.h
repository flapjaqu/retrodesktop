#ifndef RETROWAVE_APP_SWITCHER_H
#define RETROWAVE_APP_SWITCHER_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Initialize app switcher
void app_switcher_init(Display *dpy, Window root, int screen, int width, int height);

// Cleanup app switcher
void app_switcher_cleanup(void);

// Show/hide switcher
void app_switcher_show(void);
void app_switcher_hide(void);

// Navigation
void app_switcher_next(void);
void app_switcher_prev(void);
void app_switcher_next_window(void);

// Event handling
bool app_switcher_handle_key(XKeyEvent *ev);
void app_switcher_handle_expose(XExposeEvent *ev);

// State queries
bool app_switcher_is_visible(void);
Window app_switcher_get_selected(void);

#endif // RETROWAVE_APP_SWITCHER_H
