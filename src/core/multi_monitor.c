// Multi-Monitor Support - XRandR based multi-monitor management
#include "retrowave/multi_monitor.h"
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MONITORS 8

// Monitor info
typedef struct {
    int id;
    char name[64];
    int x, y;
    int width, height;
    bool primary;
    bool connected;
    RROutput output;
    RRCrtc crtc;
} MonitorInfo;

// Multi-monitor manager
static struct {
    Display *display;
    Window root;
    int screen;
    
    MonitorInfo monitors[MAX_MONITORS];
    int num_monitors;
    int primary_monitor;
    
    int total_width;
    int total_height;
    
    bool xrandr_available;
    int xrandr_event_base;
    int xrandr_error_base;
    
    bool initialized;
} mm = {0};

// Update monitor configuration
static void update_monitors(void) {
    if (!mm.xrandr_available) {
        // Fallback to single monitor
        mm.num_monitors = 1;
        mm.monitors[0].id = 0;
        strcpy(mm.monitors[0].name, "Default");
        mm.monitors[0].x = 0;
        mm.monitors[0].y = 0;
        mm.monitors[0].width = DisplayWidth(mm.display, mm.screen);
        mm.monitors[0].height = DisplayHeight(mm.display, mm.screen);
        mm.monitors[0].primary = true;
        mm.monitors[0].connected = true;
        mm.primary_monitor = 0;
        mm.total_width = mm.monitors[0].width;
        mm.total_height = mm.monitors[0].height;
        return;
    }
    
    // Get screen resources
    XRRScreenResources *res = XRRGetScreenResources(mm.display, mm.root);
    if (!res) {
        fprintf(stderr, "Failed to get screen resources\n");
        return;
    }
    
    mm.num_monitors = 0;
    mm.total_width = 0;
    mm.total_height = 0;
    
    // Get primary output
    RROutput primary = XRRGetOutputPrimary(mm.display, mm.root);
    
    // Iterate through outputs
    for (int i = 0; i < res->noutput && mm.num_monitors < MAX_MONITORS; i++) {
        XRROutputInfo *output = XRRGetOutputInfo(mm.display, res, res->outputs[i]);
        if (!output) continue;
        
        if (output->connection == RR_Connected && output->crtc != None) {
            XRRCrtcInfo *crtc = XRRGetCrtcInfo(mm.display, res, output->crtc);
            if (crtc) {
                MonitorInfo *mon = &mm.monitors[mm.num_monitors];
                
                mon->id = mm.num_monitors;
                strncpy(mon->name, output->name, 63);
                mon->x = crtc->x;
                mon->y = crtc->y;
                mon->width = crtc->width;
                mon->height = crtc->height;
                mon->primary = (res->outputs[i] == primary);
                mon->connected = true;
                mon->output = res->outputs[i];
                mon->crtc = output->crtc;
                
                if (mon->primary) {
                    mm.primary_monitor = mm.num_monitors;
                }
                
                // Update total dimensions
                int right = mon->x + mon->width;
                int bottom = mon->y + mon->height;
                if (right > mm.total_width) mm.total_width = right;
                if (bottom > mm.total_height) mm.total_height = bottom;
                
                mm.num_monitors++;
                XRRFreeCrtcInfo(crtc);
            }
        }
        
        XRRFreeOutputInfo(output);
    }
    
    XRRFreeScreenResources(res);
    
    printf("Detected %d monitor(s), total: %dx%d\n", 
           mm.num_monitors, mm.total_width, mm.total_height);
}

// Initialize multi-monitor support
bool multi_monitor_init(Display *dpy, Window root, int screen) {
    mm.display = dpy;
    mm.root = root;
    mm.screen = screen;
    mm.initialized = true;
    
    // Check for XRandR
    mm.xrandr_available = XRRQueryExtension(dpy, &mm.xrandr_event_base, &mm.xrandr_error_base);
    
    if (mm.xrandr_available) {
        // Select for screen change events
        XRRSelectInput(dpy, root, RRScreenChangeNotifyMask | RRCrtcChangeNotifyMask | 
                       RROutputChangeNotifyMask | RROutputPropertyNotifyMask);
        printf("XRandR extension available\n");
    } else {
        printf("XRandR not available, using single monitor mode\n");
    }
    
    update_monitors();
    return true;
}

// Cleanup multi-monitor support
void multi_monitor_cleanup(void) {
    mm.initialized = false;
    mm.num_monitors = 0;
}

// Handle XRandR events
bool multi_monitor_handle_event(XEvent *ev) {
    if (!mm.xrandr_available) return false;
    
    if (ev->type == mm.xrandr_event_base + RRScreenChangeNotify) {
        printf("Screen configuration changed\n");
        XRRUpdateConfiguration(ev);
        update_monitors();
        return true;
    }
    
    return false;
}

// Get number of monitors
int multi_monitor_count(void) {
    return mm.num_monitors;
}

// Get monitor info by index
bool multi_monitor_get_info(int index, int *x, int *y, int *width, int *height) {
    if (index < 0 || index >= mm.num_monitors) return false;
    
    MonitorInfo *mon = &mm.monitors[index];
    if (x) *x = mon->x;
    if (y) *y = mon->y;
    if (width) *width = mon->width;
    if (height) *height = mon->height;
    
    return true;
}

// Get monitor name
const char* multi_monitor_get_name(int index) {
    if (index < 0 || index >= mm.num_monitors) return NULL;
    return mm.monitors[index].name;
}

// Get primary monitor index
int multi_monitor_get_primary(void) {
    return mm.primary_monitor;
}

// Get monitor at point
int multi_monitor_at_point(int x, int y) {
    for (int i = 0; i < mm.num_monitors; i++) {
        MonitorInfo *mon = &mm.monitors[i];
        if (x >= mon->x && x < mon->x + mon->width &&
            y >= mon->y && y < mon->y + mon->height) {
            return i;
        }
    }
    return mm.primary_monitor;  // Default to primary
}

// Get monitor containing window
int multi_monitor_for_window(Window win) {
    XWindowAttributes attr;
    if (!XGetWindowAttributes(mm.display, win, &attr)) {
        return mm.primary_monitor;
    }
    
    // Get center of window
    int cx = attr.x + attr.width / 2;
    int cy = attr.y + attr.height / 2;
    
    return multi_monitor_at_point(cx, cy);
}

// Get workarea for monitor (accounting for panels)
void multi_monitor_get_workarea(int index, int *x, int *y, int *width, int *height) {
    if (index < 0 || index >= mm.num_monitors) {
        index = mm.primary_monitor;
    }
    
    MonitorInfo *mon = &mm.monitors[index];
    
    // Account for panel (28 pixels at bottom)
    int panel_height = 28;
    
    if (x) *x = mon->x;
    if (y) *y = mon->y;
    if (width) *width = mon->width;
    if (height) *height = mon->height - panel_height;
}

// Get total screen dimensions
void multi_monitor_get_total_size(int *width, int *height) {
    if (width) *width = mm.total_width;
    if (height) *height = mm.total_height;
}

// Move window to monitor
void multi_monitor_move_window_to(Window win, int monitor_index) {
    if (monitor_index < 0 || monitor_index >= mm.num_monitors) return;
    
    XWindowAttributes attr;
    if (!XGetWindowAttributes(mm.display, win, &attr)) return;
    
    MonitorInfo *mon = &mm.monitors[monitor_index];
    
    // Calculate new position (center on monitor)
    int new_x = mon->x + (mon->width - attr.width) / 2;
    int new_y = mon->y + (mon->height - attr.height) / 2;
    
    // Ensure window is within monitor bounds
    if (new_x < mon->x) new_x = mon->x;
    if (new_y < mon->y) new_y = mon->y;
    if (new_x + attr.width > mon->x + mon->width) {
        new_x = mon->x + mon->width - attr.width;
    }
    if (new_y + attr.height > mon->y + mon->height) {
        new_y = mon->y + mon->height - attr.height;
    }
    
    XMoveWindow(mm.display, win, new_x, new_y);
}

// Maximize window on its current monitor
void multi_monitor_maximize_on_current(Window win) {
    int mon_index = multi_monitor_for_window(win);
    
    int x, y, w, h;
    multi_monitor_get_workarea(mon_index, &x, &y, &w, &h);
    
    XMoveResizeWindow(mm.display, win, x, y, w, h);
}

// Snap window to monitor edge
void multi_monitor_snap_to_edge(Window win, int edge) {
    int mon_index = multi_monitor_for_window(win);
    
    int mx, my, mw, mh;
    multi_monitor_get_workarea(mon_index, &mx, &my, &mw, &mh);
    
    XWindowAttributes attr;
    if (!XGetWindowAttributes(mm.display, win, &attr)) return;
    
    int new_x = attr.x;
    int new_y = attr.y;
    int new_w = attr.width;
    int new_h = attr.height;
    
    switch (edge) {
        case 0:  // Left half
            new_x = mx;
            new_y = my;
            new_w = mw / 2;
            new_h = mh;
            break;
        case 1:  // Right half
            new_x = mx + mw / 2;
            new_y = my;
            new_w = mw - mw / 2;
            new_h = mh;
            break;
        case 2:  // Top half
            new_x = mx;
            new_y = my;
            new_w = mw;
            new_h = mh / 2;
            break;
        case 3:  // Bottom half
            new_x = mx;
            new_y = my + mh / 2;
            new_w = mw;
            new_h = mh - mh / 2;
            break;
        case 4:  // Top-left quarter
            new_x = mx;
            new_y = my;
            new_w = mw / 2;
            new_h = mh / 2;
            break;
        case 5:  // Top-right quarter
            new_x = mx + mw / 2;
            new_y = my;
            new_w = mw - mw / 2;
            new_h = mh / 2;
            break;
        case 6:  // Bottom-left quarter
            new_x = mx;
            new_y = my + mh / 2;
            new_w = mw / 2;
            new_h = mh - mh / 2;
            break;
        case 7:  // Bottom-right quarter
            new_x = mx + mw / 2;
            new_y = my + mh / 2;
            new_w = mw - mw / 2;
            new_h = mh - mh / 2;
            break;
    }
    
    XMoveResizeWindow(mm.display, win, new_x, new_y, new_w, new_h);
}

// Print monitor info
void multi_monitor_print_info(void) {
    printf("Monitor configuration:\n");
    for (int i = 0; i < mm.num_monitors; i++) {
        MonitorInfo *mon = &mm.monitors[i];
        printf("  [%d] %s: %dx%d+%d+%d%s\n",
               i, mon->name, mon->width, mon->height, mon->x, mon->y,
               mon->primary ? " (primary)" : "");
    }
}
