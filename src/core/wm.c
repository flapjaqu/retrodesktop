#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <sys/select.h>
#include "retrowave/wm.h"
#include "retrowave/panel.h"
#include "retrowave/menu.h"
#include "retrowave/animations.h"
#include "retrowave/effects.h"
#include "retrowave/tray.h"
#include "retrowave/tiling.h"

// Forward declaration
void wm_init_ewmh(WindowManager* wm);

// Window frame management
#define MAX_WINDOW_FRAMES 64
// static WindowFrame window_frames[MAX_WINDOW_FRAMES];
// static int num_window_frames = 0;

// Find window frame by window
/*
static WindowFrame* find_window_frame(Window win) {
    for (int i = 0; i < num_window_frames; i++) {
        if (window_frames[i].window == win || 
            window_frames[i].titlebar == win ||
            window_frames[i].frame == win ||
            window_frames[i].buttons[0] == win ||  // minimize
            window_frames[i].buttons[1] == win ||  // maximize
            window_frames[i].buttons[2] == win) {  // close
            return &window_frames[i];
        }
    }
    return NULL;
}

// Add window frame to tracking
static void add_window_frame(WindowFrame *frame) {
    if (num_window_frames < MAX_WINDOW_FRAMES) {
        window_frames[num_window_frames] = *frame;
        num_window_frames++;
    }
}

// Remove window frame from tracking
static void remove_window_frame(Window win) {
    for (int i = 0; i < num_window_frames; i++) {
        if (window_frames[i].window == win) {
            // Shift remaining frames
            for (int j = i; j < num_window_frames - 1; j++) {
                window_frames[j] = window_frames[j + 1];
            }
            num_window_frames--;
            break;
        }
    }
}
*/

// Initialize the window manager
bool wm_init(WindowManager* wm) {
    // Open display
    wm->display = XOpenDisplay(NULL);
    if (!wm->display) {
        fprintf(stderr, "Failed to open X display\n");
        return false;
    }

    // Get default screen and root window
    wm->screen = DefaultScreen(wm->display);
    wm->root = RootWindow(wm->display, wm->screen);
    
    // Initialize theme system
    theme_init_defaults();
    
    // Initialize animation system
    animations_init(wm->display);
    
    // Initialize visual effects system
    effects_init(&wm->effects, wm->display, wm->root);
    
    // Initialize system tray
    tray_init(&wm->tray, wm->display, wm->root, wm->screen);
    
    // Initialize tiling manager
    wm_init_tiling(wm);
    
    // Initialize dialog manager
    wm_init_dialogs(wm);
    
    // Initialize switcher manager
    wm_init_switcher(wm);
    
    // Initialize plugin manager
    wm_init_plugins(wm);
    
    // Initialize monitor manager
    wm_init_monitors(wm);
    
    // Set desktop background
    wm_set_desktop_background(wm);
    
    // Initialize resize context
    resize_init(&wm->resize_ctx);
    
    // Initialize workspace manager
    if (!workspace_manager_init(&wm->workspace_manager, wm->display, wm->root)) {
        fprintf(stderr, "Failed to initialize workspace manager\n");
        return false;
    }
    
    // Initialize panel settings
    wm->panel_visible = true;
    wm->panel_auto_hide = false;
    
    // Initialize the panel
    wm_init_panel(wm);
    
    // Initialize fullscreen menu
    int screen_width = WidthOfScreen(ScreenOfDisplay(wm->display, wm->screen));
    int screen_height = HeightOfScreen(ScreenOfDisplay(wm->display, wm->screen));
    if (!menu_init(&wm->menu, wm->display, wm->root, screen_width, screen_height)) {
        fprintf(stderr, "Failed to initialize menu\n");
        return false;
    }
    
    // Initialize launcher (optional)
    wm->launcher = NULL;
    
    // Initialize 3D transitions
    wm->transitions_enabled = true;
    wm_init_transitions(wm);
    
    // Initialize workspaces
    wm->num_workspaces = 8; // Classic 4x2 grid
    wm->current_workspace = 0;
    wm->workspaces = calloc(wm->num_workspaces, sizeof(Window));
    
    if (!wm->workspaces) {
        fprintf(stderr, "Failed to allocate workspaces\n");
        return false;
    }
    
    // Create workspaces
    for (int i = 0; i < wm->num_workspaces; i++) {
        wm->workspaces[i] = XCreateSimpleWindow(
            wm->display, wm->root,
            0, 0, 1, 1, 0, // x, y, width, height, border
            BlackPixel(wm->display, wm->screen),
            WhitePixel(wm->display, wm->screen)
        );
    }
    
    // Create fullscreen overlay for menu
    int width = DisplayWidth(wm->display, wm->screen);
    int height = DisplayHeight(wm->display, wm->screen);
    
    wm->overlay = XCreateSimpleWindow(
        wm->display, wm->root,
        0, 0, width, height, 0,
        BlackPixel(wm->display, wm->screen),
        0x33000000 // Semi-transparent black
    );
    
    // Set window properties
    XSetWindowAttributes attr;
    attr.override_redirect = True;
    XChangeWindowAttributes(wm->display, wm->overlay, CWOverrideRedirect, &attr);
    
    // Select events
    XSelectInput(wm->display, wm->root, 
        SubstructureRedirectMask | SubstructureNotifyMask | 
        ButtonPressMask | ButtonReleaseMask | 
        PointerMotionMask | EnterWindowMask | 
        LeaveWindowMask | StructureNotifyMask | 
        PropertyChangeMask);
    
    // Set default cursor
    Cursor cursor = XCreateFontCursor(wm->display, XC_left_ptr);
    XDefineCursor(wm->display, wm->root, cursor);
    
    // Initialize EWMH
    wm_init_ewmh(wm);
    
    wm->running = true;
    return true;
}

// Main event loop
void wm_run(WindowManager* wm) {
    XEvent ev;
    int x11_fd = ConnectionNumber(wm->display);
    fd_set in_fds;
    struct timeval tv;
    
    // Map the first workspace
    XMapWindow(wm->display, wm->workspaces[wm->current_workspace]);
    
    printf("Window manager initialized successfully\n");
    printf("Press Ctrl+C to exit...\n");
    
    while (wm->running) {
        // Update transitions if active
        wm_update_transitions(wm);
        
        // Update panel and animations
        wm_update_panel(wm);
        
        // Update launcher (if available)
        if (wm->launcher) {
            wm_update_launcher(wm);
        }
        
        // Update animations
        double current_time = (double)clock() / CLOCKS_PER_SEC;
        animations_update(current_time);
        
        // Update visual effects
        effects_update(&wm->effects, 0.016); // 60 FPS timing
        
        // Update plugins
        wm_update_plugins(wm, 0.016);
        
        // Handle next event with timeout
        if (XPending(wm->display)) {
            XNextEvent(wm->display, &ev);
            
            // Check if event is for panel
            if (wm->panel.window != None && 
                (ev.xany.window == wm->panel.window || 
                 (ev.type == EnterNotify && ev.xcrossing.window == wm->panel.window) ||
                 (ev.type == LeaveNotify && ev.xcrossing.window == wm->panel.window))) {
                wm_handle_panel_events(wm, &ev);
                continue;
            }
            
            // Check if event is for tray
            if (tray_available(&wm->tray) && 
                (ev.xany.window == wm->tray.tray_window || 
                 ev.xany.window == wm->tray.root)) {
                tray_handle_event(&wm->tray, &ev);
                continue;
            }
            
            // Check if event is for panel
            if (ev.xany.window == wm->panel.window ||
                ev.xany.window == wm->panel.workspace_indicator ||
                ev.xany.window == wm->panel.clock ||
                ev.xany.window == wm->panel.app_launcher) {
                wm_handle_panel_events(wm, &ev);
                continue;
            }
            
            // Check if event is for launcher
            if (wm->launcher && wm_handle_launcher_events) {
                wm_handle_launcher_events(wm, &ev);
                continue;
            }
            
            // Check if event is for menu
            if (ev.xany.window == wm->menu.window) {
                wm_handle_menu_events(wm, &ev);
                continue;
            }
            
            // Check if event is for dialog
            if (wm->dialogs.active_dialog && 
                ev.xany.window == wm->dialogs.active_dialog->window) {
                wm_handle_dialog_events(wm, &ev);
                continue;
            }
            
            // Check if event is for switcher
            if (wm_is_switcher_active(wm) && 
                (ev.xany.window == wm->switcher.switcher.window || 
                 ev.type == KeyPress || ev.type == KeyRelease)) {
                if (wm_handle_switcher_events(wm, &ev)) {
                    continue;
                }
            }
            
            // Check if event is for monitor system
            if (wm_handle_monitor_events(wm, &ev)) {
                continue;
            }
            
            switch (ev.type) {
                case MapRequest:
                    wm_map_request(wm, &ev);
                    break;
                case ConfigureRequest:
                    wm_configure_request(wm, &ev);
                    break;
                case DestroyNotify:
                    wm_destroy_notify(wm, &ev);
                    break;
                case ClientMessage:
                    // Handle panel events like app launcher clicks
                    if (ev.xclient.message_type == XInternAtom(wm->display, "_RETROWAVE_SHOW_MENU", False)) {
                        wm_toggle_menu(wm);
                    }
                    break;
                case KeyPress:
                    // Handle keyboard shortcuts
                    {
                        KeySym keysym = XKeycodeToKeysym(wm->display, ev.xkey.keycode, 0);
                        switch (keysym) {
                            case XK_F1:
                                wm_switch_workspace(wm, 0);
                                break;
                            case XK_F2:
                                wm_switch_workspace(wm, 1);
                                break;
                            case XK_F3:
                                wm_switch_workspace(wm, 2);
                                break;
                            case XK_F4:
                                wm_switch_workspace(wm, 3);
                                break;
                            case XK_F5:
                                wm_switch_workspace(wm, 4);
                                break;
                            case XK_F6:
                                wm_switch_workspace(wm, 5);
                                break;
                            case XK_F7:
                                wm_switch_workspace(wm, 6);
                                break;
                            case XK_F8:
                                wm_switch_workspace(wm, 7);
                                break;
                            case XK_Tab:
                                if (ev.xkey.state & Mod1Mask) { // Alt+Tab
                                    wm_toggle_switcher(wm);
                                } else if (ev.xkey.state & ShiftMask) {
                                    wm_cycle_windows(wm, false);
                                } else {
                                    wm_cycle_windows(wm, true);
                                }
                                break;
                            case XK_Return:
                                if (ev.xkey.state & ControlMask) {
                                    wm_launch_terminal(wm);
                                }
                                break;
                            case XK_space:
                                if (ev.xkey.state & ControlMask) {
                                    wm_toggle_menu(wm);
                                }
                                break;
                            case XK_Tab:
                                if (ev.xkey.state & Mod1Mask) { // Alt+Tab
                                    wm_toggle_switcher(wm);
                                }
                                break;
                            case XK_d:
                                if (ev.xkey.state & ControlMask) {
                                    wm_toggle_desktop(wm);
                                }
                                break;
                            case XK_t:
                                if (ev.xkey.state & ControlMask) {
                                    // Cycle through tiling layouts
                                    tiling_cycle_layout(&wm->tiling);
                                }
                                break;
                            case XK_g:
                                if (ev.xkey.state & ControlMask) {
                                    // Set grid layout
                                    tiling_set_layout(&wm->tiling, LAYOUT_GRID);
                                }
                                break;
                            case XK_m:
                                if (ev.xkey.state & ControlMask) {
                                    // Set master-stack layout
                                    tiling_set_layout(&wm->tiling, LAYOUT_MASTER_STACK);
                                }
                                break;
                            case XK_v:
                                if (ev.xkey.state & ControlMask) {
                                    // Set vertical split layout
                                    tiling_set_layout(&wm->tiling, LAYOUT_VERTICAL_SPLIT);
                                }
                                break;
                            case XK_h:
                                if (ev.xkey.state & ControlMask) {
                                    // Set horizontal split layout
                                    tiling_set_layout(&wm->tiling, LAYOUT_HORIZONTAL_SPLIT);
                                }
                                break;
                            case XK_f:
                                if (ev.xkey.state & ControlMask) {
                                    // Set floating layout
                                    tiling_set_layout(&wm->tiling, LAYOUT_FLOATING);
                                }
                                break;
                            case XK_equal:
                            case XK_plus:
                                if (ev.xkey.state & ControlMask) {
                                    // Increase master window count
                                    tiling_inc_master(&wm->tiling);
                                }
                                break;
                            case XK_minus:
                                if (ev.xkey.state & ControlMask) {
                                    // Decrease master window count
                                    tiling_dec_master(&wm->tiling);
                                }
                                break;
                            case XK_Left:
                                if (ev.xkey.state & Mod1Mask) {
                                    // Snap focused window to left
                                    Window focused;
                                    int revert_to;
                                    XGetInputFocus(wm->display, &focused, &revert_to);
                                    if (focused != None && focused != wm->root) {
                                        tiling_snap_left(&wm->tiling, focused);
                                    }
                                }
                                break;
                            case XK_Right:
                                if (ev.xkey.state & Mod1Mask) {
                                    // Snap focused window to right
                                    Window focused;
                                    int revert_to;
                                    XGetInputFocus(wm->display, &focused, &revert_to);
                                    if (focused != None && focused != wm->root) {
                                        tiling_snap_right(&wm->tiling, focused);
                                    }
                                }
                                break;
                            case XK_Up:
                                if (ev.xkey.state & Mod1Mask) {
                                    // Snap focused window to top
                                    Window focused;
                                    int revert_to;
                                    XGetInputFocus(wm->display, &focused, &revert_to);
                                    if (focused != None && focused != wm->root) {
                                        tiling_snap_top(&wm->tiling, focused);
                                    }
                                }
                                break;
                            case XK_Down:
                                if (ev.xkey.state & Mod1Mask) {
                                    // Snap focused window to bottom
                                    Window focused;
                                    int revert_to;
                                    XGetInputFocus(wm->display, &focused, &revert_to);
                                    if (focused != None && focused != wm->root) {
                                        tiling_snap_bottom(&wm->tiling, focused);
                                    }
                                }
                                break;
                            case XK_Escape:
                                wm->running = false;
                                break;
                        }
                    }
                    break;
                case ButtonPress:
                    // Handle mouse events for window decorations
                    /*
                    {
                        Window child;
                        int x, y;
                        unsigned int mask;
                        XQueryPointer(wm->display, wm->root, &child, &child, &x, &y, &x, &y, &mask);
                        
                        // Check if clicking on a window decoration
                        if (child != wm->root && child != None) {
                            // Find the window frame for this child
                            WindowFrame *frame = find_window_frame(child);
                            if (frame) {
                                handle_decoration_event(wm->display, &ev, frame);
                            }
                        }
                    }
                    */
                    break;
                case MotionNotify:
                    // Handle mouse motion for window resizing
                    wm_handle_resize_motion(wm, &ev);
                    break;
                case ButtonRelease:
                    // Handle button release for window resizing
                    wm_handle_resize_button_release(wm, &ev);
                    break;
            }
        }
    }
}

// Clean up resources
void wm_cleanup(WindowManager* wm) {
    if (!wm) return;
    
    // Clean up panel (if exists)
    if (wm->panel.window != None) {
        panel_cleanup(&wm->panel);
    }
    
    // Clean up launcher (if exists)
    if (wm->launcher) {
        wm_cleanup_launcher(wm);
    }
    
    // Clean up workspaces
    workspace_manager_cleanup(&wm->workspace_manager);
    
    // Clean up tray
    tray_cleanup(&wm->tray);
    
    // Clean up effects
    effects_cleanup(&wm->effects);
    
    // Clean up animations
    animations_cleanup();
    
    // Clean up plugins
    wm_cleanup_plugins(wm);
    
    // Close the display
    if (wm->workspaces) {
        free(wm->workspaces);
    }
    
    if (wm->display) {
        XCloseDisplay(wm->display);
    }
}

// Render the menu
void wm_render_menu(WindowManager* wm) {
    // This will be implemented with Cairo for fancy rendering
    // For now, just draw a simple background
    GC gc = XCreateGC(wm->display, wm->overlay, 0, NULL);
    XSetForeground(wm->display, gc, 0x33000000);
    
    int width = DisplayWidth(wm->display, wm->screen);
    int height = DisplayHeight(wm->display, wm->screen);
    
    XFillRectangle(wm->display, wm->overlay, gc, 0, 0, width, height);
    XFreeGC(wm->display, gc);
}

// Initialize EWMH (Extended Window Manager Hints)
void wm_init_ewmh(WindowManager* wm) {
    // Implementation of EWMH support
    // This is a simplified version
    
    Atom net_supported = XInternAtom(wm->display, "_NET_SUPPORTED", False);
    Atom net_wm_name = XInternAtom(wm->display, "_NET_WM_NAME", False);
    Atom net_wm_state = XInternAtom(wm->display, "_NET_WM_STATE", False);
    Atom net_wm_state_fullscreen = XInternAtom(wm->display, "_NET_WM_STATE_FULLSCREEN", False);
    
    Atom xa_atom = XInternAtom(wm->display, "ATOM", False);
    
    Atom supported_atoms[] = {
        net_wm_name,
        net_wm_state,
        net_wm_state_fullscreen
    };
    
    XChangeProperty(wm->display, wm->root, net_supported, xa_atom, 32,
                   PropModeReplace, (unsigned char *)supported_atoms, 3);
}

// Window management callbacks
void wm_map_request(WindowManager* wm, XEvent* e) {
    XMapWindow(wm->display, e->xmaprequest.window);
    
    // Get window title for taskbar
    char *window_title = NULL;
    XTextProperty text_prop;
    if (XGetWMName(wm->display, e->xmaprequest.window, &text_prop) && text_prop.value) {
        window_title = strdup((char *)text_prop.value);
        XFree(text_prop.value);
    }
    
    // Add window to taskbar - temporarily commented for build
    // panel_add_window(&wm->panel, e->xmaprequest.window, window_title ? window_title : "Untitled");
    
    // Create window frame for decorations - temporarily commented for build
    /*
    WindowFrame *frame = create_window_frame(wm->display, e->xmaprequest.window, window_title ? window_title : "Window", DECOR_ALL);
    if (frame) {
        add_window_frame(frame);
    }
    */
    
    // Add transparency effect to new windows
    if (effects_available(&wm->effects)) {
        effects_set_transparency(&wm->effects, e->xmaprequest.window, 0.9); // 90% opacity
        effects_set_shadow(&wm->effects, e->xmaprequest.window, 2, 2, 8, 0x000000); // Black shadow
    }
    
    // Add window to current workspace
    wm_add_window_to_workspace(wm, e->xmaprequest.window);
    
    // Animate window appearing
    animate_window(e->xmaprequest.window, WINDOW_ACTION_RESTORE, ANIMATION_SCALE, 0.3);
}

void wm_configure_request(WindowManager* wm, XEvent* e) {
    XConfigureRequestEvent* xcre = &e->xconfigurerequest;
    XWindowChanges wc;
    
    wc.x = xcre->x;
    wc.y = xcre->y;
    wc.width = xcre->width;
    wc.height = xcre->height;
    wc.border_width = xcre->border_width;
    wc.sibling = xcre->above;
    wc.stack_mode = xcre->detail;
    
    XConfigureWindow(wm->display, xcre->window, xcre->value_mask, &wc);
}

void wm_destroy_notify(WindowManager* wm, XEvent* e) {
    // Remove window from taskbar - temporarily commented for build
    // panel_remove_window(&wm->panel, e->xdestroywindow.window);
    
    // Remove window frame from tracking - temporarily commented for build
    /*
    remove_window_frame(e->xdestroywindow.window);
    */
    
    // Animate window closing before removal
    animate_window(e->xdestroywindow.window, WINDOW_ACTION_CLOSE, ANIMATION_SCALE, 0.3);
    
    // Remove window from current workspace
    wm_remove_window_from_workspace(wm, e->xdestroywindow.window);
}

// Redraw the screen
void wm_redraw(WindowManager* wm) {
    XClearWindow(wm->display, wm->root);
    XFlush(wm->display);
}

// Apply visual effects to windows
void wm_apply_effects(Window window, bool active) {
    // Will be implemented with OpenGL/compositing
}

// Window resizing functions
void wm_handle_resize_motion(WindowManager* wm, XEvent* e) {
    if (!wm || !e) return;
    
    if (wm->resize_ctx.active) {
        resize_motion(&wm->resize_ctx, wm->display, e->xmotion.x_root, e->xmotion.y_root);
    }
}

void wm_handle_resize_button_press(WindowManager* wm, XEvent* e) {
    if (!wm || !e) return;
    
    Window win = e->xbutton.window;
    int x = e->xbutton.x_root;
    int y = e->xbutton.y_root;
    
    // Get window attributes to determine resize direction
    XWindowAttributes wa;
    if (!XGetWindowAttributes(wm->display, win, &wa)) return;
    
    // Determine resize direction based on cursor position
    ResizeDirection dir = resize_get_direction(win, e->xbutton.x, e->xbutton.y, 
                                              wa.width, wa.height, wa.border_width);
    
    if (dir != RESIZE_NONE) {
        resize_start(&wm->resize_ctx, wm->display, win, x, y, dir);
    }
}

void wm_handle_resize_button_release(WindowManager* wm, XEvent* e) {
    if (!wm || !e) return;
    
    resize_end(&wm->resize_ctx, wm->display);
}

void wm_switch_workspace(WindowManager* wm, int workspace_id) {
    if (!wm || workspace_id < 0 || workspace_id >= wm->num_workspaces) {
        return;
    }
    
    if (workspace_id == wm->current_workspace) {
        return; // Already on this workspace
    }
    
    int old_workspace = wm->current_workspace;
    
    // Start 3D transition if enabled
    if (wm->transitions_enabled) {
        wm_start_workspace_transition(wm, old_workspace, workspace_id, TRANSITION_NONE);
    }
    
    // Hide windows in current workspace
    workspace_hide_windows(&wm->workspace_manager, old_workspace);
    
    // Show windows in new workspace
    workspace_show_windows(&wm->workspace_manager, workspace_id);
    
    // Update current workspace
    wm->current_workspace = workspace_id;
    
    // Update panel to reflect new workspace
    wm_update_panel(wm);
    
    printf("Switched to workspace %d\n", workspace_id);
}

void wm_add_window_to_workspace(WindowManager* wm, Window win) {
    if (!wm) return;
    workspace_add_window(&wm->workspace_manager, win, wm->current_workspace);
}

void wm_remove_window_from_workspace(WindowManager* wm, Window win) {
    if (!wm) return;
    workspace_remove_window(&wm->workspace_manager, win);
}

void wm_move_window_to_workspace(WindowManager* wm, Window win, int target_workspace) {
    if (!wm) return;
    workspace_move_window(&wm->workspace_manager, win, target_workspace);
}

// Panel management functions
void wm_init_panel(WindowManager* wm) {
    if (!wm) return;
    // Panel is already initialized in wm_init
}

void wm_update_panel(WindowManager* wm) {
    if (!wm) return;
    panel_update_clock(&wm->panel);
    panel_update_workspace_indicator(&wm->panel);
    panel_update_taskbar(&wm->panel);
}

void wm_handle_panel_events(WindowManager* wm, XEvent* e) {
    if (!wm || !e) return;
    
    switch (e->type) {
        case Expose:
            panel_handle_expose(&wm->panel, e);
            break;
        case ButtonPress:
            panel_handle_button_press(&wm->panel, e);
            break;
    }
}

// Menu management functions
void wm_init_menu(WindowManager* wm) {
    if (!wm) return;
    // Menu is already initialized in wm_init
}

void wm_toggle_menu(WindowManager* wm) {
    if (!wm) return;
    menu_toggle(&wm->menu);
}

void wm_handle_menu_events(WindowManager* wm, XEvent* e) {
    if (!wm || !e) return;
    
    switch (e->type) {
        case KeyPress:
            menu_handle_key_press(&wm->menu, e);
            break;
        case ButtonPress:
            menu_handle_button_press(&wm->menu, e);
            break;
        case MotionNotify:
            menu_handle_motion_notify(&wm->menu, e);
            break;
        case Expose:
            menu_draw(&wm->menu);
            break;
    }
}

// Transition management functions
void wm_init_transitions(WindowManager* wm) {
    if (!wm || !wm->transitions_enabled) return;
    
    int screen_width = DisplayWidth(wm->display, wm->screen);
    int screen_height = DisplayHeight(wm->display, wm->screen);
    
    if (!transitions_init(wm->display, wm->root, screen_width, screen_height)) {
        fprintf(stderr, "Failed to initialize transitions\n");
        wm->transitions_enabled = false;
    }
}

void wm_start_workspace_transition(WindowManager* wm, int from_workspace, int to_workspace, TransitionType type) {
    if (!wm || !wm->transitions_enabled) return;
    
    // Don't start transition if already running
    if (transition_is_active(&wm->transition)) {
        return;
    }
    
    // Choose transition based on direction
    if (type == TRANSITION_NONE) {
        // Auto-select based on workspace relationship
        if (to_workspace > from_workspace) {
            type = TRANSITION_SLIDE_RIGHT;
        } else if (to_workspace < from_workspace) {
            type = TRANSITION_SLIDE_LEFT;
        } else {
            return; // No transition needed
        }
    }
    
    // Start the transition
    if (!transition_start(&wm->transition, wm->display, wm->root, 
                         from_workspace, to_workspace, type, 0.5)) {
        fprintf(stderr, "Failed to start transition\n");
    }
}

void wm_update_transitions(WindowManager* wm) {
    if (!wm || !wm->transitions_enabled) return;
    
    if (transition_is_active(&wm->transition)) {
        // Get current time
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        double current_time = ts.tv_sec + ts.tv_nsec / 1000000000.0;
        
        // Update transition
        if (!transition_update(&wm->transition, current_time)) {
            // Transition completed
            transition_stop(&wm->transition);
        } else {
            // Render current frame
            transition_render(&wm->transition);
        }
    }
}

void wm_set_transitions_enabled(WindowManager* wm, bool enabled) {
    if (!wm) return;
    
    wm->transitions_enabled = enabled;
    
    if (!enabled && transition_is_active(&wm->transition)) {
        transition_stop(&wm->transition);
    }
}

// Window cycling and focus management
void wm_cycle_windows(WindowManager* wm, bool forward) {
    if (!wm) return;
    
    // Get current workspace windows
    Workspace* ws = &wm->workspace_manager.workspaces[wm->current_workspace];
    if (ws->num_windows <= 1) return;
    
    // Find current focused window
    Window current_focused = wm_get_focused_window(wm);
    int current_index = -1;
    
    for (int i = 0; i < ws->num_windows; i++) {
        if (ws->windows[i] == current_focused) {
            current_index = i;
            break;
        }
    }
    
    // Calculate next window index
    int next_index;
    if (forward) {
        next_index = (current_index + 1) % ws->num_windows;
    } else {
        next_index = (current_index - 1 + ws->num_windows) % ws->num_windows;
    }
    
    // Focus the next window
    Window next_window = ws->windows[next_index];
    wm_set_focus(wm, next_window);
}

Window wm_get_focused_window(WindowManager* wm) {
    if (!wm) return None;
    
    // Get focused window from workspace manager
    Window current_focused = None;
    XGetInputFocus(wm->display, &current_focused, &(int){0});
    
    return current_focused;
}

void wm_set_focus(WindowManager* wm, Window window) {
    if (!wm || window == None) return;
    
    // Update taskbar focus state - temporarily commented for build
    // panel_set_focused_window(&wm->panel, window);
    
    // Set input focus
    XSetInputFocus(wm->display, window, RevertToPointerRoot, CurrentTime);
    
    // Raise window to top
    XRaiseWindow(wm->display, window);
    
    // Update window border to indicate focus
    XSetWindowBorderWidth(wm->display, window, 3);
    XSetWindowBorder(wm->display, window, 0x00FF00); // Green for focused
}

// Application launching
void wm_launch_terminal(WindowManager* wm) {
    if (!wm) return;
    
    // Launch a terminal emulator
    if (fork() == 0) {
        // Child process
        execlp("xterm", "xterm", NULL);
        execlp("gnome-terminal", "gnome-terminal", NULL);
        execlp("konsole", "konsole", NULL);
        exit(1);
    }
}

void wm_toggle_desktop(WindowManager* wm) {
    if (!wm) return;
    
    static bool desktop_visible = false;
    desktop_visible = !desktop_visible;
    
    Workspace* ws = &wm->workspace_manager.workspaces[wm->current_workspace];
    
    if (desktop_visible) {
        // Hide all windows
        for (int i = 0; i < ws->num_windows; i++) {
            XIconifyWindow(wm->display, ws->windows[i], wm->screen);
        }
    } else {
        // Show all windows
        for (int i = 0; i < ws->num_windows; i++) {
            XMapWindow(wm->display, ws->windows[i]);
        }
    }
}

// Desktop background and theming functions
void wm_set_desktop_background(WindowManager* wm) {
    if (!wm) return;
    
    Theme* theme = theme_get_current();
    int screen_width = DisplayWidth(wm->display, wm->screen);
    int screen_height = DisplayHeight(wm->display, wm->screen);
    
    // Create background window
    wm->background = XCreateSimpleWindow(
        wm->display, wm->root,
        0, 0, screen_width, screen_height, 0,
        BlackPixel(wm->display, wm->screen),
        0x1A1A1A // Dark gray background (retro theme background)
    );
    
    // Set window properties
    XSetWindowAttributes attr;
    attr.override_redirect = True;
    XChangeWindowAttributes(wm->display, wm->background, CWOverrideRedirect, &attr);
    
    // Map the background window
    XMapWindow(wm->display, wm->background);
    
    // Lower it to the bottom of the stack
    XLowerWindow(wm->display, wm->background);
    
    printf("Desktop background set with theme: %s\n", theme->name);
}

void wm_change_theme(WindowManager* wm, Theme* theme) {
    if (!wm || !theme) return;
    
    // Set new theme
    theme_set_current(theme);
    
    // Update desktop background
    wm_set_desktop_background(wm);
    
    // Update all window decorations
    wm_redraw_all_windows(wm);
    
    printf("Changed theme to: %s\n", theme->name);
}

void wm_redraw_all_windows(WindowManager* wm) {
    if (!wm) return;
    
    // Redecorate all windows in all workspaces
    for (int ws = 0; ws < wm->num_workspaces; ws++) {
        Workspace* workspace = &wm->workspace_manager.workspaces[ws];
        for (int i = 0; i < workspace->num_windows; i++) {
            Window win = workspace->windows[i];
            // Redraw window decorations with new theme
            wm_decorate_window(wm, win);
        }
    }
}

void wm_decorate_window(WindowManager* wm, Window win) {
    if (!wm || win == None) return;
    
    // Simple border for now - theme system temporarily disabled for build
    XSetWindowBorderWidth(wm->display, win, 2);
    XSetWindowBorder(wm->display, win, 0x00FF00); // Green border
}

// Tiling management implementation
void wm_init_tiling(WindowManager* wm) {
    if (!wm) return;
    
    Screen* screen = DefaultScreenOfDisplay(wm->display);
    int screen_width = WidthOfScreen(screen);
    int screen_height = HeightOfScreen(screen);
    
    if (!tiling_init(&wm->tiling, wm->display, wm->root, screen_width, screen_height)) {
        fprintf(stderr, "Failed to initialize tiling manager\n");
        return;
    }
    
    // Set usable area to account for panel (assuming 48px panel at bottom)
    tiling_set_usable_area(&wm->tiling, 0, 0, screen_width, screen_height - 48);
}

void wm_handle_tiling_events(WindowManager* wm, XEvent* e) {
    if (!wm || !e) return;
    
    switch (e->type) {
        case KeyPress:
            // Handle tiling keyboard shortcuts
            // These would be added to the key binding system
            break;
        case MapRequest:
            // Add new windows to tiling if not floating
            if (wm->tiling.current_layout != LAYOUT_FLOATING) {
                wm_add_window_to_tiling(wm, e->xmaprequest.window);
            }
            break;
        case UnmapNotify:
        case DestroyNotify:
            // Remove windows from tiling
            wm_remove_window_from_tiling(wm, e->xunmap.window);
            break;
    }
}

void wm_add_window_to_tiling(WindowManager* wm, Window win) {
    if (!wm || win == None) return;
    
    // Skip certain window types
    // TODO: Check window type atoms
    
    tiling_add_window(&wm->tiling, win);
}

void wm_remove_window_from_tiling(WindowManager* wm, Window win) {
    if (!wm || win == None) return;
    
    tiling_remove_window(&wm->tiling, win);
}

// Dialog management functions
void wm_init_dialogs(WindowManager* wm) {
    if (!wm) return;
    
    if (!dialog_init(&wm->dialogs, wm->display, wm->root)) {
        fprintf(stderr, "Failed to initialize dialog manager\n");
    }
}

void wm_handle_dialog_events(WindowManager* wm, XEvent* e) {
    if (!wm) return;
    
    dialog_handle_event(&wm->dialogs, e);
}

DialogResult wm_show_message_dialog(WindowManager* wm, MessageType type, const char* title, const char* message) {
    if (!wm) {
        DialogResult result = {0};
        return result;
    }
    
    return dialog_show_message(&wm->dialogs, type, title, message);
}

DialogResult wm_show_file_dialog(WindowManager* wm, const char* title, const char* default_path) {
    if (!wm) {
        DialogResult result = {0};
        return result;
    }
    
    return dialog_show_file_picker(&wm->dialogs, title, default_path);
}

DialogResult wm_show_color_dialog(WindowManager* wm, const char* title, unsigned long default_color) {
    if (!wm) {
        DialogResult result = {0};
        return result;
    }
    
    return dialog_show_color_picker(&wm->dialogs, title, default_color);
}

DialogResult wm_show_input_dialog(WindowManager* wm, const char* title, const char* message, const char* default_text) {
    if (!wm) {
        DialogResult result = {0};
        return result;
    }
    
    return dialog_show_input(&wm->dialogs, title, message, default_text);
}

// Switcher management functions
void wm_init_switcher(WindowManager* wm) {
    if (!wm) return;
    
    // Initialize window stack first if not already done
    static WindowStack window_stack;
    static bool stack_initialized = false;
    
    if (!stack_initialized) {
        window_stack_init(&window_stack, 64);
        stack_initialized = true;
    }
    
    if (!switcher_init(&wm->switcher_manager, wm->display, wm->root, wm->screen, &window_stack)) {
        fprintf(stderr, "Failed to initialize switcher manager\n");
    }
}

bool wm_handle_switcher_events(WindowManager* wm, XEvent* e) {
    if (!wm) return false;
    
    return switcher_handle_event(&wm->switcher_manager, e);
}

void wm_toggle_switcher(WindowManager* wm) {
    if (!wm) return;
    
    if (wm_is_switcher_active(wm)) {
        switcher_hide(&wm->switcher_manager);
    } else {
        switcher_show(&wm->switcher_manager);
    }
}

bool wm_is_switcher_active(WindowManager* wm) {
    if (!wm) return false;
    
    return switcher_is_active(&wm->switcher_manager);
}

// Plugin management functions
void wm_init_plugins(WindowManager* wm) {
    if (!wm) return;
    
    // Initialize plugin manager with default plugin directory
    if (!plugin_manager_init(&wm->plugin_manager, wm->display, wm->root, wm->screen, "./plugins")) {
        fprintf(stderr, "Failed to initialize plugin manager\n");
        return;
    }
    
    // Set window manager data for plugins
    wm->plugin_manager.plugins = NULL; // Will be populated when plugins are loaded
    
    // Discover available plugins
    int found = plugin_manager_discover(&wm->plugin_manager);
    printf("Found %d plugins in directory\n", found);
    
    // Load all discovered plugins (optional - could be configurable)
    plugin_manager_log(&wm->plugin_manager, "system", "Plugin system initialized");
}

void wm_cleanup_plugins(WindowManager* wm) {
    if (!wm) return;
    
    plugin_manager_cleanup(&wm->plugin_manager);
}

void wm_update_plugins(WindowManager* wm, double delta_time) {
    if (!wm) return;
    
    plugin_manager_update(&wm->plugin_manager, delta_time);
}

void wm_render_plugins(WindowManager* wm) {
    if (!wm) return;
    
    plugin_manager_render(&wm->plugin_manager);
}

void wm_broadcast_plugin_event(WindowManager* wm, PluginEventType type, Window window, void* data, size_t data_size) {
    if (!wm) return;
    
    PluginEvent event = {
        .type = type,
        .window = window,
        .data = data,
        .data_size = data_size
    };
    
    plugin_manager_broadcast_event(&wm->plugin_manager, &event);
}

// Monitor management functions
void wm_init_monitors(WindowManager* wm) {
    if (!wm) return;
    
    if (!monitor_manager_init(&wm->monitor_manager, wm->display, wm->root, wm->screen)) {
        fprintf(stderr, "Failed to initialize monitor manager\n");
        return;
    }
    
    printf("Monitor system initialized: %d monitor(s)\n", 
           monitor_manager_get_count(&wm->monitor_manager));
}

void wm_cleanup_monitors(WindowManager* wm) {
    if (!wm) return;
    
    monitor_manager_cleanup(&wm->monitor_manager);
}

bool wm_handle_monitor_events(WindowManager* wm, XEvent* e) {
    if (!wm) return false;
    
    return monitor_manager_handle_event(&wm->monitor_manager, e);
}

Monitor* wm_get_primary_monitor(WindowManager* wm) {
    if (!wm) return NULL;
    
    return monitor_manager_get_primary(&wm->monitor_manager);
}

Monitor* wm_get_monitor_at(WindowManager* wm, int x, int y) {
    if (!wm) return NULL;
    
    return monitor_manager_get_at_position(&wm->monitor_manager, x, y);
}

int wm_get_monitor_count(WindowManager* wm) {
    if (!wm) return 0;
    
    return monitor_manager_get_count(&wm->monitor_manager);
}
