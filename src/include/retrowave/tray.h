#ifndef RETROWAVE_TRAY_H
#define RETROWAVE_TRAY_H

#include <X11/Xlib.h>
#include <stdbool.h>

#define MAX_TRAY_ICONS 16

typedef struct {
    Window window;
    int x, y;
    int width, height;
    char *name;
    bool visible;
} TrayIcon;

typedef struct {
    Display *display;
    Window root;
    int screen;
    
    Window tray_window;
    int x, y, width, height;
    int icon_size;
    int spacing;
    
    // System tray atoms
    Atom net_system_tray_opcode;
    Atom net_system_tray_message_data;
    Atom net_system_tray_selection;
    Atom net_wm_pid;
    Atom manager;
    Atom selection_atom;
    
    // Icon management
    TrayIcon icons[MAX_TRAY_ICONS];
    int num_icons;
    
    bool active;
} SystemTray;

// System tray functions
bool tray_init(SystemTray *tray, Display *display, Window root, int screen);
void tray_cleanup(SystemTray *tray);
bool tray_dock_window(SystemTray *tray, Window window);
void tray_undock_window(SystemTray *tray, Window window);
void tray_update_layout(SystemTray *tray);
void tray_draw(SystemTray *tray);
void tray_handle_events(SystemTray *tray, XEvent *event);

#endif // RETROWAVE_TRAY_H
