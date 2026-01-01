#ifndef RETROWAVE_TRAY_H
#define RETROWAVE_TRAY_H

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <stdbool.h>

// System tray manager
#define MAX_TRAY_ICONS 64

// Tray icon structure
typedef struct {
    Window window;
    Window icon_window;
    int x, y;
    int width, height;
    char *name;
    char *tooltip;
    bool visible;
    bool has_alpha;
    
    // Event handling
    bool button_pressed;
    Time last_click_time;
    
} TrayIcon;

// System tray structure
typedef struct {
    Display *display;
    Window root;
    Window tray_window;
    int screen;
    
    // Tray properties
    int x, y;
    int width, height;
    int icon_size;
    int spacing;
    
    // Icons
    TrayIcon icons[MAX_TRAY_ICONS];
    int num_icons;
    
    // Atoms
    Atom net_system_tray_opcode;
    Atom net_system_tray_message_data;
    Atom net_system_tray_selection;
    Atom net_wm_pid;
    Atom manager;
    
    // Selection owner
    Window selection_owner;
    Atom selection_atom;
    
} SystemTray;

// Initialize system tray
bool tray_init(SystemTray *tray, Display *display, Window root, int screen);

// Cleanup system tray
void tray_cleanup(SystemTray *tray);

// Update tray layout
void tray_update_layout(SystemTray *tray);

// Handle tray events
void tray_handle_event(SystemTray *tray, XEvent *event);

// Add tray icon
bool tray_add_icon(SystemTray *tray, Window icon_window, const char *name);

// Remove tray icon
void tray_remove_icon(SystemTray *tray, Window icon_window);

// Draw tray
void tray_draw(SystemTray *tray);

// Show/hide tray
void tray_set_visible(SystemTray *tray, bool visible);

// Check if tray is available
bool tray_available(SystemTray *tray);

// Send message to tray icon
void tray_send_message(SystemTray *tray, Window icon_window, long message_type, 
                     long data1, long data2, long data3);

#endif // RETROWAVE_TRAY_H
