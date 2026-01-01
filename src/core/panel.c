#include "retrowave/panel.h"
// #include "retrowave/launcher.h"  // File doesn't exist yet
#include "retrowave/tray.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>
#include <X11/Xft/Xft.h>
#include <X11/Xatom.h>
#include <sys/time.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/wait.h>

// Default panel configuration
#define DEFAULT_PANEL_HEIGHT 48
#define DEFAULT_ICON_SIZE 32
#define DEFAULT_ITEM_PADDING 8
#define DEFAULT_CORNER_RADIUS 8
#define AUTO_HIDE_DELAY 500  // ms

// Animation constants
#define ANIMATION_DURATION 200  // ms
#define HOVER_ANIMATION_DURATION 150  // ms

// Default colors (dark theme)
#define PANEL_BG_COLOR 0x1E1E2E
#define PANEL_FG_COLOR 0xCDD6F4
#define PANEL_ACTIVE_COLOR 0x89B4FA
#define PANEL_HOVER_COLOR 0x45475A

// Taskbar item minimum and maximum sizes
#define TASKBAR_ITEM_MIN_WIDTH 100
#define TASKBAR_ITEM_MAX_WIDTH 200
#define TASKBAR_ITEM_HEIGHT 40

// Component dimensions
#define WORKSPACE_INDICATOR_WIDTH 120
#define CLOCK_WIDTH 120
#define APP_LAUNCHER_SIZE 40

// Double click time in milliseconds
#define DOUBLE_CLICK_TIME 300

// Forward declarations
static void create_panel_window(Panel *panel);
static void create_components(Panel *panel);
static void update_panel_geometry(Panel *panel);
static void draw_panel_background(Panel *panel);
static void update_taskbar_items_geometry(Panel *panel);
static TaskbarItem* find_taskbar_item(Panel *panel, Window window);
static void free_taskbar_item(TaskbarItem *item);
void panel_handle_taskbar_double_click(Panel *panel, Window window);
void panel_draw_rounded_rect(Display *dpy, Drawable d, GC gc, int x, int y, 
                            unsigned int width, unsigned int height, 
                            unsigned int radius, bool filled);
void panel_draw_icon(Display *dpy, Drawable d, GC gc, const char *icon_name, 
                    int x, int y, int size);

// Global variables for double click detection
static Window last_clicked_window = None;
static struct timeval last_click_time = {0};

// Default panel configuration
static PanelConfig default_panel_config = {
    .height = DEFAULT_PANEL_HEIGHT,
    .item_padding = DEFAULT_ITEM_PADDING,
    .icon_size = DEFAULT_ICON_SIZE,
    .corner_radius = DEFAULT_CORNER_RADIUS,
    .show_icons = true,
    .show_text = true,
    .auto_hide = false,
    .auto_hide_delay = AUTO_HIDE_DELAY,
    .always_on_top = true
};

// Helper function to launch an application
static void launch_application(const char *command, void *data) {
    // Fork and execute the command
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        setsid();
        execl("/bin/sh", "sh", "-c", command, (char *)NULL);
        _exit(EXIT_FAILURE); // Only reached if exec fails
    } else if (pid > 0) {
        // Parent process - don't wait for child
        waitpid(pid, NULL, WNOHANG);
    }
}

// Initialize panel
bool panel_init(Panel *panel, Display *dpy, Window root, int screen_width, int screen_height) {
    if (!panel || !dpy) return false;
    
    // Initialize panel structure
    memset(panel, 0, sizeof(Panel));
    
    panel->display = dpy;
    panel->root = root;
    panel->width = screen_width;
    panel->height = default_panel_config.height;
    panel->x = 0;
    panel->y = screen_height - default_panel_config.height;
    panel->visible = true;
    panel->auto_hidden = false;
    
    // Set default colors
    panel->bg_color = PANEL_BG_COLOR;
    panel->fg_color = PANEL_FG_COLOR;
    panel->active_color = PANEL_ACTIVE_COLOR;
    panel->hover_color = PANEL_HOVER_COLOR;
    
    // Initialize system tray
    panel->tray = malloc(sizeof(SystemTray));
    if (!tray_init(panel->tray, panel->display, panel->root, DefaultScreen(panel->display))) {
        fprintf(stderr, "Failed to initialize system tray\n");
        free(panel->tray);
        panel->tray = NULL;
    }
    
    // Initialize Xft colors
    Colormap cmap = DefaultColormap(dpy, DefaultScreen(dpy));
    XftColorAllocValue(dpy, DefaultVisual(dpy, DefaultScreen(dpy)), 
                      cmap, &(XColor){.pixel = panel->fg_color}, &panel->xft_fg);
    XftColorAllocValue(dpy, DefaultVisual(dpy, DefaultScreen(dpy)), 
                      cmap, &(XColor){.pixel = panel->hover_color}, &panel->xft_hover);
    XftColorAllocValue(dpy, DefaultVisual(dpy, DefaultScreen(dpy)), 
                      cmap, &(XColor){.pixel = panel->active_color}, &panel->xft_active);
    
    // Create graphics context
    XGCValues gcv;
    gcv.foreground = panel->fg_color;
    gcv.background = panel->bg_color;
    gcv.graphics_exposures = False;
    panel->gc = XCreateGC(dpy, panel->window, 
                         GCForeground | GCBackground | GCGraphicsExposures, 
                         &gcv);
    
    // Create Xft drawable
    panel->xft_draw = XftDrawCreate(dpy, panel->window, 
                                   DefaultVisual(dpy, DefaultScreen(dpy)), 
                                   cmap);
    
    // Create launcher menu
    panel->launcher = launcher_menu_create(dpy, root, 0, screen_height - DEFAULT_PANEL_HEIGHT, 
                                         300, 500);
    if (panel->launcher) {
        // Set launcher colors to match panel
        launcher_menu_set_colors(panel->launcher, 
                                panel->bg_color, 
                                panel->fg_color, 
                                panel->hover_color, 
                                panel->active_color);
        
        // Set launcher callback
        launcher_menu_set_app_selected_callback(panel->launcher, launch_application, panel);
    }
    
    // Apply default configuration
    panel_set_config(panel, &default_panel_config);
    
    // Create panel window and components
    create_panel_window(panel);
    create_components(panel);
    
    // Initialize taskbar items array
    panel_init_taskbar(panel);
    
    // Set up event masks
    XSelectInput(panel->display, panel->window, 
                ExposureMask | ButtonPressMask | ButtonReleaseMask |
                PointerMotionMask | EnterWindowMask | LeaveWindowMask);
    
    // Set window manager protocols
    Atom wmDelete = XInternAtom(panel->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(panel->display, panel->window, &wmDelete, 1);
    
    // Set window type to dock
    Atom net_wm_window_type = XInternAtom(panel->display, "_NET_WM_WINDOW_TYPE", False);
    Atom net_wm_window_type_dock = XInternAtom(panel->display, "_NET_WM_WINDOW_TYPE_DOCK", False);
    
    XChangeProperty(panel->display, panel->window, net_wm_window_type,
                   XA_ATOM, 32, PropModeReplace,
                   (unsigned char *)&net_wm_window_type_dock, 1);
    
    // Set strut to reserve space for the panel
    unsigned long strut[12] = {0};
    strut[2] = panel->height;  // Bottom strut
    strut[8] = 0;  // Start X
    strut[9] = panel->width;  // End X
    
    Atom net_wm_strut = XInternAtom(panel->display, "_NET_WM_STRUT_PARTIAL", False);
    XChangeProperty(panel->display, panel->window, net_wm_strut,
                   XA_CARDINAL, 32, PropModeReplace,
                   (unsigned char *)strut, 12);
    
    // Also set the older _NET_WM_STRUT for compatibility
    Atom net_wm_strut_partial = XInternAtom(panel->display, "_NET_WM_STRUT", False);
    XChangeProperty(panel->display, panel->window, net_wm_strut_partial,
                   XA_CARDINAL, 32, PropModeReplace,
                   (unsigned char *)strut, 4);
    
    // Set window state
    Atom net_wm_state = XInternAtom(panel->display, "_NET_WM_STATE", False);
    Atom net_wm_state_sticky = XInternAtom(panel->display, "_NET_WM_STATE_STICKY", False);
    Atom net_wm_state_above = XInternAtom(panel->display, "_NET_WM_STATE_ABOVE", False);
    
    Atom states[2] = {net_wm_state_sticky, net_wm_state_above};
    XChangeProperty(panel->display, panel->window, net_wm_state,
                   XA_ATOM, 32, PropModeReplace,
                   (unsigned char *)states, 2);
    
    // Show the panel
    panel_show(panel);
    
    return true;
}

// Create panel window
static void create_panel_window(Panel *panel) {
    if (!panel) return;
    
    // Create the main panel window
    XSetWindowAttributes attr;
    attr.background_pixel = panel->bg_color;
    attr.border_pixel = 0;
    attr.override_redirect = False;
    attr.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask |
                     PointerMotionMask | EnterWindowMask | LeaveWindowMask;
    
    panel->window = XCreateWindow(panel->display, panel->root,
                                panel->x, panel->y, panel->width, panel->height,
                                0, DefaultDepth(panel->display, DefaultScreen(panel->display)),
                                CopyFromParent, DefaultVisual(panel->display, DefaultScreen(panel->display)),
                                CWBackPixel | CWBorderPixel | CWOverrideRedirect | CWEventMask,
                                &attr);
    
    // Set window class and name
    XStoreName(panel->display, panel->window, "RetroFusion Panel");
    XSetIconName(panel->display, panel->window, "RetroFusion Panel");
    
    // Set window class hint
    XClassHint *class_hint = XAllocClassHint();
    if (class_hint) {
        class_hint->res_name = "retrofusion-panel";
        class_hint->res_class = "RetroFusion";
        XSetClassHint(panel->display, panel->window, class_hint);
        XFree(class_hint);
    }
}

// Create panel components
static void create_components(Panel *panel) {
    if (!panel) return;
    
    // Create app launcher button
    XSetWindowAttributes attrs;
    attrs.background_pixel = panel->bg_color;
    attrs.event_mask = ButtonPressMask | ExposureMask;
    
    panel->app_launcher = XCreateWindow(panel->display, panel->window,
                                      5, 5, 32, 32, 0,
                                      CopyFromParent, InputOutput, CopyFromParent,
                                      CWBackPixel | CWEventMask,
                                      &attrs);
    
    // Create taskbar area
    panel->taskbar = XCreateWindow(panel->display, panel->window,
                                 50, 5, panel->width - 300, 32, 0,
                                 CopyFromParent, InputOutput, CopyFromParent,
                                 CWBackPixel | CWEventMask,
                                 &attrs);
    
    // Create system tray area (right-aligned)
    int tray_width = 200;  // Fixed width for tray area
    int tray_x = panel->width - tray_width - 10;  // 10px from right edge
    
    // Create system tray window
    if (panel->tray) {
        // Position the tray in the panel
        int tray_height = panel->height - 10;  // 5px padding top and bottom
        int tray_y = 5;
        
        // Resize the tray window to fit in the panel
        XMoveResizeWindow(panel->display, panel->tray->tray_window,
                         tray_x, tray_y, tray_width, tray_height);
        
        // Reparent the tray window into our panel
        XReparentWindow(panel->display, panel->tray->tray_window,
                       panel->window, tray_x, tray_y);
        
        // Make sure the tray is visible
        XMapWindow(panel->display, panel->tray->tray_window);
        
        // Update the tray layout
        tray_update_layout(panel->tray);
    }
    
    // Create clock (position to the left of the tray)
    panel->clock = XCreateWindow(panel->display, panel->window,
                               tray_x - 110, 5, 100, 32, 0,
                               CopyFromParent, InputOutput, CopyFromParent,
                               CWBackPixel | CWEventMask,
                               &attrs);
    XSelectInput(panel->display, panel->app_launcher, 
                ExposureMask | ButtonPressMask | EnterWindowMask | LeaveWindowMask);
    XSelectInput(panel->display, panel->taskbar, 
                ExposureMask | ButtonPressMask | ButtonReleaseMask |
                PointerMotionMask | EnterWindowMask | LeaveWindowMask);
    XSelectInput(panel->display, panel->clock, ExposureMask);
    XSelectInput(panel->display, panel->system_tray, ExposureMask);
    
    // Update component geometry
    update_panel_geometry(panel);
}

// Update panel and component geometry
static void update_panel_geometry(Panel *panel) {
    if (!panel) return;
    
    // Update panel size and position
    XMoveResizeWindow(panel->display, panel->window, 
                     panel->x, panel->y, panel->width, panel->height);
    
    // Calculate component positions
    int x = 0;
    
    // Workspace indicator (left side)
    XMoveResizeWindow(panel->display, panel->workspace_indicator,
                     x, 0, WORKSPACE_INDICATOR_WIDTH, panel->height);
    x += WORKSPACE_INDICATOR_WIDTH + panel->config.item_padding;
    
    // App launcher
    int launcher_size = panel->config.icon_size + 8;
    XMoveResizeWindow(panel->display, panel->app_launcher,
                     x, (panel->height - launcher_size) / 2,
                     launcher_size, launcher_size);
    x += launcher_size + panel->config.item_padding;
    
    // Taskbar (takes remaining space between launcher and clock)
    int clock_width = CLOCK_WIDTH;
    int system_tray_width = 100;  // Will be updated based on system tray items
    
    int taskbar_width = panel->width - x - clock_width - system_tray_width - (panel->config.item_padding * 3);
    
    XMoveResizeWindow(panel->display, panel->taskbar,
                     x, 0, taskbar_width, panel->height);
    x += taskbar_width + panel->config.item_padding;
    
    // System tray
    XMoveResizeWindow(panel->display, panel->system_tray,
                     x, 0, system_tray_width, panel->height);
    x += system_tray_width + panel->config.item_padding;
    
    // Clock (right side)
    XMoveResizeWindow(panel->display, panel->clock,
                     x, 0, clock_width, panel->height);
    
    // Update taskbar items geometry
    update_taskbar_items_geometry(panel);
    
    // Redraw the panel
    panel_draw(panel);
}

// Show panel
void panel_show(Panel *panel) {
    if (!panel) return;
    
    if (panel->auto_hidden) {
        // Slide in animation
        int start_y = panel->y + panel->height;
        int end_y = panel->y;
        
        for (int y = start_y; y >= end_y; y -= 4) {
            XMoveWindow(panel->display, panel->window, panel->x, y);
            XFlush(panel->display);
            usleep(1000); // 1ms delay for smooth animation
        }
    }
    
    XMapWindow(panel->display, panel->window);
    XMapSubwindows(panel->display, panel->window);
    XFlush(panel->display);
    
    panel->visible = true;
    panel->auto_hidden = false;
}

// Hide panel
void panel_hide(Panel *panel) {
    if (!panel || !panel->visible) return;
    
    if (panel->config.auto_hide) {
        // Slide out animation
        int start_y = panel->y;
        int end_y = panel->y + panel->height;
        
        for (int y = start_y; y <= end_y; y += 4) {
            XMoveWindow(panel->display, panel->window, panel->x, y);
            XFlush(panel->display);
            usleep(1000); // 1ms delay for smooth animation
        }
        
        XUnmapWindow(panel->display, panel->window);
        panel->auto_hidden = true;
    } else {
        XUnmapWindow(panel->display, panel->window);
        panel->visible = false;
    }
    
    XFlush(panel->display);
}

// Toggle auto-hide for the panel
void panel_toggle_auto_hide(Panel *panel) {
    if (!panel) return;
    
    panel->config.auto_hide = !panel->config.auto_hide;
    
    if (panel->config.auto_hide && panel->visible) {
        panel_hide(panel);
    } else if (!panel->config.auto_hide && panel->auto_hidden) {
        panel_show(panel);
    }
}

// Set panel visibility
void panel_set_visible(Panel *panel, bool visible) {
    if (!panel) return;
    
    if (visible) {
        panel_show(panel);
    } else {
        panel_hide(panel);
    }
}

// Set panel configuration
void panel_set_config(Panel *panel, const PanelConfig *config) {
    if (!panel || !config) return;
    
    // Update panel configuration
    memcpy(&panel->config, config, sizeof(PanelConfig));
    
    // Update panel geometry
    update_panel_geometry(panel);
    
    // Redraw the panel
    panel_draw(panel);
}

// Set launcher click callback
void panel_set_launcher_callback(Panel *panel, void (*callback)(void*), void *data) {
    if (!panel) return;
    
    panel->on_launcher_click = callback;
    panel->launcher_data = data;
}

// Handle events for the panel
void panel_handle_event(Panel *panel, XEvent *event) {
    if (!panel || !event) return;
    
    // Let the launcher menu handle events first if it's visible
    if (panel->launcher && panel->launcher->visible) {
        launcher_menu_handle_event(panel->launcher, event);
        
        // If the event was handled by the launcher, don't process it further
        if (event->type == ButtonPress || event->type == KeyPress) {
            return;
        }
    }
    
    // Let the system tray handle events for its icons
    if (panel->tray) {
        // Check if this event is for a tray icon
        for (int i = 0; i < panel->tray->num_icons; i++) {
            if (event->xany.window == panel->tray->icons[i].window) {
                tray_handle_event(panel->tray, event);
                return;
            }
        }
        
        // Check if this is a client message for the tray
        if (event->type == ClientMessage) {
            if (event->xclient.message_type == panel->tray->manager ||
                event->xclient.message_type == panel->tray->net_system_tray_opcode) {
                tray_handle_event(panel->tray, event);
                return;
            }
        }
    }
    
    switch (event->type) {
        case Expose:
            // Check if this is an expose event for the tray area
            if (panel->tray && event->xexpose.window == panel->tray->tray_window) {
                tray_draw(panel->tray);
            } else {
                panel_handle_expose(panel, event);
            }
            break;
            
        case ButtonPress:
            // If we get here, the click wasn't on the launcher menu or tray
            // Check if it was a click outside the menu (to close it)
            if (panel->launcher && panel->launcher->visible) {
                launcher_menu_hide(panel->launcher);
            } else {
                panel_handle_button_press(panel, event);
            }
            break;
            
        case ConfigureNotify:
            // Handle window configuration changes
            if (panel->tray) {
                tray_update_layout(panel->tray);
            }
            break;
            
        case KeyPress:
            // Handle global key bindings (e.g., Super key to toggle launcher)
            if (event->xkey.keycode == XKeysymToKeycode(panel->display, XK_Super_L) ||
                event->xkey.keycode == XKeysymToKeycode(panel->display, XK_Super_R)) {
                
                if (panel->launcher) {
                    if (panel->launcher->visible) {
                        launcher_menu_hide(panel->launcher);
                    } else {
                        // Position the launcher menu below the panel
                        int x = 0; // Align with left edge of screen
                        int y = panel->y + panel->height;
                        
                        // If the menu would go off the bottom of the screen, open it above the panel
                        int screen_height = DisplayHeight(panel->display, DefaultScreen(panel->display));
                        if (y + 500 > screen_height) { // 500 is the default height
                            y = panel->y - 500;
                            if (y < 0) y = 0;
                        }
                        
                        launcher_menu_set_position(panel->launcher, x, y);
                        launcher_menu_show(panel->launcher);
                    }
                }
            }
            break;
            
        default:
            // Let the tray handle any other events it's interested in
            if (panel->tray) {
                tray_handle_event(panel->tray, event);
            }
            break;
    }
}

// Handle button press events
void panel_handle_button_press(Panel *panel, XEvent *e) {
    if (!panel || !e) return;
    
    // Check if click is on the app launcher button
    if (e->xbutton.window == panel->app_launcher) {
        if (panel->launcher) {
            if (panel->launcher->visible) {
                launcher_menu_hide(panel->launcher);
            } else {
                // Position the launcher menu below the panel
                int x = 0; // Align with left edge of screen
                int y = panel->y + panel->height;
                
                // If the menu would go off the bottom of the screen, open it above the panel
                int screen_height = DisplayHeight(panel->display, DefaultScreen(panel->display));
                if (y + 500 > screen_height) { // 500 is the default height
                    y = panel->y - 500;
                    if (y < 0) y = 0;
                }
                
                launcher_menu_set_position(panel->launcher, x, y);
                launcher_menu_show(panel->launcher);
            }
        } else if (panel->on_launcher_click) {
            panel->on_launcher_click(panel->launcher_data);
        }
        return;
    }
    
    // Check if click is on a taskbar item
    for (int i = 0; i < panel->num_items; i++) {
        TaskbarItem *item = &panel->items[i];
        if (e->xbutton.window == item->button) {
            // Handle single or double click
            struct timeval now;
            gettimeofday(&now, NULL);
            time_t click_time = (now.tv_sec * 1000) + (now.tv_usec / 1000);
            
            if (click_time - item->last_click < DOUBLE_CLICK_TIME) {
                // Double click - maximize/restore
                panel_handle_taskbar_double_click(panel, item->window);
            } else {
                // Single click - focus or restore
                panel_handle_taskbar_click(panel, item->x, item->y);
            }
            
            item->last_click = click_time;
            break;
        }
    }
}

// Draw panel
void panel_draw(Panel *panel) {
    if (!panel) return;
    
    // Draw main panel background
    GC gc = XCreateGC(panel->display, panel->window, 0, NULL);
    XSetForeground(panel->display, gc, panel->bg_color);
    XFillRectangle(panel->display, panel->window, gc, 0, 0, panel->width, panel->height);
    
    // Update components
    panel_update_workspace_indicator(panel);
    panel_update_taskbar(panel);
    panel_update_clock(panel);
    
    XFreeGC(panel->display, gc);
}

// Draw rounded rectangle utility function
void panel_draw_rounded_rect(Display *dpy, Drawable d, GC gc, int x, int y, 
                            unsigned int width, unsigned int height, 
                            unsigned int radius, bool filled) {
    if (radius == 0) {
        if (filled) {
            XFillRectangle(dpy, d, gc, x, y, width, height);
        } else {
            XDrawRectangle(dpy, d, gc, x, y, width, height);
        }
        return;
    }
    
    // Ensure radius is not too large
    if (radius * 2 > width) radius = width / 2;
    if (radius * 2 > height) radius = height / 2;
    
    if (filled) {
        // Draw filled rounded rectangle
        XFillRectangle(dpy, d, gc, x + radius, y, width - 2 * radius, height);
        XFillRectangle(dpy, d, gc, x, y + radius, width, height - 2 * radius);
        
        // Draw corner circles
        XFillArc(dpy, d, gc, x, y, radius * 2, radius * 2, 90 * 64, 90 * 64);
        XFillArc(dpy, d, gc, x + width - 2 * radius, y, radius * 2, radius * 2, 0 * 64, 90 * 64);
        XFillArc(dpy, d, gc, x, y + height - 2 * radius, radius * 2, radius * 2, 180 * 64, 90 * 64);
        XFillArc(dpy, d, gc, x + width - 2 * radius, y + height - 2 * radius, radius * 2, radius * 2, 270 * 64, 90 * 64);
    } else {
        // Draw outline of rounded rectangle
        XDrawLine(dpy, d, gc, x + radius, y, x + width - radius, y); // Top
        XDrawLine(dpy, d, gc, x + radius, y + height - 1, x + width - radius, y + height - 1); // Bottom
        XDrawLine(dpy, d, gc, x, y + radius, x, y + height - radius); // Left
        XDrawLine(dpy, d, gc, x + width - 1, y + radius, x + width - 1, y + height - radius); // Right
        
        // Draw corner arcs
        XDrawArc(dpy, d, gc, x, y, radius * 2, radius * 2, 90 * 64, 90 * 64);
        XDrawArc(dpy, d, gc, x + width - 2 * radius, y, radius * 2, radius * 2, 0 * 64, 90 * 64);
        XDrawArc(dpy, d, gc, x, y + height - 2 * radius, radius * 2, radius * 2, 180 * 64, 90 * 64);
        XDrawArc(dpy, d, gc, x + width - 2 * radius, y + height - 2 * radius, radius * 2, radius * 2, 270 * 64, 90 * 64);
    }
}

// Draw icon utility function (simplified version)
void panel_draw_icon(Display *dpy, Drawable d, GC gc, const char *icon_name, 
                    int x, int y, int size) {
    // For now, draw a simple placeholder icon
    // In a real implementation, this would load and render actual icons
    
    if (!icon_name) return;
    
    // Draw a simple application icon placeholder
    XSetForeground(dpy, gc, 0x4A90E2); // Blue color for icon
    XFillRectangle(dpy, d, gc, x, y, size, size);
    
    // Draw a smaller rectangle inside to represent window
    XSetForeground(dpy, gc, 0xFFFFFF); // White color
    XFillRectangle(dpy, d, gc, x + size/4, y + size/4, size/2, size/2);
    
    // Draw border
    XSetForeground(dpy, gc, 0x333333); // Dark border
    XDrawRectangle(dpy, d, gc, x, y, size, size);
}

// Cleanup panel
void panel_cleanup(Panel *panel) {
    if (!panel) return;
    
    // Free taskbar items
    for (int i = 0; i < panel->num_items; i++) {
        free_taskbar_item(&panel->items[i]);
    }
    free(panel->items);
    
    // Cleanup system tray
    if (panel->tray) {
        tray_cleanup(panel->tray);
        free(panel->tray);
        panel->tray = NULL;
    }
    
    // Destroy panel window
    if (panel->window) {
        XDestroyWindow(panel->display, panel->window);
    }
    
    // Free other resources
    if (panel->xft_draw) {
        XftDrawDestroy(panel->xft_draw);
    }
    
    if (panel->gc) {
        XFreeGC(panel->display, panel->gc);
    }
    
    // Free Xft colors
    if (panel->display) {
        XftColorFree(panel->display, 
                    DefaultVisual(panel->display, DefaultScreen(panel->display)),
                    DefaultColormap(panel->display, DefaultScreen(panel->display)),
                    &panel->xft_fg);
        XftColorFree(panel->display, 
                    DefaultVisual(panel->display, DefaultScreen(panel->display)),
                    DefaultColormap(panel->display, DefaultScreen(panel->display)),
                    &panel->xft_hover);
        XftColorFree(panel->display, 
                    DefaultVisual(panel->display, DefaultScreen(panel->display)),
                    DefaultColormap(panel->display, DefaultScreen(panel->display)),
                    &panel->xft_active);
        
        // Destroy launcher menu
        if (panel->launcher) {
            launcher_menu_destroy(panel->launcher);
            panel->launcher = NULL;
        }
    }
    
    // Zero out the structure
    memset(panel, 0, sizeof(Panel));
}
