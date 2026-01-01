#include "retrowave/workspace.h"
#include "retrowave/workspace_indicator.h"
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Navigation state
typedef struct {
    bool navigation_active;
    Window navigation_window;
    int preview_workspace;
    bool preview_mode;
} NavigationState;

static NavigationState nav_state = {0};

// Create workspace navigation overlay
bool workspace_navigation_create(Display *display, Window root, int screen_width, int screen_height) {
    if (!display || root == None) return false;
    
    // Create navigation overlay window
    nav_state.navigation_window = XCreateSimpleWindow(display, root, 0, 0, 
                                                    screen_width, screen_height, 0,
                                                    0x000000, 0x000000);
    
    if (nav_state.navigation_window == None) return false;
    
    // Set window properties
    XSetWindowAttributes attr;
    attr.override_redirect = True; // Override window manager
    attr.background_pixel = 0x000000;
    attr.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask;
    
    XChangeWindowAttributes(display, nav_state.navigation_window, 
                           CWOverrideRedirect | CWBackPixel | CWEventMask,
                           &attr);
    
    // Set window type to dock
    Atom window_type = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    Atom dock_type = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DOCK", False);
    XChangeProperty(display, nav_state.navigation_window, window_type, XA_ATOM, 32,
                    PropModeReplace, (unsigned char*)&dock_type, 1);
    
    // Initialize state
    nav_state.navigation_active = false;
    nav_state.preview_workspace = -1;
    nav_state.preview_mode = false;
    
    return true;
}

// Start workspace navigation mode
void workspace_navigation_start(Display *display, WorkspaceManager *wsm, int screen_width, int screen_height) {
    if (!display || !wsm || nav_state.navigation_window == None) return;
    
    // Set navigation state
    nav_state.navigation_active = true;
    nav_state.preview_workspace = wsm->current_workspace;
    nav_state.preview_mode = false;
    
    // Show navigation overlay
    XMapWindow(display, nav_state.navigation_window);
    XRaiseWindow(display, nav_state.navigation_window);
    
    // Draw initial navigation view
    workspace_navigation_draw(display, wsm, screen_width, screen_height);
    
    // Grab keyboard input
    XGrabKeyboard(display, nav_state.navigation_window, False, GrabModeAsync, 
                  GrabModeAsync, CurrentTime);
    
    XFlush(display);
}

// Stop workspace navigation mode
void workspace_navigation_stop(Display *display, WorkspaceManager *wsm) {
    if (!display || !wsm) return;
    
    // Ungrab keyboard
    XUngrabKeyboard(display, CurrentTime);
    
    // Hide navigation overlay
    XUnmapWindow(display, nav_state.navigation_window);
    
    // If we were in preview mode and switched workspaces, update the actual workspace
    if (nav_state.preview_mode && nav_state.preview_workspace != wsm->current_workspace) {
        workspace_switch_to(wsm, nav_state.preview_workspace);
    }
    
    // Reset state
    nav_state.navigation_active = false;
    nav_state.preview_workspace = -1;
    nav_state.preview_mode = false;
    
    XFlush(display);
}

// Draw workspace navigation overlay
void workspace_navigation_draw(Display *display, WorkspaceManager *wsm, int screen_width, int screen_height) {
    if (!display || !wsm || nav_state.navigation_window == None) return;
    
    GC gc = XCreateGC(display, nav_state.navigation_window, 0, NULL);
    
    // Clear the window with semi-transparent background
    XSetForeground(display, gc, 0x1A1A1A);
    XFillRectangle(display, nav_state.navigation_window, gc, 0, 0, screen_width, screen_height);
    
    // Calculate workspace grid layout
    int grid_cols = 4;
    int grid_rows = (wsm->num_workspaces + grid_cols - 1) / grid_cols;
    
    int workspace_width = 200;
    int workspace_height = 150;
    int workspace_spacing = 20;
    
    int grid_width = grid_cols * workspace_width + (grid_cols - 1) * workspace_spacing;
    int grid_height = grid_rows * workspace_height + (grid_rows - 1) * workspace_spacing;
    
    int start_x = (screen_width - grid_width) / 2;
    int start_y = (screen_height - grid_height) / 2;
    
    // Draw each workspace
    for (int i = 0; i < wsm->num_workspaces; i++) {
        int row = i / grid_cols;
        int col = i % grid_cols;
        
        int x = start_x + col * (workspace_width + workspace_spacing);
        int y = start_y + row * (workspace_height + workspace_spacing);
        
        // Set colors based on state
        if (i == nav_state.preview_workspace) {
            // Preview workspace - bright highlight
            XSetForeground(display, gc, 0x00FF7F);
            XFillRectangle(display, nav_state.navigation_window, gc, 
                          x - 2, y - 2, workspace_width + 4, workspace_height + 4);
            
            XSetForeground(display, gc, 0x2A2A2A);
            XFillRectangle(display, nav_state.navigation_window, gc, 
                          x, y, workspace_width, workspace_height);
            
            XSetForeground(display, gc, 0x00FF7F);
        } else if (i == wsm->current_workspace) {
            // Current workspace - normal highlight
            XSetForeground(display, gc, 0x4A4A4A);
            XFillRectangle(display, nav_state.navigation_window, gc, 
                          x, y, workspace_width, workspace_height);
            
            XSetForeground(display, gc, 0xFFFFFF);
        } else if (wsm->workspaces[i].num_windows > 0) {
            // Has windows - gray
            XSetForeground(display, gc, 0x3A3A3A);
            XFillRectangle(display, nav_state.navigation_window, gc, 
                          x, y, workspace_width, workspace_height);
            
            XSetForeground(display, gc, 0xCCCCCC);
        } else {
            // Empty - dark gray
            XSetForeground(display, gc, 0x2A2A2A);
            XFillRectangle(display, nav_state.navigation_window, gc, 
                          x, y, workspace_width, workspace_height);
            
            XSetForeground(display, gc, 0x888888);
        }
        
        // Draw workspace border
        XDrawRectangle(display, nav_state.navigation_window, gc, 
                      x, y, workspace_width, workspace_height);
        
        // Draw workspace name
        XDrawString(display, nav_state.navigation_window, gc, 
                   x + 10, y + 20, wsm->workspaces[i].name, 
                   strlen(wsm->workspaces[i].name));
        
        // Draw workspace number
        char num_str[4];
        snprintf(num_str, sizeof(num_str), "%d", i + 1);
        XDrawString(display, nav_state.navigation_window, gc, 
                   x + 10, y + 40, num_str, strlen(num_str));
        
        // Draw window count
        if (wsm->workspaces[i].num_windows > 0) {
            char count_str[8];
            snprintf(count_str, sizeof(count_str), "%d windows", wsm->workspaces[i].num_windows);
            XDrawString(display, nav_state.navigation_window, gc, 
                       x + 10, y + 60, count_str, strlen(count_str));
            
            // Draw window icons (simplified representation)
            for (int j = 0; j < wsm->workspaces[i].num_windows && j < 5; j++) {
                int icon_x = x + 10 + j * 15;
                int icon_y = y + 80;
                XFillRectangle(display, nav_state.navigation_window, gc, 
                              icon_x, icon_y, 10, 10);
            }
        }
        
        // Draw preview indicator
        if (i == nav_state.preview_workspace && nav_state.preview_mode) {
            XSetForeground(display, gc, 0xFF0000);
            XDrawString(display, nav_state.navigation_window, gc, 
                       x + workspace_width - 30, y + 20, "PREVIEW", 7);
        }
    }
    
    // Draw instructions
    XSetForeground(display, gc, 0xFFFFFF);
    const char *instructions = "Use arrow keys to navigate, Enter to switch, Escape to cancel";
    XDrawString(display, nav_state.navigation_window, gc, 
               50, screen_height - 50, instructions, strlen(instructions));
    
    XFreeGC(display, gc);
    XFlush(display);
}

// Handle navigation keyboard events
bool workspace_navigation_handle_key(Display *display, WorkspaceManager *wsm, XEvent *event, 
                                   int screen_width, int screen_height) {
    if (!display || !wsm || !event || !nav_state.navigation_active) return false;
    
    if (event->type == KeyPress) {
        KeySym keysym = XLookupKeysym(&event->xkey, 0);
        
        switch (keysym) {
            case XK_Escape:
                workspace_navigation_stop(display, wsm);
                return true;
                
            case XK_Return:
            case XK_KP_Enter:
                // Switch to preview workspace
                if (nav_state.preview_workspace >= 0 && nav_state.preview_workspace < wsm->num_workspaces) {
                    workspace_switch_to(wsm, nav_state.preview_workspace);
                }
                workspace_navigation_stop(display, wsm);
                return true;
                
            case XK_Left:
            case XK_KP_Left:
                // Navigate left
                if (nav_state.preview_workspace > 0) {
                    nav_state.preview_workspace--;
                    nav_state.preview_mode = true;
                    workspace_navigation_draw(display, wsm, screen_width, screen_height);
                }
                return true;
                
            case XK_Right:
            case XK_KP_Right:
                // Navigate right
                if (nav_state.preview_workspace < wsm->num_workspaces - 1) {
                    nav_state.preview_workspace++;
                    nav_state.preview_mode = true;
                    workspace_navigation_draw(display, wsm, screen_width, screen_height);
                }
                return true;
                
            case XK_Up:
            case XK_KP_Up:
                // Navigate up (grid navigation)
                if (nav_state.preview_workspace >= 4) {
                    nav_state.preview_workspace -= 4;
                    nav_state.preview_mode = true;
                    workspace_navigation_draw(display, wsm, screen_width, screen_height);
                }
                return true;
                
            case XK_Down:
            case XK_KP_Down:
                // Navigate down (grid navigation)
                if (nav_state.preview_workspace + 4 < wsm->num_workspaces) {
                    nav_state.preview_workspace += 4;
                    nav_state.preview_mode = true;
                    workspace_navigation_draw(display, wsm, screen_width, screen_height);
                }
                return true;
                
            case XK_1: case XK_2: case XK_3: case XK_4: case XK_5:
            case XK_6: case XK_7: case XK_8: case XK_9:
                // Direct workspace selection
                int workspace_num = keysym - XK_1;
                if (workspace_num < wsm->num_workspaces) {
                    workspace_switch_to(wsm, workspace_num);
                    workspace_navigation_stop(display, wsm);
                }
                return true;
        }
    }
    
    return false;
}

// Check if navigation is active
bool workspace_navigation_is_active(void) {
    return nav_state.navigation_active;
}

// Get preview workspace
int workspace_navigation_get_preview(void) {
    return nav_state.preview_workspace;
}

// Destroy workspace navigation
void workspace_navigation_destroy(Display *display) {
    if (!display) return;
    
    if (nav_state.navigation_window != None) {
        XDestroyWindow(display, nav_state.navigation_window);
        nav_state.navigation_window = None;
    }
    
    // Reset state
    nav_state.navigation_active = false;
    nav_state.preview_workspace = -1;
    nav_state.preview_mode = false;
    
    XFlush(display);
}
