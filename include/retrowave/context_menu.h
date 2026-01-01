#ifndef RETROWAVE_CONTEXT_MENU_H
#define RETROWAVE_CONTEXT_MENU_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Menu item types
typedef enum {
    MENU_ITEM,
    MENU_SEPARATOR,
    MENU_SUBMENU,
    MENU_CHECKBOX,
    MENU_RADIO
} MenuItemType;

// Menu callback function
typedef void (*MenuCallback)(int id, void *user_data);

// Initialize context menu system
void context_menu_init(Display *dpy, Window root, int screen);

// Cleanup context menu system
void context_menu_cleanup(void);

// Build menus
void context_menu_build_desktop(void);
void context_menu_build_window(void);
void context_menu_build_icon(void);

// Show menus
void context_menu_show_desktop(int x, int y);
void context_menu_show_window(int x, int y);
void context_menu_show_icon(int x, int y);

// Hide menu
void context_menu_hide(void);

// Handle events
bool context_menu_handle_event(XEvent *ev);

// State queries
bool context_menu_is_visible(void);
int context_menu_get_selected(void);

#endif // RETROWAVE_CONTEXT_MENU_H
