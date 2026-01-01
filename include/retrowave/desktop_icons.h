#ifndef RETROWAVE_DESKTOP_ICONS_H
#define RETROWAVE_DESKTOP_ICONS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Desktop icon types
typedef enum {
    ICON_COMPUTER,
    ICON_FOLDER,
    ICON_DOCUMENT,
    ICON_TERMINAL,
    ICON_SETTINGS,
    ICON_TRASH,
    ICON_NETWORK,
    ICON_CUSTOM
} DesktopIconType;

// Initialize desktop icons system
void desktop_icons_init(Display *dpy, Window root, int screen, int width, int height);

// Cleanup desktop icons
void desktop_icons_cleanup(void);

// Add a desktop icon
int desktop_icons_add(const char *label, const char *command, DesktopIconType type);

// Add default desktop icons
void desktop_icons_add_defaults(void);

// Handle icon events
bool desktop_icons_handle_event(XEvent *ev);

// Selection management
void desktop_icons_deselect_all(void);
int desktop_icons_get_selected(void);

// Redraw all icons
void desktop_icons_redraw_all(void);

#endif // RETROWAVE_DESKTOP_ICONS_H
