#ifndef RETROWAVE_ICONS_H
#define RETROWAVE_ICONS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Window types
typedef enum {
    WINDOW_TYPE_NORMAL = 0,
    WINDOW_TYPE_DIALOG,
    WINDOW_TYPE_UTILITY,
    WINDOW_TYPE_DESKTOP,
    WINDOW_TYPE_DOCK,
    WINDOW_TYPE_MENU,
    WINDOW_TYPE_TOOLBAR,
    WINDOW_TYPE_SPLASH,
    WINDOW_TYPE_NOTIFICATION,
    WINDOW_TYPE_UNKNOWN
} WindowType;

// Initialize icons system
void icons_init(Display *display);

// Get window type from properties
WindowType get_window_type(Display *display, Window window);

// Draw a simple icon for the window type
void draw_window_type_icon(Display *display, Window window, Drawable drawable, GC gc, 
                           int x, int y, int size, unsigned long fg_color, unsigned long bg_color);

// Get window type as string
const char* get_window_type_string(WindowType type);

// Clear icon cache for a window
void clear_icon_cache(Window window);

// Clear all icon cache
void clear_all_icon_cache(void);

#endif // RETROWAVE_ICONS_H
