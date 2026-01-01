// src/core/window_events.c
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "retrowave/wm.h"
#include "retrowave/panel.h"

// Forward declarations
void wm_on_window_map(WindowManager *wm, Window window);
void wm_on_window_unmap(WindowManager *wm, Window window);
void wm_on_window_title_change(WindowManager *wm, Window window);
void wm_on_focus_change(WindowManager *wm, Window old_win, Window new_win);
void wm_on_configure_notify(WindowManager *wm, XConfigureEvent *ev);
void wm_on_window_minimize(WindowManager *wm, Window window);
void wm_on_window_restore(WindowManager *wm, Window window);

// Handle MapRequest events
static void handle_map_request(WindowManager *wm, XMapRequestEvent *ev) {
    XWindowAttributes attr;
    XGetWindowAttributes(wm->display, ev->window, &attr);
    
    // Only manage non-override-redirect windows that aren't our own
    if (!attr.override_redirect) {
        // Frame the window
        WindowFrame *frame = malloc(sizeof(WindowFrame));
        if (!frame) return;
        
        // Store window info
        frame->window = ev->window;
        frame->x = attr.x;
        frame->y = attr.y;
        frame->width = attr.width;
        frame->height = attr.height;
        frame->decorated = true;
        frame->focused = false;
        
        // Add window to our window list
        if (wm->num_windows < MAX_WINDOWS) {
            wm->windows[wm->num_windows++] = frame;
            
            // Notify about the new window
            wm_on_window_map(wm, ev->window);
        }
        
        // Select events we're interested in
        XSelectInput(wm->display, ev->window, 
                    SubstructureRedirectMask | SubstructureNotifyMask | 
                    ButtonPressMask | ButtonReleaseMask | PointerMotionMask | 
                    EnterWindowMask | LeaveWindowMask | KeyPressMask | 
                    KeyReleaseMask | FocusChangeMask | PropertyChangeMask |
                    PropertyChangeMask); // For title changes
        
        // Map the window
        XMapWindow(wm->display, ev->window);
    }
}

// Handle ConfigureRequest events
static void handle_configure_request(WindowManager *wm, XConfigureRequestEvent *ev) {
    XWindowChanges changes;
    
    changes.x = ev->x;
    changes.y = ev->y;
    changes.width = ev->width;
    changes.height = ev->height;
    changes.border_width = ev->border_width;
    changes.sibling = ev->above;
    changes.stack_mode = ev->detail;
    
    XConfigureWindow(wm->display, ev->window, ev->value_mask, &changes);
    
    // Notify about the configuration change
    XEvent event;
    XConfigureEvent *cev = &event.xconfigure;
    cev->type = ConfigureNotify;
    cev->window = ev->window;
    cev->x = ev->x;
    cev->y = ev->y;
    cev->width = ev->width;
    cev->height = ev->height;
    cev->border_width = ev->border_width;
    cev->above = ev->above;
    cev->override_redirect = False;
    
    XSendEvent(wm->display, ev->window, False, StructureNotifyMask, &event);
}

// Handle ButtonPress events
static void handle_button_press(WindowManager *wm, XButtonEvent *ev) {
    // Find which window was clicked
    for (int i = 0; i < wm->num_windows; i++) {
        if (wm->windows[i]->window == ev->window) {
            // Handle window operations based on button and location
            if (ev->button == Button1) {
                // Left click - focus window and start move/resize
                wm_focus_window(wm, wm->windows[i]);
                
                // If clicked on titlebar, start move
                if (ev->y < 20) { // Titlebar height
                    XRaiseWindow(wm->display, wm->windows[i]->window);
                    XGrabPointer(wm->display, wm->windows[i]->window, True,
                               ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                               GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
                    wm->drag_start_x = ev->x_root;
                    wm->drag_start_y = ev->y_root;
                    wm->drag_window = wm->windows[i];
                }
            }
            break;
        }
    }
}

// Handle MotionNotify events
static void handle_motion_notify(WindowManager *wm, XMotionEvent *ev) {
    if (wm->drag_window) {
        // Move the window
        int dx = ev->x_root - wm->drag_start_x;
        int dy = ev->y_root - wm->drag_start_y;
        
        wm->drag_window->x += dx;
        wm->drag_window->y += dy;
        
        XMoveWindow(wm->display, wm->drag_window->window, 
                   wm->drag_window->x, wm->drag_window->y);
        
        wm->drag_start_x = ev->x_root;
        wm->drag_start_y = ev->y_root;
    }
}

// Handle ButtonRelease events
static void handle_button_release(WindowManager *wm, XButtonEvent *ev) {
    if (wm->drag_window) {
        XUngrabPointer(wm->display, CurrentTime);
        wm->drag_window = NULL;
    }
}

// Handle PropertyNotify events
static void handle_property_notify(WindowManager *wm, XPropertyEvent *ev) {
    if (ev->atom == XA_WM_NAME || ev->atom == XInternAtom(wm->display, "_NET_WM_NAME", False)) {
        // Window title changed
        wm_on_window_title_change(wm, ev->window);
    }
    // Add handling for other property changes as needed
}

// Handle FocusIn events
static void handle_focus_in(WindowManager *wm, XFocusInEvent *ev) {
    if (wm->focused_window != None) {
        Window old_focus = wm->focused_window;
        wm->focused_window = ev->window;
        wm_on_focus_change(wm, old_focus, ev->window);
    } else {
        wm->focused_window = ev->window;
        wm_on_focus_change(wm, None, ev->window);
    }
}

// Handle UnmapNotify events
static void handle_unmap_notify(WindowManager *wm, XUnmapEvent *ev) {
    // Check if this is a window we're managing
    for (int i = 0; i < wm->num_windows; i++) {
        if (wm->windows[i] && wm->windows[i]->window == ev->window) {
            // Notify about window unmap
            wm_on_window_unmap(wm, ev->window);
            
            // If this window was focused, clear the focus
            if (wm->focused_window == ev->window) {
                wm_on_focus_change(wm, ev->window, None);
                wm->focused_window = None;
            }
            
            // Free the window frame
            free(wm->windows[i]);
            
            // Remove from window list
            for (int j = i; j < wm->num_windows - 1; j++) {
                wm->windows[j] = wm->windows[j + 1];
            }
            wm->num_windows--;
            break;
        }
    }
}

// Main event loop
void wm_run(WindowManager *wm) {
    XEvent ev;
    
    while (wm->running) {
        XNextEvent(wm->display, &ev);
        
        switch (ev.type) {
            case MapRequest:
                handle_map_request(wm, &ev.xmaprequest);
                break;
                
            case ConfigureRequest:
                handle_configure_request(wm, &ev.xconfigurerequest);
                break;
                
            case ConfigureNotify:
                wm_on_configure_notify(wm, &ev.xconfigure);
                break;
                
            case ButtonPress:
                handle_button_press(wm, &ev.xbutton);
                break;
                
            case MotionNotify:
                handle_motion_notify(wm, &ev.xmotion);
                break;
                
            case ButtonRelease:
                handle_button_release(wm, &ev.xbutton);
                break;
                
            case PropertyNotify:
                handle_property_notify(wm, &ev.xproperty);
                break;
                
            case FocusIn:
                handle_focus_in(wm, &ev.xfocus);
                break;
                
            case UnmapNotify:
                handle_unmap_notify(wm, &ev.xunmap);
                break;
                
            // Add more event handlers as needed
                
            default:
                // Handle other events
                if (wm->panel.running) {
                    // Let the panel handle the event if it's running
                    panel_handle_event(&wm->panel, &ev);
                }
                break;
        }
    }
}
