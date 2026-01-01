#ifndef RETROWAVE_PANEL_H
#define RETROWAVE_PANEL_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Panel structure
typedef struct {
    Window window;
    Display *display;
    int width;
    int height;
    int x, y;
    bool visible;
    
    // Panel components
    Window workspace_indicator;
    Window clock;
    Window system_tray;
    Window app_launcher;
    Window taskbar;
    
    // Colors
    unsigned long bg_color;
    unsigned long fg_color;
    unsigned long active_color;
} Panel;

// Initialize panel
bool panel_init(Panel *panel, Display *dpy, Window root, int screen_width, int screen_height);

// Show/hide panel
void panel_show(Panel *panel);
void panel_hide(Panel *panel);

// Update panel components
void panel_update_clock(Panel *panel);
void panel_update_workspace_indicator(Panel *panel);
void panel_update_taskbar(Panel *panel);

// Handle panel events
void panel_handle_expose(Panel *panel, XEvent *e);
void panel_handle_button_press(Panel *panel, XEvent *e);

// Draw panel
void panel_draw(Panel *panel);

// Cleanup panel
void panel_cleanup(Panel *panel);

#endif // RETROWAVE_PANEL_H
