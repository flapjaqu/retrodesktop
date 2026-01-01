// src/panel/panel.c
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xft/Xft.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "retrowave/panel.h"
#include "retrowave/theme.h"

// Panel dimensions
#define PANEL_HEIGHT 32
#define PANEL_ITEM_PADDING 8
#define CLOCK_WIDTH 100

// Initialize the panel
void panel_init(Panel *panel, Display *dpy, Window root, int screen, int width) {
    if (!panel) return;
    
    panel->display = dpy;
    panel->screen = screen;
    panel->width = width;
    panel->height = PANEL_HEIGHT;
    panel->running = true;
    
    // Create the panel window
    panel->window = XCreateSimpleWindow(dpy, root,
                                      0, 0,  // Position (top-left)
                                      width, PANEL_HEIGHT,
                                      0,     // Border width
                                      BlackPixel(dpy, screen),
                                      WhitePixel(dpy, screen));
    
    // Set panel properties
    XSetWindowAttributes attrs;
    attrs.override_redirect = True;  // Don't let the window manager manage this
    XChangeWindowAttributes(dpy, panel->window, CWOverrideRedirect, &attrs);
    
    // Select events
    XSelectInput(dpy, panel->window, ExposureMask | ButtonPressMask);
    
    // Set panel to stay on top
    Atom net_wm_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom net_wm_state_above = XInternAtom(dpy, "_NET_WM_STATE_ABOVE", False);
    
    XEvent e;
    e.xclient.type = ClientMessage;
    e.xclient.serial = 0;
    e.xclient.send_event = True;
    e.xclient.display = dpy;
    e.xclient.window = panel->window;
    e.xclient.message_type = net_wm_state;
    e.xclient.format = 32;
    e.xclient.data.l[0] = 1;  // _NET_WM_STATE_ADD
    e.xclient.data.l[1] = net_wm_state_above;
    e.xclient.data.l[2] = 0;
    e.xclient.data.l[3] = 0;
    e.xclient.data.l[4] = 0;
    
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
    
    // Initialize task list
    panel->tasks = NULL;
    panel->num_tasks = 0;
    
    // Map the panel
    XMapWindow(dpy, panel->window);
    
    // Position at the top of the screen
    XMoveWindow(dpy, panel->window, 0, 0);
    
    // Initial render
    panel_render(panel);
}

// Add a task to the panel
void panel_add_task(Panel *panel, Window window, const char *title) {
    if (!panel || !title) return;
    
    // Check if task already exists
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            // Update existing task
            free(panel->tasks[i].title);
            panel->tasks[i].title = strdup(title);
            panel_render(panel);
            return;
        }
    }
    
    // Add new task
    panel->num_tasks++;
    panel->tasks = realloc(panel->tasks, sizeof(PanelTask) * panel->num_tasks);
    
    PanelTask *task = &panel->tasks[panel->num_tasks - 1];
    task->window = window;
    task->title = strdup(title);
    task->x = 0;
    task->width = 150; // Default width, will be calculated during render
    
    panel_render(panel);
}

// Remove a task from the panel
void panel_remove_task(Panel *panel, Window window) {
    if (!panel || panel->num_tasks == 0) return;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            free(panel->tasks[i].title);
            
            // Shift remaining tasks
            for (int j = i; j < panel->num_tasks - 1; j++) {
                panel->tasks[j] = panel->tasks[j + 1];
            }
            
            panel->num_tasks--;
            panel->tasks = realloc(panel->tasks, sizeof(PanelTask) * panel->num_tasks);
            panel_render(panel);
            return;
        }
    }
}

// Render the panel
void panel_render(Panel *panel) {
    if (!panel) return;
    
    Display *dpy = panel->display;
    Window win = panel->window;
    
    // Create graphics context
    GC gc = XCreateGC(dpy, win, 0, NULL);
    
    // Set panel background
    XSetForeground(dpy, gc, 0x2d2d2d); // Dark gray
    XFillRectangle(dpy, win, gc, 0, 0, panel->width, panel->height);
    
    // Draw clock
    time_t now = time(NULL);
    struct tm *timeinfo = localtime(&now);
    char time_str[9]; // HH:MM:SS + null terminator
    strftime(time_str, sizeof(time_str), "%H:%M:%S", timeinfo);
    
    // Set up Xft for text rendering
    XftDraw *draw = XftDrawCreate(dpy, win,
                                 DefaultVisual(dpy, panel->screen),
                                 DefaultColormap(dpy, panel->screen));
    
    if (draw) {
        XftColor color;
        XRenderColor xr_color = {0xcc, 0xcc, 0xcc, 0xffff}; // Light gray
        XftColorAllocValue(dpy, DefaultVisual(dpy, panel->screen),
                          DefaultColormap(dpy, panel->screen),
                          &xr_color, &color);
        
        XftFont *font = XftFontOpenName(dpy, panel->screen, "monospace-10");
        
        if (font) {
            // Draw clock on the right side
            int clock_x = panel->width - CLOCK_WIDTH + PANEL_ITEM_PADDING;
            XftDrawStringUtf8(draw, &color, font,
                            clock_x, PANEL_HEIGHT / 2 + 4,
                            (FcChar8 *)time_str, strlen(time_str));
            
            // Draw task buttons
            int x = PANEL_ITEM_PADDING;
            for (int i = 0; i < panel->num_tasks; i++) {
                PanelTask *task = &panel->tasks[i];
                
                // Draw task button background
                XSetForeground(dpy, gc, 0x3a3a3a); // Slightly lighter gray
                XFillRectangle(dpy, win, gc, x, 4, 150, PANEL_HEIGHT - 8);
                
                // Draw task title
                XftDrawStringUtf8(draw, &color, font,
                                x + 4, PANEL_HEIGHT / 2 + 4,
                                (FcChar8 *)task->title, strlen(task->title));
                
                // Update task position for click handling
                task->x = x;
                task->width = 150; // Fixed width for now
                
                x += 150 + PANEL_ITEM_PADDING;
            }
            
            XftFontClose(dpy, font);
        }
        
        XftColorFree(dpy, DefaultVisual(dpy, panel->screen),
                    DefaultColormap(dpy, panel->screen), &color);
        XftDrawDestroy(draw);
    }
    
    XFreeGC(dpy, gc);
}

// Handle panel events
void panel_handle_event(Panel *panel, XEvent *ev) {
    if (!panel || !ev) return;
    
    switch (ev->type) {
        case Expose:
            if (ev->xexpose.count == 0) {
                panel_render(panel);
            }
            break;
            
        case ButtonPress:
            // Handle task button clicks
            if (ev->xbutton.window == panel->window) {
                for (int i = 0; i < panel->num_tasks; i++) {
                    PanelTask *task = &panel->tasks[i];
                    if (ev->xbutton.x >= task->x && 
                        ev->xbutton.x <= task->x + task->width) {
                        // Raise and focus the window
                        XRaiseWindow(panel->display, task->window);
                        XSetInputFocus(panel->display, task->window, RevertToPointerRoot, CurrentTime);
                        break;
                    }
                }
            }
            break;
    }
}

// Clean up panel resources
void panel_cleanup(Panel *panel) {
    if (!panel) return;
    
    // Free task titles
    for (int i = 0; i < panel->num_tasks; i++) {
        free(panel->tasks[i].title);
    }
    
    free(panel->tasks);
    XDestroyWindow(panel->display, panel->window);
    
    panel->running = false;
}
