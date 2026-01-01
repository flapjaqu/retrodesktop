#include "retrowave/workspace.h"
#include "retrowave/theme.h"
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Workspace indicator window
static Window indicator_window = None;
static bool indicator_visible = false;

// Create workspace indicator window
bool workspace_indicator_create(Display *display, Window root, int x, int y) {
    if (!display || root == None) return false;
    
    // Create indicator window
    indicator_window = XCreateSimpleWindow(display, root, x, y, 200, 40, 2,
                                         0x000000, 0x2A2A2A);
    
    if (indicator_window == None) return false;
    
    // Set window properties
    XSetWindowAttributes attr;
    attr.override_redirect = True; // Override window manager
    attr.background_pixel = 0x2A2A2A;
    attr.border_pixel = 0x000000;
    attr.event_mask = ExposureMask | StructureNotifyMask;
    
    XChangeWindowAttributes(display, indicator_window, 
                           CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWEventMask,
                           &attr);
    
    // Set window type to dock
    Atom window_type = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    Atom dock_type = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DOCK", False);
    XChangeProperty(display, indicator_window, window_type, XA_ATOM, 32,
                    PropModeReplace, (unsigned char*)&dock_type, 1);
    
    // Map the window
    XMapWindow(display, indicator_window);
    XFlush(display);
    
    return true;
}

// Update workspace indicator display
void workspace_indicator_update(Display *display, WorkspaceManager *wsm) {
    if (!display || !wsm || indicator_window == None) return;
    
    GC gc = XCreateGC(display, indicator_window, 0, NULL);
    
    // Clear the window
    XSetForeground(display, gc, 0x2A2A2A);
    XFillRectangle(display, indicator_window, gc, 0, 0, 200, 40);
    
    // Draw workspace indicators
    int workspace_size = 30;
    int workspace_spacing = 10;
    int start_x = 10;
    
    for (int i = 0; i < wsm->num_workspaces; i++) {
        int x = start_x + i * (workspace_size + workspace_spacing);
        
        // Set color based on state
        if (i == wsm->current_workspace) {
            XSetForeground(display, gc, 0x00FF7F); // Active workspace - green
        } else if (wsm->workspaces[i].num_windows > 0) {
            XSetForeground(display, gc, 0x4A4A4A); // Has windows - gray
        } else {
            XSetForeground(display, gc, 0x1A1A1A); // Empty - dark gray
        }
        
        // Draw workspace rectangle
        XFillRectangle(display, indicator_window, gc, x, 5, workspace_size, 30);
        
        // Draw workspace number
        XSetForeground(display, gc, 0xFFFFFF);
        char num_str[3];
        snprintf(num_str, sizeof(num_str), "%d", i + 1);
        
        // Center the number
        int text_width = XTextWidth(XLoadQueryFont(display, "fixed"), num_str, strlen(num_str));
        int text_x = x + (workspace_size - text_width) / 2;
        int text_y = 25;
        
        XDrawString(display, indicator_window, gc, text_x, text_y, num_str, strlen(num_str));
        
        // Draw window count if any windows exist
        if (wsm->workspaces[i].num_windows > 0) {
            char count_str[4];
            snprintf(count_str, sizeof(count_str), "%d", wsm->workspaces[i].num_windows);
            
            XSetForeground(display, gc, 0x00FF7F);
            XDrawString(display, indicator_window, gc, x + 2, 35, count_str, strlen(count_str));
        }
    }
    
    XFreeGC(display, gc);
    XFlush(display);
}

// Show workspace indicator
void workspace_indicator_show(Display *display, WorkspaceManager *wsm) {
    if (!display || !wsm || indicator_window == None) return;
    
    // Update the display
    workspace_indicator_update(display, wsm);
    
    // Show the window
    XMapWindow(display, indicator_window);
    XRaiseWindow(display, indicator_window);
    XFlush(display);
    
    indicator_visible = true;
}

// Hide workspace indicator
void workspace_indicator_hide(Display *display) {
    if (!display || indicator_window == None) return;
    
    XUnmapWindow(display, indicator_window);
    XFlush(display);
    
    indicator_visible = false;
}

// Check if indicator is visible
bool workspace_indicator_is_visible(void) {
    return indicator_visible;
}

// Destroy workspace indicator
void workspace_indicator_destroy(Display *display) {
    if (!display || indicator_window == None) return;
    
    XDestroyWindow(display, indicator_window);
    indicator_window = None;
    indicator_visible = false;
    
    XFlush(display);
}

// Move workspace indicator to new position
void workspace_indicator_move(Display *display, int x, int y) {
    if (!display || indicator_window == None) return;
    
    XMoveWindow(display, indicator_window, x, y);
    XFlush(display);
}

// Handle workspace indicator events
bool workspace_indicator_handle_event(Display *display, XEvent *event, WorkspaceManager *wsm) {
    if (!display || !event || !wsm || indicator_window == None) return false;
    
    switch (event->type) {
        case Expose:
            if (event->xexpose.window == indicator_window) {
                workspace_indicator_update(display, wsm);
                return true;
            }
            break;
            
        case ButtonPress:
            if (event->xbutton.window == indicator_window) {
                // Handle click on workspace indicator
                int workspace_size = 30;
                int workspace_spacing = 10;
                int start_x = 10;
                
                for (int i = 0; i < wsm->num_workspaces; i++) {
                    int x = start_x + i * (workspace_size + workspace_spacing);
                    
                    if (event->xbutton.x >= x && event->xbutton.x < x + workspace_size) {
                        // Switch to clicked workspace
                        workspace_switch_to(wsm, i);
                        return true;
                    }
                }
            }
            break;
    }
    
    return false;
}
