// Win3.1 Window Manager - Main integration with all modern features
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <X11/extensions/Xrandr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>

#include "retrowave/win31_theme.h"
#include "retrowave/win31_themes.h"
#include "retrowave/win31_decorations.h"
#include "retrowave/win31_config.h"
#include "retrowave/win31_dialogs.h"
#include "retrowave/win31_plugin.h"
#include "retrowave/fluent_animations.h"
#include "retrowave/snap.h"
#include "retrowave/mate_workspace.h"
#include "retrowave/window_cycler.h"
#include "retrowave/app_switcher.h"
#include "retrowave/desktop_icons.h"
#include "retrowave/context_menu.h"
#include "retrowave/multi_monitor.h"

// Window manager state
typedef struct {
    Display *display;
    Window root;
    int screen;
    int screen_width;
    int screen_height;
    bool running;
    
    // Panel
    Window panel;
    int panel_height;
    
    // Timing
    double last_frame_time;
    double delta_time;
} Win31WM;

static Win31WM wm = {0};
static volatile bool should_quit = false;

// Get current time in seconds
static double get_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1000000000.0;
}

// Signal handler
static void signal_handler(int sig) {
    if (sig == SIGINT || sig == SIGTERM) {
        should_quit = true;
    }
}

// X error handler
static int error_handler(Display *dpy, XErrorEvent *ev) {
    char error_text[256];
    XGetErrorText(dpy, ev->error_code, error_text, sizeof(error_text));
    fprintf(stderr, "X Error: %s (request %d, resource 0x%lx)\n",
            error_text, ev->request_code, ev->resourceid);
    return 0;
}

// Check if another WM is running
static bool check_wm_running(Display *dpy, Window root) {
    XSetErrorHandler(error_handler);
    
    // Try to select SubstructureRedirectMask
    XSelectInput(dpy, root, SubstructureRedirectMask);
    XSync(dpy, False);
    
    return false;  // If we get here, no other WM is running
}

// Draw Win3.1 style panel/taskbar
static void draw_panel(void) {
    if (wm.panel == None) return;
    
    GC gc = XCreateGC(wm.display, wm.panel, 0, NULL);
    
    // Panel background
    XSetForeground(wm.display, gc, WIN31_LIGHT_GRAY);
    XFillRectangle(wm.display, wm.panel, gc, 0, 0, wm.screen_width, wm.panel_height);
    
    // Top bevel (raised)
    XSetForeground(wm.display, gc, WIN31_WHITE);
    XDrawLine(wm.display, wm.panel, gc, 0, 0, wm.screen_width, 0);
    
    XSetForeground(wm.display, gc, WIN31_DARK_GRAY);
    XDrawLine(wm.display, wm.panel, gc, 0, wm.panel_height - 1, 
             wm.screen_width, wm.panel_height - 1);
    
    // Start button
    int btn_x = 4;
    int btn_y = 2;
    int btn_w = 60;
    int btn_h = wm.panel_height - 4;
    
    XSetForeground(wm.display, gc, WIN31_LIGHT_GRAY);
    XFillRectangle(wm.display, wm.panel, gc, btn_x, btn_y, btn_w, btn_h);
    
    // Button bevel
    XSetForeground(wm.display, gc, WIN31_WHITE);
    XDrawLine(wm.display, wm.panel, gc, btn_x, btn_y, btn_x + btn_w - 1, btn_y);
    XDrawLine(wm.display, wm.panel, gc, btn_x, btn_y, btn_x, btn_y + btn_h - 1);
    
    XSetForeground(wm.display, gc, WIN31_BLACK);
    XDrawLine(wm.display, wm.panel, gc, btn_x, btn_y + btn_h - 1, 
             btn_x + btn_w - 1, btn_y + btn_h - 1);
    XDrawLine(wm.display, wm.panel, gc, btn_x + btn_w - 1, btn_y, 
             btn_x + btn_w - 1, btn_y + btn_h - 1);
    
    // Start text
    XFontStruct *font = XLoadQueryFont(wm.display, "-*-helvetica-bold-r-*-*-12-*-*-*-*-*-*-*");
    if (!font) font = XLoadQueryFont(wm.display, "fixed");
    
    if (font) {
        XSetFont(wm.display, gc, font->fid);
        XSetForeground(wm.display, gc, WIN31_BLACK);
        XDrawString(wm.display, wm.panel, gc, btn_x + 10, btn_y + btn_h / 2 + 4, "Start", 5);
        XFreeFont(wm.display, font);
    }
    
    // Workspace indicator
    int ws_x = btn_x + btn_w + 10;
    int ws_current = mate_workspace_get_current();
    int ws_count = mate_workspace_get_count();
    
    for (int i = 0; i < ws_count && i < 8; i++) {
        int ws_btn_x = ws_x + i * 24;
        int ws_btn_w = 20;
        
        bool is_current = (i == ws_current);
        
        XSetForeground(wm.display, gc, is_current ? WIN31_NAVY_BLUE : WIN31_LIGHT_GRAY);
        XFillRectangle(wm.display, wm.panel, gc, ws_btn_x, btn_y, ws_btn_w, btn_h);
        
        // Bevel
        XSetForeground(wm.display, gc, is_current ? WIN31_DARK_GRAY : WIN31_WHITE);
        XDrawLine(wm.display, wm.panel, gc, ws_btn_x, btn_y, ws_btn_x + ws_btn_w - 1, btn_y);
        XDrawLine(wm.display, wm.panel, gc, ws_btn_x, btn_y, ws_btn_x, btn_y + btn_h - 1);
        
        XSetForeground(wm.display, gc, is_current ? WIN31_WHITE : WIN31_BLACK);
        XDrawLine(wm.display, wm.panel, gc, ws_btn_x, btn_y + btn_h - 1, 
                 ws_btn_x + ws_btn_w - 1, btn_y + btn_h - 1);
        XDrawLine(wm.display, wm.panel, gc, ws_btn_x + ws_btn_w - 1, btn_y, 
                 ws_btn_x + ws_btn_w - 1, btn_y + btn_h - 1);
        
        // Number
        char num[2] = { '1' + i, '\0' };
        XSetForeground(wm.display, gc, is_current ? WIN31_WHITE : WIN31_BLACK);
        XDrawString(wm.display, wm.panel, gc, ws_btn_x + 6, btn_y + btn_h / 2 + 4, num, 1);
    }
    
    // Clock (right side)
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char time_str[16];
    strftime(time_str, sizeof(time_str), "%H:%M", tm_info);
    
    int clock_x = wm.screen_width - 60;
    int clock_w = 50;
    
    // Clock sunken area
    XSetForeground(wm.display, gc, WIN31_DARK_GRAY);
    XDrawLine(wm.display, wm.panel, gc, clock_x, btn_y, clock_x + clock_w, btn_y);
    XDrawLine(wm.display, wm.panel, gc, clock_x, btn_y, clock_x, btn_y + btn_h - 1);
    
    XSetForeground(wm.display, gc, WIN31_WHITE);
    XDrawLine(wm.display, wm.panel, gc, clock_x, btn_y + btn_h - 1, 
             clock_x + clock_w, btn_y + btn_h - 1);
    XDrawLine(wm.display, wm.panel, gc, clock_x + clock_w, btn_y, 
             clock_x + clock_w, btn_y + btn_h - 1);
    
    XSetForeground(wm.display, gc, WIN31_BLACK);
    XDrawString(wm.display, wm.panel, gc, clock_x + 8, btn_y + btn_h / 2 + 4, 
               time_str, strlen(time_str));
    
    XFreeGC(wm.display, gc);
    XFlush(wm.display);
}

// Create panel
static void create_panel(void) {
    wm.panel_height = 28;
    
    XSetWindowAttributes attrs;
    attrs.override_redirect = True;
    attrs.background_pixel = WIN31_LIGHT_GRAY;
    attrs.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask;
    
    wm.panel = XCreateWindow(wm.display, wm.root,
                             0, wm.screen_height - wm.panel_height,
                             wm.screen_width, wm.panel_height,
                             0, CopyFromParent, InputOutput, CopyFromParent,
                             CWOverrideRedirect | CWBackPixel | CWEventMask, &attrs);
    
    XMapRaised(wm.display, wm.panel);
    draw_panel();
}

// Set desktop background (teal like Win3.1)
static void set_desktop_background(void) {
    XSetWindowBackground(wm.display, wm.root, WIN31_DESKTOP_TEAL);
    XClearWindow(wm.display, wm.root);
}

// Handle map request (new window)
static void handle_map_request(XMapRequestEvent *ev) {
    Window win = ev->window;
    
    // Check window type
    Atom type_atom = XInternAtom(wm.display, "_NET_WM_WINDOW_TYPE", False);
    Atom dock_atom = XInternAtom(wm.display, "_NET_WM_WINDOW_TYPE_DOCK", False);
    Atom desktop_atom = XInternAtom(wm.display, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *data = NULL;
    
    if (XGetWindowProperty(wm.display, win, type_atom, 0, 1, False, XA_ATOM,
                          &actual_type, &actual_format, &nitems, &bytes_after, &data) == Success) {
        if (data && nitems > 0) {
            Atom window_type = *(Atom *)data;
            XFree(data);
            
            // Don't decorate dock or desktop windows
            if (window_type == dock_atom || window_type == desktop_atom) {
                XMapWindow(wm.display, win);
                return;
            }
        }
    }
    
    // Create frame for window
    Window frame = win31_create_frame(win);
    
    if (frame != None) {
        // Add to current workspace
        mate_workspace_add_window(frame, mate_workspace_get_current());
        
        // Animate window open
        XWindowAttributes attr;
        XGetWindowAttributes(wm.display, frame, &attr);
        fluent_animate_open(frame, attr.x, attr.y, attr.width, attr.height);
        
        // Set focus
        win31_set_focus(win);
    } else {
        // Fallback - just map the window
        XMapWindow(wm.display, win);
    }
}

// Handle destroy notify
static void handle_destroy_notify(XDestroyWindowEvent *ev) {
    Window client = ev->window;
    
    // Remove from workspace
    Window frame = win31_get_frame(client);
    if (frame != None) {
        mate_workspace_remove_window(frame);
    }
    
    // Destroy frame
    win31_destroy_frame(client);
    
    // Remove from snap tracking
    snap_remove_window(frame);
}

// Handle configure request
static void handle_configure_request(XConfigureRequestEvent *ev) {
    XWindowChanges wc;
    wc.x = ev->x;
    wc.y = ev->y;
    wc.width = ev->width;
    wc.height = ev->height;
    wc.border_width = ev->border_width;
    wc.sibling = ev->above;
    wc.stack_mode = ev->detail;
    
    XConfigureWindow(wm.display, ev->window, ev->value_mask, &wc);
}

// Handle key press
static void handle_key_press(XKeyEvent *ev) {
    KeySym keysym = XKeycodeToKeysym(wm.display, ev->keycode, 0);
    
    // Check for window cycler
    if (window_cycler_is_visible()) {
        window_cycler_handle_key(ev);
        return;
    }
    
    // Alt+Tab - show window cycler
    if ((ev->state & Mod1Mask) && keysym == XK_Tab) {
        window_cycler_show();
        return;
    }
    
    // Super+Arrow keys - snap windows
    if (ev->state & Mod4Mask) {
        Window focused;
        int revert;
        XGetInputFocus(wm.display, &focused, &revert);
        
        if (focused != None && focused != wm.root) {
            Window frame = win31_get_frame(focused);
            if (frame == None) frame = focused;
            
            switch (keysym) {
                case XK_Left:
                    snap_to_zone(frame, SNAP_LEFT);
                    break;
                case XK_Right:
                    snap_to_zone(frame, SNAP_RIGHT);
                    break;
                case XK_Up:
                    snap_to_zone(frame, SNAP_MAXIMIZE);
                    break;
                case XK_Down:
                    snap_unsnap(frame);
                    break;
            }
        }
        return;
    }
    
    // Ctrl+Alt+Arrow - workspace switching
    if ((ev->state & ControlMask) && (ev->state & Mod1Mask)) {
        switch (keysym) {
            case XK_Left:
                mate_workspace_prev(true);
                draw_panel();
                break;
            case XK_Right:
                mate_workspace_next(true);
                draw_panel();
                break;
        }
        return;
    }
    
    // F1-F8 - direct workspace switch
    if (keysym >= XK_F1 && keysym <= XK_F8) {
        int ws = keysym - XK_F1;
        if (ws < mate_workspace_get_count()) {
            mate_workspace_switch(ws, true);
            draw_panel();
        }
        return;
    }
    
    // Ctrl+D - show desktop
    if ((ev->state & ControlMask) && keysym == XK_d) {
        mate_workspace_toggle_show_desktop();
        return;
    }
    
    // Ctrl+T - cycle theme
    if ((ev->state & ControlMask) && keysym == XK_t) {
        win31_next_scheme();
        set_desktop_background();
        desktop_icons_redraw_all();
        draw_panel();
        printf("Theme: %s\n", win31_get_scheme_name(win31_get_current_scheme_index()));
        return;
    }
    
    // Ctrl+Shift+T - cycle theme backward
    if ((ev->state & ControlMask) && (ev->state & ShiftMask) && keysym == XK_T) {
        win31_prev_scheme();
        set_desktop_background();
        desktop_icons_redraw_all();
        draw_panel();
        printf("Theme: %s\n", win31_get_scheme_name(win31_get_current_scheme_index()));
        return;
    }
    
    // Ctrl+Return - launch terminal
    if ((ev->state & ControlMask) && keysym == XK_Return) {
        if (fork() == 0) {
            execlp("xterm", "xterm", NULL);
            exit(1);
        }
        return;
    }
    
    // Escape - quit (for testing)
    if (keysym == XK_Escape && (ev->state & ControlMask) && (ev->state & Mod1Mask)) {
        should_quit = true;
        return;
    }
}

// Handle key release
static void handle_key_release(XKeyEvent *ev) {
    if (window_cycler_is_visible()) {
        window_cycler_handle_key(ev);
    }
}

// Handle button press on panel
static void handle_panel_button(XButtonEvent *ev) {
    if (ev->window != wm.panel) return;
    
    // Check workspace buttons
    int ws_x = 74;  // Start button width + padding
    int ws_count = mate_workspace_get_count();
    
    for (int i = 0; i < ws_count && i < 8; i++) {
        int btn_x = ws_x + i * 24;
        if (ev->x >= btn_x && ev->x < btn_x + 20) {
            mate_workspace_switch(i, true);
            draw_panel();
            return;
        }
    }
}

// Handle expose
static void handle_expose(XExposeEvent *ev) {
    if (ev->window == wm.panel && ev->count == 0) {
        draw_panel();
    }
    
    if (window_cycler_is_visible()) {
        window_cycler_handle_expose(ev);
    }
}

// Handle client message
static void handle_client_message(XClientMessageEvent *ev) {
    // Check for workspace-related messages
    if (mate_workspace_handle_client_message(ev)) {
        draw_panel();
        return;
    }
}

// Main event loop
static void run_event_loop(void) {
    XEvent ev;
    int x11_fd = ConnectionNumber(wm.display);
    
    while (!should_quit && wm.running) {
        // Calculate delta time
        double current_time = get_time();
        wm.delta_time = current_time - wm.last_frame_time;
        wm.last_frame_time = current_time;
        
        // Update animations
        fluent_update(wm.delta_time);
        
        // Update panel clock every second
        static double last_clock_update = 0;
        if (current_time - last_clock_update >= 1.0) {
            draw_panel();
            last_clock_update = current_time;
        }
        
        // Process all pending events
        while (XPending(wm.display)) {
            XNextEvent(wm.display, &ev);
            
            // Check if context menu handles it
            if (context_menu_handle_event(&ev)) {
                continue;
            }
            
            // Check if desktop icons handle it
            if (desktop_icons_handle_event(&ev)) {
                continue;
            }
            
            // Check if decoration system handles it
            if (win31_decorations_handle_event(&ev)) {
                continue;
            }
            
            switch (ev.type) {
                case MapRequest:
                    handle_map_request(&ev.xmaprequest);
                    break;
                    
                case DestroyNotify:
                    handle_destroy_notify(&ev.xdestroywindow);
                    break;
                    
                case ConfigureRequest:
                    handle_configure_request(&ev.xconfigurerequest);
                    break;
                    
                case KeyPress:
                    handle_key_press(&ev.xkey);
                    break;
                    
                case KeyRelease:
                    handle_key_release(&ev.xkey);
                    break;
                    
                case ButtonPress:
                    // Right-click on root window shows desktop menu
                    if (ev.xbutton.window == wm.root && ev.xbutton.button == Button3) {
                        context_menu_show_desktop(ev.xbutton.x_root, ev.xbutton.y_root);
                    } else {
                        handle_panel_button(&ev.xbutton);
                    }
                    break;
                    
                case Expose:
                    handle_expose(&ev.xexpose);
                    break;
                    
                case ClientMessage:
                    handle_client_message(&ev.xclient);
                    break;
                    
                case PropertyNotify:
                    // Update window title if changed
                    if (ev.xproperty.atom == XA_WM_NAME ||
                        ev.xproperty.atom == XInternAtom(wm.display, "_NET_WM_NAME", False)) {
                        win31_update_title(ev.xproperty.window);
                    }
                    break;
            }
        }
        
        // Small sleep to prevent CPU spinning
        usleep(16000);  // ~60 FPS
    }
}

// Initialize window manager
static bool init_wm(void) {
    // Open display
    wm.display = XOpenDisplay(NULL);
    if (!wm.display) {
        fprintf(stderr, "Cannot open X display\n");
        return false;
    }
    
    wm.screen = DefaultScreen(wm.display);
    wm.root = RootWindow(wm.display, wm.screen);
    wm.screen_width = DisplayWidth(wm.display, wm.screen);
    wm.screen_height = DisplayHeight(wm.display, wm.screen);
    
    printf("Win3.1 WM starting on %dx%d display\n", wm.screen_width, wm.screen_height);
    
    // Check for other WM
    if (check_wm_running(wm.display, wm.root)) {
        fprintf(stderr, "Another window manager is running\n");
        return false;
    }
    
    // Set error handler
    XSetErrorHandler(error_handler);
    
    // Select events on root
    XSelectInput(wm.display, wm.root,
                SubstructureRedirectMask | SubstructureNotifyMask |
                ButtonPressMask | ButtonReleaseMask |
                KeyPressMask | KeyReleaseMask |
                PropertyChangeMask | StructureNotifyMask);
    
    // Grab keys
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Tab), Mod1Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    
    for (int i = XK_F1; i <= XK_F8; i++) {
        XGrabKey(wm.display, XKeysymToKeycode(wm.display, i), 0,
                wm.root, True, GrabModeAsync, GrabModeAsync);
    }
    
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Left), Mod4Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Right), Mod4Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Up), Mod4Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Down), Mod4Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Left), ControlMask | Mod1Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Right), ControlMask | Mod1Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_d), ControlMask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_t), ControlMask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_t), ControlMask | ShiftMask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Return), ControlMask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(wm.display, XKeysymToKeycode(wm.display, XK_Escape), ControlMask | Mod1Mask,
            wm.root, True, GrabModeAsync, GrabModeAsync);
    
    // Initialize configuration first
    win31_config_init();
    
    // Initialize subsystems
    win31_theme_init();
    win31_themes_init();
    multi_monitor_init(wm.display, wm.root, wm.screen);
    win31_decorations_init(wm.display, wm.root, wm.screen, wm.screen_width, wm.screen_height);
    win31_dialogs_init(wm.display, wm.root, wm.screen);
    win31_plugin_init(wm.display, wm.root, wm.screen);
    fluent_init(wm.display);
    snap_init(wm.display, wm.screen_width, wm.screen_height - 28);  // Account for panel
    mate_workspace_init(wm.display, wm.root, wm.screen, 
                        win31_config_get_int("WindowManager", "Workspaces", 4),
                        wm.screen_width, wm.screen_height);
    window_cycler_init(wm.display, wm.root, wm.screen, wm.screen_width, wm.screen_height);
    app_switcher_init(wm.display, wm.root, wm.screen, wm.screen_width, wm.screen_height);
    desktop_icons_init(wm.display, wm.root, wm.screen, wm.screen_width, wm.screen_height);
    context_menu_init(wm.display, wm.root, wm.screen);
    
    // Scan and load plugins
    win31_plugin_scan_directory();
    
    // Set desktop background
    set_desktop_background();
    
    // Create panel
    create_panel();
    
    // Add default desktop icons
    if (win31_config_get_bool("Desktop", "ShowIcons", true)) {
        desktop_icons_add_defaults();
    }
    
    wm.running = true;
    wm.last_frame_time = get_time();
    
    printf("Win3.1 WM initialized successfully\n");
    printf("Keyboard shortcuts:\n");
    printf("  Alt+Tab        - Window cycler\n");
    printf("  F1-F8          - Switch workspace\n");
    printf("  Ctrl+Alt+Arrow - Switch workspace\n");
    printf("  Super+Arrow    - Snap window\n");
    printf("  Ctrl+D         - Show desktop\n");
    printf("  Ctrl+Return    - Launch terminal\n");
    printf("  Ctrl+Alt+Esc   - Quit\n");
    printf("  Double-click titlebar - Cycle window size (original/custom/maximized)\n");
    
    return true;
}

// Cleanup window manager
static void cleanup_wm(void) {
    printf("Cleaning up Win3.1 WM...\n");
    
    win31_plugin_cleanup();
    context_menu_cleanup();
    desktop_icons_cleanup();
    app_switcher_cleanup();
    window_cycler_cleanup();
    mate_workspace_cleanup();
    snap_cleanup();
    fluent_cleanup();
    win31_dialogs_cleanup();
    win31_decorations_cleanup();
    multi_monitor_cleanup();
    win31_theme_cleanup();
    win31_config_cleanup();
    
    if (wm.panel != None) {
        XDestroyWindow(wm.display, wm.panel);
    }
    
    if (wm.display) {
        XCloseDisplay(wm.display);
    }
    
    printf("Win3.1 WM shutdown complete\n");
}

// Main entry point
int main(int argc, char *argv[]) {
    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    printf("=================================\n");
    printf("  Win3.1 Style Window Manager\n");
    printf("  with Modern Features\n");
    printf("=================================\n\n");
    
    if (!init_wm()) {
        return 1;
    }
    
    run_event_loop();
    cleanup_wm();
    
    return 0;
}
