#include "retrowave/tray.h"
#include "retrowave/theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// System tray opcode messages
#define SYSTEM_TRAY_REQUEST_DOCK  0
#define SYSTEM_TRAY_BEGIN_MESSAGE 1
#define SYSTEM_TRAY_CANCEL_MESSAGE 2

// Initialize system tray
bool tray_init(SystemTray *tray, Display *display, Window root, int screen) {
    if (!tray || !display) {
        return false;
    }
    
    memset(tray, 0, sizeof(SystemTray));
    tray->display = display;
    tray->root = root;
    tray->screen = screen;
    
    // Set tray properties
    tray->x = 10;
    tray->y = 10;
    tray->width = 400;
    tray->height = 24;
    tray->icon_size = 22;
    tray->spacing = 2;
    
    // Initialize atoms
    tray->net_system_tray_opcode = XInternAtom(display, "_NET_SYSTEM_TRAY_OPCODE", False);
    tray->net_system_tray_message_data = XInternAtom(display, "_NET_SYSTEM_TRAY_MESSAGE_DATA", False);
    tray->net_system_tray_selection = XInternAtom(display, "_NET_SYSTEM_TRAY_S%d", False);
    tray->net_wm_pid = XInternAtom(display, "_NET_WM_PID", False);
    tray->manager = XInternAtom(display, "MANAGER", False);
    
    // Create selection atom for current screen
    char selection_name[64];
    snprintf(selection_name, sizeof(selection_name), "_NET_SYSTEM_TRAY_S%d", screen);
    tray->selection_atom = XInternAtom(display, selection_name, False);
    
    // Create tray window
    XSetWindowAttributes attrs;
    attrs.background_pixel = theme_get_color(display, "#2a2a2a");
    attrs.border_pixel = theme_get_color(display, "#ff6b35");
    attrs.event_mask = StructureNotifyMask | SubstructureNotifyMask | 
                       ExposureMask | ButtonPressMask | ButtonReleaseMask;
    
    tray->tray_window = XCreateWindow(display, root,
                                      tray->x, tray->y, tray->width, tray->height, 2,
                                      DefaultDepth(display, screen),
                                      InputOutput, DefaultVisual(display, screen),
                                      CWBackPixel | CWBorderPixel | CWEventMask,
                                      &attrs);
    
    if (!tray->tray_window) {
        return false;
    }
    
    // Set window properties
    char tray_name[] = "RetroDesktop System Tray";
    XStoreName(display, tray->tray_window, tray_name);
    
    // Set PID property
    pid_t pid = getpid();
    XChangeProperty(display, tray->tray_window, tray->net_wm_pid,
                   XA_CARDINAL, 32, PropModeReplace, (unsigned char*)&pid, 1);
    
    // Become selection owner
    XSetSelectionOwner(display, tray->selection_atom, tray->tray_window, CurrentTime);
    if (XGetSelectionOwner(display, tray->selection_atom) != tray->tray_window) {
        printf("Failed to become system tray selection owner\n");
        XDestroyWindow(display, tray->tray_window);
        return false;
    }
    
    // Send MANAGER selection notification
    XEvent event;
    event.xclient.type = ClientMessage;
    event.xclient.window = root;
    event.xclient.message_type = tray->manager;
    event.xclient.format = 32;
    event.xclient.data.l[0] = CurrentTime;
    event.xclient.data.l[1] = tray->selection_atom;
    event.xclient.data.l[2] = tray->tray_window;
    event.xclient.data.l[3] = 0;
    event.xclient.data.l[4] = 0;
    XSendEvent(display, root, False, StructureNotifyMask, &event);
    
    // Map tray window
    XMapWindow(display, tray->tray_window);
    
    printf("System tray initialized on screen %d\n", screen);
    return true;
}

// Cleanup system tray
void tray_cleanup(SystemTray *tray) {
    if (!tray) return;
    
    // Clear all icons
    for (int i = 0; i < tray->num_icons; i++) {
        if (tray->icons[i].name) {
            free(tray->icons[i].name);
        }
        if (tray->icons[i].tooltip) {
            free(tray->icons[i].tooltip);
        }
    }
    
    if (tray->tray_window) {
        XDestroyWindow(tray->display, tray->tray_window);
    }
    
    memset(tray, 0, sizeof(SystemTray));
}

// Find tray icon by window
static TrayIcon* tray_find_icon(SystemTray *tray, Window window) {
    for (int i = 0; i < tray->num_icons; i++) {
        if (tray->icons[i].window == window || tray->icons[i].icon_window == window) {
            return &tray->icons[i];
        }
    }
    return NULL;
}

// Update tray layout
void tray_update_layout(SystemTray *tray) {
    if (!tray) return;
    
    int x = tray->spacing;
    int y = tray->spacing;
    
    for (int i = 0; i < tray->num_icons; i++) {
        TrayIcon *icon = &tray->icons[i];
        if (icon->visible) {
            icon->x = x;
            icon->y = y;
            
            // Move icon window
            if (icon->icon_window) {
                XMoveWindow(tray->display, icon->icon_window,
                           tray->x + x, tray->y + y);
            }
            
            x += tray->icon_size + tray->spacing;
            
            // Wrap to next row if needed
            if (x + tray->icon_size > tray->width) {
                x = tray->spacing;
                y += tray->icon_size + tray->spacing;
            }
        }
    }
    
    // Update tray height if needed
    int needed_height = y + tray->icon_size + tray->spacing;
    if (needed_height != tray->height) {
        tray->height = needed_height;
        XResizeWindow(tray->display, tray->tray_window, tray->width, tray->height);
    }
}

// Handle tray events
void tray_handle_event(SystemTray *tray, XEvent *event) {
    if (!tray || !event) return;
    
    switch (event->type) {
        case ClientMessage:
            if (event->xclient.message_type == tray->net_system_tray_opcode) {
                long opcode = event->xclient.data.l[1];
                
                switch (opcode) {
                    case SYSTEM_TRAY_REQUEST_DOCK: {
                        Window icon_window = event->xclient.data.l[2];
                        tray_add_icon(tray, icon_window, "Tray Icon");
                        break;
                    }
                    case SYSTEM_TRAY_BEGIN_MESSAGE:
                        // Handle message
                        break;
                    case SYSTEM_TRAY_CANCEL_MESSAGE:
                        // Handle message cancellation
                        break;
                }
            }
            break;
            
        case DestroyNotify:
            // Remove icon if it was destroyed
            tray_remove_icon(tray, event->xdestroywindow.window);
            break;
            
        case ButtonPress:
            // Handle icon clicks
            {
                TrayIcon *icon = tray_find_icon(tray, event->xbutton.window);
                if (icon) {
                    icon->button_pressed = true;
                    icon->last_click_time = event->xbutton.time;
                    
                    // Send click message to icon
                    tray_send_message(tray, icon->window, 0, 
                                    event->xbutton.button, 
                                    event->xbutton.x, 
                                    event->xbutton.y);
                }
            }
            break;
            
        case ButtonRelease:
            // Handle button release
            {
                TrayIcon *icon = tray_find_icon(tray, event->xbutton.window);
                if (icon) {
                    icon->button_pressed = false;
                }
            }
            break;
            
        case Expose:
            // Redraw tray
            tray_draw(tray);
            break;
    }
}

// Add tray icon
bool tray_add_icon(SystemTray *tray, Window icon_window, const char *name) {
    if (!tray || !icon_window || tray->num_icons >= MAX_TRAY_ICONS) {
        return false;
    }
    
    // Check if icon already exists
    if (tray_find_icon(tray, icon_window)) {
        return false;
    }
    
    TrayIcon *icon = &tray->icons[tray->num_icons++];
    memset(icon, 0, sizeof(TrayIcon));
    
    icon->window = icon_window;
    icon->icon_window = icon_window;
    icon->width = tray->icon_size;
    icon->height = tray->icon_size;
    icon->visible = true;
    
    if (name) {
        icon->name = strdup(name);
    }
    
    // Get window size
    XWindowAttributes attrs;
    if (XGetWindowAttributes(tray->display, icon_window, &attrs)) {
        icon->width = attrs.width;
        icon->height = attrs.height;
    }
    
    // Reparent icon to tray
    XReparentWindow(tray->display, icon_window, tray->tray_window, 0, 0);
    
    // Update layout
    tray_update_layout(tray);
    
    printf("Added tray icon: %s (window: %lu)\n", name ? name : "Unknown", icon_window);
    return true;
}

// Remove tray icon
void tray_remove_icon(SystemTray *tray, Window icon_window) {
    if (!tray) return;
    
    for (int i = 0; i < tray->num_icons; i++) {
        if (tray->icons[i].window == icon_window || tray->icons[i].icon_window == icon_window) {
            if (tray->icons[i].name) {
                free(tray->icons[i].name);
            }
            if (tray->icons[i].tooltip) {
                free(tray->icons[i].tooltip);
            }
            
            // Shift remaining icons
            for (int j = i; j < tray->num_icons - 1; j++) {
                tray->icons[j] = tray->icons[j + 1];
            }
            tray->num_icons--;
            
            tray_update_layout(tray);
            printf("Removed tray icon (window: %lu)\n", icon_window);
            break;
        }
    }
}

// Draw tray
void tray_draw(SystemTray *tray) {
    if (!tray) return;
    
    // Clear tray background
    XClearWindow(tray->display, tray->tray_window);
    
    // Draw tray border
    GC gc = XCreateGC(tray->display, tray->tray_window, 0, NULL);
    XSetForeground(tray->display, gc, theme_get_color(tray->display, "#ff6b35"));
    XDrawRectangle(tray->display, tray->tray_window, gc, 0, 0, 
                   tray->width - 1, tray->height - 1);
    XFreeGC(tray->display, gc);
}

// Show/hide tray
void tray_set_visible(SystemTray *tray, bool visible) {
    if (!tray || !tray->tray_window) return;
    
    if (visible) {
        XMapWindow(tray->display, tray->tray_window);
    } else {
        XUnmapWindow(tray->display, tray->tray_window);
    }
}

// Check if tray is available
bool tray_available(SystemTray *tray) {
    return tray && tray->tray_window && tray->selection_atom != None;
}

// Send message to tray icon
void tray_send_message(SystemTray *tray, Window icon_window, long message_type, 
                     long data1, long data2, long data3) {
    if (!tray || !icon_window) return;
    
    XEvent event;
    event.xclient.type = ClientMessage;
    event.xclient.window = icon_window;
    event.xclient.message_type = tray->net_system_tray_message_data;
    event.xclient.format = 32;
    event.xclient.data.l[0] = CurrentTime;
    event.xclient.data.l[1] = message_type;
    event.xclient.data.l[2] = data1;
    event.xclient.data.l[3] = data2;
    event.xclient.data.l[4] = data3;
    
    XSendEvent(tray->display, icon_window, False, NoEventMask, &event);
}
