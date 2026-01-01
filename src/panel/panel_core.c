/**
 * Panel Core
 * 
 * Handles the main panel functionality including initialization, event handling, and rendering.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "retrowave/panel.h"
#include "retrowave/theme.h"

// Forward declarations
static void handle_expose(Panel *panel, XExposeEvent *ev);
static void handle_button_press(Panel *panel, XButtonEvent *ev);
static void handle_motion_notify(Panel *panel, XMotionEvent *ev);
static void handle_enter_notify(Panel *panel, XCrossingEvent *ev);
static void handle_leave_notify(Panel *panel, XCrossingEvent *ev);
static void update_clock(Panel *panel);

/**
 * Initialize the panel
 */
bool panel_init(Panel *panel, Display *display, int screen, Window root, int width, int height) {
    if (!panel || !display) return false;
    
    // Initialize panel structure
    memset(panel, 0, sizeof(Panel));
    
    panel->display = display;
    panel->screen = screen;
    panel->width = width;
    panel->height = 32; // Default height, will be updated by config
    panel->running = false;
    panel->visible = true;
    
    // Initialize default configuration
    panel_init_default_config(&panel->config);
    
    // Update geometry based on config
    panel_update_geometry(panel, width, height);
    
    // Create the panel window
    XSetWindowAttributes attr;
    attr.background_pixel = BlackPixel(display, screen);
    attr.border_pixel = 0;
    attr.override_redirect = True; // Don't let the window manager manage this window
    attr.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask |
                     PointerMotionMask | EnterWindowMask | LeaveWindowMask |
                     StructureNotifyMask;
    
    panel->window = XCreateWindow(display, root,
                                 panel->x, panel->y,
                                 panel->width, panel->height,
                                 0, // border width
                                 CopyFromParent, // depth
                                 InputOutput, // class
                                 CopyFromParent, // visual
                                 CWBackPixel | CWBorderPixel | CWOverrideRedirect | CWEventMask,
                                 &attr);
    
    if (!panel->window) {
        fprintf(stderr, "Failed to create panel window\n");
        return false;
    }
    
    // Set window properties
    XStoreName(display, panel->window, "RetroWave Panel");
    
    // Set window type to DOCK for EWMH compliance
    Atom dock_type = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DOCK", False);
    XChangeProperty(display, panel->window,
                   XInternAtom(display, "_NET_WM_WINDOW_TYPE", False),
                   XA_ATOM, 32, PropModeReplace,
                   (unsigned char *)&dock_type, 1);
    
    // Set strut for EWMH compliance
    long strut[12] = {0};
    strut[2] = panel->height; // Bottom strut
    XChangeProperty(display, panel->window,
                   XInternAtom(display, "_NET_WM_STRUT_PARTIAL", False),
                   XA_CARDINAL, 32, PropModeReplace,
                   (unsigned char *)strut, 12);
    
    // Set initial state
    panel->running = true;
    panel->visible = true;
    
    // Map the window
    XMapWindow(display, panel->window);
    
    // Raise to ensure it's on top
    XRaiseWindow(display, panel->window);
    
    // Initialize clock
    time(&panel->last_time);
    update_clock(panel);
    
    return true;
}

/**
 * Handle panel events
 */
void panel_handle_event(Panel *panel, XEvent *ev) {
    if (!panel || !ev) return;
    
    switch (ev->type) {
        case Expose:
            handle_expose(panel, &ev->xexpose);
            break;
            
        case ButtonPress:
            handle_button_press(panel, &ev->xbutton);
            break;
            
        case MotionNotify:
            handle_motion_notify(panel, &ev->xmotion);
            break;
            
        case EnterNotify:
            handle_enter_notify(panel, &ev->xcrossing);
            break;
            
        case LeaveNotify:
            handle_leave_notify(panel, &ev->xcrossing);
            break;
            
        // Add more event handlers as needed
    }
}

/**
 * Update the panel state
 */
void panel_update(Panel *panel) {
    if (!panel || !panel->running) return;
    
    // Update clock every second
    time_t current_time;
    time(&current_time);
    if (current_time != panel->last_time) {
        update_clock(panel);
        panel->last_time = current_time;
    }
    
    // Handle auto-hide
    if (panel->config.auto_hide) {
        // TODO: Implement auto-hide logic
    }
}

/**
 * Render the panel
 */
void panel_render(Panel *panel) {
    if (!panel || !panel->running || !panel->visible) return;
    
    // Clear the panel
    XClearWindow(panel->display, panel->window);
    
    // Draw background
    GC gc = XCreateGC(panel->display, panel->window, 0, NULL);
    XSetForeground(panel->display, gc, panel->bg_color);
    XFillRectangle(panel->display, panel->window, gc, 0, 0, panel->width, panel->height);
    XFreeGC(panel->display, gc);
    
    // Draw tasks
    for (int i = 0; i < panel->num_tasks; i++) {
        render_task(panel, i);
    }
    
    // Draw clock if enabled
    if (panel->config.show_clock) {
        // TODO: Draw clock
    }
    
    // Draw system tray if enabled
    if (panel->config.show_system_tray) {
        // TODO: Draw system tray
    }
    
    // Flush the display
    XFlush(panel->display);
}

/**
 * Clean up panel resources
 */
void panel_cleanup(Panel *panel) {
    if (!panel || !panel->running) return;
    
    // Free tasks
    for (int i = 0; i < panel->num_tasks; i++) {
        free(panel->tasks[i].title);
    }
    free(panel->tasks);
    
    // Destroy the window
    if (panel->window) {
        XDestroyWindow(panel->display, panel->window);
    }
    
    // Reset panel state
    panel->running = false;
    panel->window = 0;
    panel->num_tasks = 0;
    panel->max_tasks = 0;
    panel->tasks = NULL;
}

// Event handlers

static void handle_expose(Panel *panel, XExposeEvent *ev) {
    if (ev->count > 0) return; // Only handle the last expose event
    panel_render(panel);
}

static void handle_button_press(Panel *panel, XButtonEvent *ev) {
    // Forward to task click handler
    panel_handle_task_click(panel, ev->x, ev->y, ev->button);
}

static void handle_motion_notify(Panel *panel, XMotionEvent *ev) {
    // TODO: Handle hover effects
}

static void handle_enter_notify(Panel *panel, XCrossingEvent *ev) {
    if (panel->config.auto_hide) {
        // Show panel on enter
        panel->visible = true;
        XMapRaised(panel->display, panel->window);
    }
}

static void handle_leave_notify(Panel *panel, XCrossingEvent *ev) {
    if (panel->config.auto_hide) {
        // Only hide if we're leaving to a window that's not a child
        if (ev->mode == NotifyNormal) {
            // TODO: Start hide timer
        }
    }
}

// Helper functions

static void update_clock(Panel *panel) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    
    // Format time string
    strftime(panel->time_str, sizeof(panel->time_str), "%H:%M", tm);
    
    // Redraw clock area if visible
    if (panel->config.show_clock && panel->visible) {
        // TODO: Redraw only the clock area
        panel_render(panel);
    }
}
