// Window Snapping System - Corner and edge snapping with smooth animations
#include "retrowave/snap.h"
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Snap zone size in pixels (distance from edge to trigger snap)
#define SNAP_ZONE_SIZE 20
#define SNAP_PREVIEW_OPACITY 0.3

// Snap animation duration
#define SNAP_ANIM_DURATION 0.2

// Snap state tracking
typedef struct {
    Window window;
    SnapZone current_zone;
    SnapZone preview_zone;
    bool is_snapped;
    bool show_preview;
    
    // Pre-snap geometry (to restore)
    int pre_snap_x, pre_snap_y;
    unsigned int pre_snap_width, pre_snap_height;
    
    // Animation state
    bool animating;
    double anim_progress;
    int anim_start_x, anim_start_y;
    unsigned int anim_start_w, anim_start_h;
    int anim_end_x, anim_end_y;
    unsigned int anim_end_w, anim_end_h;
} SnapState;

#define MAX_SNAP_WINDOWS 128
static SnapState snap_states[MAX_SNAP_WINDOWS];
static int num_snap_states = 0;

// Snap preview window
static Window snap_preview_window = None;
static Display *snap_display = NULL;
static int snap_screen_width = 0;
static int snap_screen_height = 0;

// Find or create snap state for window
static SnapState* get_snap_state(Window win) {
    for (int i = 0; i < num_snap_states; i++) {
        if (snap_states[i].window == win) {
            return &snap_states[i];
        }
    }
    
    if (num_snap_states < MAX_SNAP_WINDOWS) {
        SnapState* state = &snap_states[num_snap_states++];
        memset(state, 0, sizeof(SnapState));
        state->window = win;
        state->current_zone = SNAP_NONE;
        state->preview_zone = SNAP_NONE;
        state->is_snapped = false;
        return state;
    }
    
    return NULL;
}

// Remove snap state
void snap_remove_window(Window win) {
    for (int i = 0; i < num_snap_states; i++) {
        if (snap_states[i].window == win) {
            memmove(&snap_states[i], &snap_states[i + 1], 
                    (num_snap_states - i - 1) * sizeof(SnapState));
            num_snap_states--;
            break;
        }
    }
}

// Initialize snap system
void snap_init(Display *dpy, int screen_width, int screen_height) {
    snap_display = dpy;
    snap_screen_width = screen_width;
    snap_screen_height = screen_height;
    num_snap_states = 0;
    
    // Create snap preview window
    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    
    XSetWindowAttributes attrs;
    attrs.override_redirect = True;
    attrs.background_pixel = WIN31_NAVY_BLUE;
    attrs.border_pixel = WIN31_WHITE;
    
    snap_preview_window = XCreateWindow(dpy, root,
                                        0, 0, 100, 100,
                                        2, CopyFromParent, InputOutput,
                                        CopyFromParent,
                                        CWOverrideRedirect | CWBackPixel | CWBorderPixel,
                                        &attrs);
    
    printf("Snap system initialized (%dx%d)\n", screen_width, screen_height);
}

// Cleanup snap system
void snap_cleanup(void) {
    if (snap_preview_window != None && snap_display) {
        XDestroyWindow(snap_display, snap_preview_window);
        snap_preview_window = None;
    }
    num_snap_states = 0;
}

// Detect which snap zone the cursor is in
SnapZone snap_detect_zone(int cursor_x, int cursor_y) {
    bool at_left = cursor_x < SNAP_ZONE_SIZE;
    bool at_right = cursor_x >= snap_screen_width - SNAP_ZONE_SIZE;
    bool at_top = cursor_y < SNAP_ZONE_SIZE;
    bool at_bottom = cursor_y >= snap_screen_height - SNAP_ZONE_SIZE;
    
    // Corner zones (highest priority)
    if (at_left && at_top) return SNAP_TOP_LEFT;
    if (at_right && at_top) return SNAP_TOP_RIGHT;
    if (at_left && at_bottom) return SNAP_BOTTOM_LEFT;
    if (at_right && at_bottom) return SNAP_BOTTOM_RIGHT;
    
    // Edge zones
    if (at_left) return SNAP_LEFT;
    if (at_right) return SNAP_RIGHT;
    if (at_top) return SNAP_TOP;
    if (at_bottom) return SNAP_BOTTOM;
    
    return SNAP_NONE;
}

// Get geometry for a snap zone
void snap_get_zone_geometry(SnapZone zone, int *x, int *y, 
                            unsigned int *width, unsigned int *height) {
    int half_w = snap_screen_width / 2;
    int half_h = snap_screen_height / 2;
    
    switch (zone) {
        case SNAP_LEFT:
            *x = 0;
            *y = 0;
            *width = half_w;
            *height = snap_screen_height;
            break;
            
        case SNAP_RIGHT:
            *x = half_w;
            *y = 0;
            *width = snap_screen_width - half_w;
            *height = snap_screen_height;
            break;
            
        case SNAP_TOP:
            *x = 0;
            *y = 0;
            *width = snap_screen_width;
            *height = half_h;
            break;
            
        case SNAP_BOTTOM:
            *x = 0;
            *y = half_h;
            *width = snap_screen_width;
            *height = snap_screen_height - half_h;
            break;
            
        case SNAP_TOP_LEFT:
            *x = 0;
            *y = 0;
            *width = half_w;
            *height = half_h;
            break;
            
        case SNAP_TOP_RIGHT:
            *x = half_w;
            *y = 0;
            *width = snap_screen_width - half_w;
            *height = half_h;
            break;
            
        case SNAP_BOTTOM_LEFT:
            *x = 0;
            *y = half_h;
            *width = half_w;
            *height = snap_screen_height - half_h;
            break;
            
        case SNAP_BOTTOM_RIGHT:
            *x = half_w;
            *y = half_h;
            *width = snap_screen_width - half_w;
            *height = snap_screen_height - half_h;
            break;
            
        case SNAP_MAXIMIZE:
            *x = 0;
            *y = 0;
            *width = snap_screen_width;
            *height = snap_screen_height;
            break;
            
        default:
            *x = 0;
            *y = 0;
            *width = 0;
            *height = 0;
            break;
    }
}

// Show snap preview
void snap_show_preview(SnapZone zone) {
    if (!snap_display || snap_preview_window == None) return;
    if (zone == SNAP_NONE) {
        XUnmapWindow(snap_display, snap_preview_window);
        return;
    }
    
    int x, y;
    unsigned int w, h;
    snap_get_zone_geometry(zone, &x, &y, &w, &h);
    
    // Add small margin for visual clarity
    int margin = 4;
    XMoveResizeWindow(snap_display, snap_preview_window,
                      x + margin, y + margin, 
                      w - margin * 2, h - margin * 2);
    
    // Draw Win3.1 style preview
    GC gc = XCreateGC(snap_display, snap_preview_window, 0, NULL);
    
    // Fill with semi-transparent blue
    XSetForeground(snap_display, gc, WIN31_NAVY_BLUE);
    XFillRectangle(snap_display, snap_preview_window, gc, 0, 0, w, h);
    
    // Draw 3D border
    win31_draw_bevel(snap_display, snap_preview_window, gc, 
                     0, 0, w - margin * 2, h - margin * 2, true, 2);
    
    XFreeGC(snap_display, gc);
    
    XMapRaised(snap_display, snap_preview_window);
    XFlush(snap_display);
}

// Hide snap preview
void snap_hide_preview(void) {
    if (snap_display && snap_preview_window != None) {
        XUnmapWindow(snap_display, snap_preview_window);
        XFlush(snap_display);
    }
}

// Start window drag (save pre-snap geometry)
void snap_start_drag(Window win) {
    if (!snap_display) return;
    
    SnapState *state = get_snap_state(win);
    if (!state) return;
    
    // If not currently snapped, save current geometry
    if (!state->is_snapped) {
        XWindowAttributes attr;
        if (XGetWindowAttributes(snap_display, win, &attr)) {
            state->pre_snap_x = attr.x;
            state->pre_snap_y = attr.y;
            state->pre_snap_width = attr.width;
            state->pre_snap_height = attr.height;
        }
    }
    
    state->preview_zone = SNAP_NONE;
    state->show_preview = false;
}

// Update during drag
void snap_update_drag(Window win, int cursor_x, int cursor_y) {
    SnapState *state = get_snap_state(win);
    if (!state) return;
    
    SnapZone zone = snap_detect_zone(cursor_x, cursor_y);
    
    if (zone != state->preview_zone) {
        state->preview_zone = zone;
        snap_show_preview(zone);
    }
}

// Smooth easing function
static double ease_out_quart(double t) {
    return 1.0 - pow(1.0 - t, 4);
}

// End window drag (apply snap if in zone)
void snap_end_drag(Window win, int cursor_x, int cursor_y) {
    if (!snap_display) return;
    
    SnapState *state = get_snap_state(win);
    if (!state) return;
    
    snap_hide_preview();
    
    SnapZone zone = snap_detect_zone(cursor_x, cursor_y);
    
    if (zone != SNAP_NONE) {
        // Get current geometry for animation start
        XWindowAttributes attr;
        XGetWindowAttributes(snap_display, win, &attr);
        
        // Get target geometry
        int target_x, target_y;
        unsigned int target_w, target_h;
        snap_get_zone_geometry(zone, &target_x, &target_y, &target_w, &target_h);
        
        // Set up animation
        state->animating = true;
        state->anim_progress = 0.0;
        state->anim_start_x = attr.x;
        state->anim_start_y = attr.y;
        state->anim_start_w = attr.width;
        state->anim_start_h = attr.height;
        state->anim_end_x = target_x;
        state->anim_end_y = target_y;
        state->anim_end_w = target_w;
        state->anim_end_h = target_h;
        
        state->current_zone = zone;
        state->is_snapped = true;
    } else if (state->is_snapped) {
        // Unsnap - restore to pre-snap size
        state->is_snapped = false;
        state->current_zone = SNAP_NONE;
    }
    
    state->preview_zone = SNAP_NONE;
}

// Update snap animation
bool snap_update_animation(Window win, double delta_time) {
    SnapState *state = get_snap_state(win);
    if (!state || !state->animating) return false;
    
    state->anim_progress += delta_time / SNAP_ANIM_DURATION;
    
    if (state->anim_progress >= 1.0) {
        state->anim_progress = 1.0;
        state->animating = false;
    }
    
    double t = ease_out_quart(state->anim_progress);
    
    // Interpolate position and size
    int x = state->anim_start_x + (int)((state->anim_end_x - state->anim_start_x) * t);
    int y = state->anim_start_y + (int)((state->anim_end_y - state->anim_start_y) * t);
    unsigned int w = state->anim_start_w + (unsigned int)((state->anim_end_w - state->anim_start_w) * t);
    unsigned int h = state->anim_start_h + (unsigned int)((state->anim_end_h - state->anim_start_h) * t);
    
    // Apply new geometry
    XMoveResizeWindow(snap_display, win, x, y, w, h);
    
    return state->animating;
}

// Check if window is snapped
bool snap_is_snapped(Window win) {
    SnapState *state = get_snap_state(win);
    return state ? state->is_snapped : false;
}

// Get current snap zone
SnapZone snap_get_zone(Window win) {
    SnapState *state = get_snap_state(win);
    return state ? state->current_zone : SNAP_NONE;
}

// Keyboard snap (Super+Arrow keys)
void snap_to_zone(Window win, SnapZone zone) {
    if (!snap_display || zone == SNAP_NONE) return;
    
    SnapState *state = get_snap_state(win);
    if (!state) return;
    
    // Save pre-snap geometry if not already snapped
    if (!state->is_snapped) {
        XWindowAttributes attr;
        if (XGetWindowAttributes(snap_display, win, &attr)) {
            state->pre_snap_x = attr.x;
            state->pre_snap_y = attr.y;
            state->pre_snap_width = attr.width;
            state->pre_snap_height = attr.height;
        }
    }
    
    // Get current geometry for animation
    XWindowAttributes attr;
    XGetWindowAttributes(snap_display, win, &attr);
    
    // Get target geometry
    int target_x, target_y;
    unsigned int target_w, target_h;
    snap_get_zone_geometry(zone, &target_x, &target_y, &target_w, &target_h);
    
    // Set up animation
    state->animating = true;
    state->anim_progress = 0.0;
    state->anim_start_x = attr.x;
    state->anim_start_y = attr.y;
    state->anim_start_w = attr.width;
    state->anim_start_h = attr.height;
    state->anim_end_x = target_x;
    state->anim_end_y = target_y;
    state->anim_end_w = target_w;
    state->anim_end_h = target_h;
    
    state->current_zone = zone;
    state->is_snapped = true;
}

// Unsnap window (restore original size)
void snap_unsnap(Window win) {
    if (!snap_display) return;
    
    SnapState *state = get_snap_state(win);
    if (!state || !state->is_snapped) return;
    
    // Get current geometry for animation
    XWindowAttributes attr;
    XGetWindowAttributes(snap_display, win, &attr);
    
    // Set up animation to restore
    state->animating = true;
    state->anim_progress = 0.0;
    state->anim_start_x = attr.x;
    state->anim_start_y = attr.y;
    state->anim_start_w = attr.width;
    state->anim_start_h = attr.height;
    state->anim_end_x = state->pre_snap_x;
    state->anim_end_y = state->pre_snap_y;
    state->anim_end_w = state->pre_snap_width;
    state->anim_end_h = state->pre_snap_height;
    
    state->is_snapped = false;
    state->current_zone = SNAP_NONE;
}

// Get snap zone name for display
const char* snap_zone_name(SnapZone zone) {
    switch (zone) {
        case SNAP_LEFT: return "Left Half";
        case SNAP_RIGHT: return "Right Half";
        case SNAP_TOP: return "Top Half";
        case SNAP_BOTTOM: return "Bottom Half";
        case SNAP_TOP_LEFT: return "Top Left Quarter";
        case SNAP_TOP_RIGHT: return "Top Right Quarter";
        case SNAP_BOTTOM_LEFT: return "Bottom Left Quarter";
        case SNAP_BOTTOM_RIGHT: return "Bottom Right Quarter";
        case SNAP_MAXIMIZE: return "Maximized";
        default: return "None";
    }
}
