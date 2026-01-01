#ifndef RETROWAVE_WIN31_THEME_H
#define RETROWAVE_WIN31_THEME_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include "retrowave/theme.h"

// Windows 3.1 Authentic Color Palette
#define WIN31_WHITE          0xFFFFFF
#define WIN31_LIGHT_GRAY     0xC0C0C0
#define WIN31_DARK_GRAY      0x808080
#define WIN31_BLACK          0x000000
#define WIN31_NAVY_BLUE      0x000080
#define WIN31_TEAL           0x008080
#define WIN31_CYAN           0x00FFFF
#define WIN31_DESKTOP_TEAL   0x008080

// Button types
typedef enum {
    WIN31_BTN_MINIMIZE,
    WIN31_BTN_MAXIMIZE,
    WIN31_BTN_RESTORE,
    WIN31_BTN_CLOSE,
    WIN31_BTN_HELP
} Win31ButtonType;

// Window state modes for triple-click cycling
typedef enum {
    WINDOW_STATE_ORIGINAL,    // Original size when first opened
    WINDOW_STATE_CUSTOM,      // User-resized custom size
    WINDOW_STATE_MAXIMIZED    // Fullscreen maximized
} WindowStateMode;

// External theme reference
extern Theme win31_theme;

// Theme initialization
void win31_theme_init(void);
void win31_theme_cleanup(void);

// Drawing functions
void win31_draw_bevel(Display *dpy, Window win, GC gc, 
                      int x, int y, int width, int height, 
                      bool raised, int thickness);

void win31_draw_button(Display *dpy, Window win, GC gc,
                       int x, int y, int size, 
                       Win31ButtonType type, bool pressed, bool hovered);

void win31_draw_titlebar(Display *dpy, Window win, GC gc,
                         int x, int y, int width, int height,
                         const char *title, bool active);

void win31_draw_window_frame(Display *dpy, Window frame, Window client,
                             const char *title, bool active,
                             int width, int height);

// Window state management (3-mode cycling)
void win31_init_window_state(Display *dpy, Window win);
void win31_save_custom_size(Display *dpy, Window win);
void win31_remove_window_state(Window win);
WindowStateMode win31_cycle_window_state(Display *dpy, Window win, 
                                         int screen_width, int screen_height);
WindowStateMode win31_get_window_state(Window win);

// Animation support
bool win31_update_animation(Display *dpy, Window win, double delta_time);
bool win31_is_animating(Window win);

#endif // RETROWAVE_WIN31_THEME_H
