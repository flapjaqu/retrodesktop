#ifndef RETROWAVE_SWITCHER_H
#define RETROWAVE_SWITCHER_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include "retrowave/window_stack.h"

typedef struct {
    Display *display;
    Window root;
    int screen;
    WindowStack *window_stack;
    Switcher switcher;
    unsigned long bg_color;
    unsigned long fg_color;
    unsigned long border_color;
    unsigned long selected_color;
} SwitcherManager;

typedef struct {
    Window window;
    bool active;
    int current_index;
    Window *windows;
    int window_count;
    Window selected_window;
    int item_height;
    int max_width;
    int max_items;
    GC gc;
    XFontStruct *font;
} Switcher;

// Switcher functions
bool switcher_init(SwitcherManager *switcher, Display *display, Window root, int screen, WindowStack *window_stack);
void switcher_cleanup(SwitcherManager *switcher);
void switcher_show(SwitcherManager *switcher);
void switcher_hide(SwitcherManager *switcher);
void switcher_toggle(SwitcherManager *switcher);
void switcher_next(SwitcherManager *switcher);
void switcher_prev(SwitcherManager *switcher);
Window switcher_select(SwitcherManager *switcher);
bool switcher_handle_event(SwitcherManager *switcher, XEvent *event);
bool switcher_is_active(const SwitcherManager *switcher);

#endif // RETROWAVE_SWITCHER_H
