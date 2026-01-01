#ifndef RETROWAVE_SNAP_H
#define RETROWAVE_SNAP_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Snap zones for window snapping
typedef enum {
    SNAP_NONE = 0,
    SNAP_LEFT,          // Left half of screen
    SNAP_RIGHT,         // Right half of screen
    SNAP_TOP,           // Top half of screen
    SNAP_BOTTOM,        // Bottom half of screen
    SNAP_TOP_LEFT,      // Top-left quarter
    SNAP_TOP_RIGHT,     // Top-right quarter
    SNAP_BOTTOM_LEFT,   // Bottom-left quarter
    SNAP_BOTTOM_RIGHT,  // Bottom-right quarter
    SNAP_MAXIMIZE       // Full screen
} SnapZone;

// Initialize snap system
void snap_init(Display *dpy, int screen_width, int screen_height);

// Cleanup snap system
void snap_cleanup(void);

// Detect which snap zone cursor is in
SnapZone snap_detect_zone(int cursor_x, int cursor_y);

// Get geometry for a snap zone
void snap_get_zone_geometry(SnapZone zone, int *x, int *y, 
                            unsigned int *width, unsigned int *height);

// Show/hide snap preview
void snap_show_preview(SnapZone zone);
void snap_hide_preview(void);

// Drag handling
void snap_start_drag(Window win);
void snap_update_drag(Window win, int cursor_x, int cursor_y);
void snap_end_drag(Window win, int cursor_x, int cursor_y);

// Animation update
bool snap_update_animation(Window win, double delta_time);

// State queries
bool snap_is_snapped(Window win);
SnapZone snap_get_zone(Window win);

// Keyboard snap commands
void snap_to_zone(Window win, SnapZone zone);
void snap_unsnap(Window win);

// Remove window from snap tracking
void snap_remove_window(Window win);

// Get zone name for display
const char* snap_zone_name(SnapZone zone);

#endif // RETROWAVE_SNAP_H
