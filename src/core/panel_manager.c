/**
 * Panel Manager for RetroFusion Desktop Environment
 * 
 * This file handles the integration between the panel and the window manager,
 * including initialization, event handling, and window management.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <string.h>
#include "retrowave/wm.h"
#include "retrowave/panel.h"
#include "retrowave/theme.h"

// Internal function to find a task by window
static PanelTask* find_task(Panel *panel, Window window) {
    if (!panel || !panel->tasks) return NULL;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            return &panel->tasks[i];
        }
    }
    return NULL;
}

// Callback when a task is clicked in the panel
static void on_task_click(Window window, void *userdata) {
    WindowManager *wm = (WindowManager*)userdata;
    if (!wm) return;
    
    // Find the window in our window list and focus it
    for (int i = 0; i < wm->num_windows; i++) {
        if (wm->windows[i]->window == window) {
            wm_focus_window(wm, wm->windows[i]);
            XRaiseWindow(wm->display, window);
            break;
        }
    }
}

// Initialize the panel in the window manager
void wm_init_panel(WindowManager *wm) {
    if (!wm || !wm->display) return;
    
    // Get screen dimensions
    int screen_width = DisplayWidth(wm->display, wm->screen);
    int screen_height = DisplayHeight(wm->display, wm->screen);
    
    // Initialize panel with full width and default height
    panel_init(&wm->panel, wm->display, wm->root, wm->screen, screen_width);
    
    // Set panel colors from theme
    wm->panel.bg_color = wm->current_theme->panel_bg_color;
    wm->panel.fg_color = wm->current_theme->panel_fg_color;
    wm->panel.active_color = wm->current_theme->panel_active_color;
    wm->panel.hover_color = wm->current_theme->panel_hover_color;
    
    // Set up task click callback
    panel_set_task_click_callback(&wm->panel, on_task_click, wm);
    
    // Set panel to be always on top
    Atom net_wm_state = XInternAtom(wm->display, "_NET_WM_STATE", False);
    Atom net_wm_state_above = XInternAtom(wm->display, "_NET_WM_STATE_ABOVE", False);
    
    XChangeProperty(wm->display, wm->panel.window, net_wm_state, XA_ATOM, 32,
                   PropModeAppend, (unsigned char *)&net_wm_state_above, 1);
    
    // Select events for the panel
    XSelectInput(wm->display, wm->panel.window, 
                ExposureMask | ButtonPressMask | ButtonReleaseMask | 
                PointerMotionMask | EnterWindowMask | LeaveWindowMask);
    
    // Map the panel
    XMapWindow(wm->display, wm->panel.window);
    XRaiseWindow(wm->display, wm->panel.window);
    
    printf("Panel initialized\n");
}

// Update the panel (call this periodically)
void wm_update_panel(WindowManager *wm) {
    if (!wm || !wm->panel.running) return;
    
    // Update the panel (this will handle clock updates, etc.)
    // The panel_render function is called internally by the panel when needed
}

// Handle panel events
void wm_handle_panel_events(WindowManager *wm, XEvent *ev) {
    if (!wm || !ev || !wm->panel.running) return;
    
    // Let the panel handle its own events
    panel_handle_event(&wm->panel, ev);
}

// Update window list in the panel
void wm_update_panel_windows(WindowManager *wm) {
    if (!wm || !wm->panel.running) return;
    
    // First, remove all tasks
    while (wm->panel.num_tasks > 0) {
        panel_remove_task(&wm->panel, wm->panel.tasks[0].window);
    }
    
    // Add all managed windows to the panel
    for (int i = 0; i < wm->num_windows; i++) {
        if (wm->windows[i]) {
            // Get window title
            XTextProperty prop;
            char **list = NULL;
            int count = 0;
            
            if (XGetWMName(wm->display, wm->windows[i]->window, &prop) && prop.value && prop.nitems > 0) {
                if (XmbTextPropertyToTextList(wm->display, &prop, &list, &count) == Success && count > 0 && *list) {
                    panel_add_task(&wm->panel, wm->windows[i]->window, *list);
                    XFreeStringList(list);
                }
            } else {
                // Fallback to a default name if we can't get the window title
                char default_name[32];
                snprintf(default_name, sizeof(default_name), "Window %lu", wm->windows[i]->window);
                panel_add_task(&wm->panel, wm->windows[i]->window, default_name);
            }
            
            // Set active state
            panel_set_task_active(&wm->panel, wm->windows[i]->window, 
                                (wm->focused_window == wm->windows[i]->window));
        }
    }
}

// Clean up panel resources
void wm_cleanup_panel(WindowManager *wm) {
    if (!wm) return;
    
    if (wm->panel.running) {
        panel_cleanup(&wm->panel);
    }
}

// Show the panel
void wm_show_panel(WindowManager *wm) {
    if (!wm || !wm->panel.running || !wm->panel.auto_hidden) return;
    
    panel_show(&wm->panel);
    wm->panel.auto_hidden = false;
}

// Hide the panel
void wm_hide_panel(WindowManager *wm) {
    if (!wm || !wm->panel.running || !wm->panel.auto_hide || wm->panel.auto_hidden) return;
    
    panel_hide(&wm->panel);
    wm->panel.auto_hidden = true;
}

// Toggle panel visibility
void wm_toggle_panel(WindowManager *wm) {
    if (!wm || !wm->panel.running) return;
    
    if (wm->panel.auto_hidden) {
        wm_show_panel(wm);
    } else {
        wm_hide_panel(wm);
    }
}

// Update task title in panel
void wm_update_task_title(WindowManager *wm, Window window) {
    if (!wm || !wm->panel.running) return;
    
    // Get window title
    XTextProperty prop;
    char **list = NULL;
    int count = 0;
    
    if (XGetWMName(wm->display, window, &prop) && prop.value && prop.nitems > 0) {
        if (XmbTextPropertyToTextList(wm->display, &prop, &list, &count) == Success && count > 0 && *list) {
            // Check if task exists
            PanelTask *task = find_task(&wm->panel, window);
            if (task) {
                // Update existing task
                free(task->title);
                task->title = strdup(*list);
            } else {
                // Add new task
                panel_add_task(&wm->panel, window, *list);
            }
            XFreeStringList(list);
        }
    }
}

// Update focused window in panel
void wm_update_focused_window(WindowManager *wm, Window old_win, Window new_win) {
    if (!wm || !wm->panel.running) return;
    
    // Update old focused window
    if (old_win != None) {
        panel_set_task_active(&wm->panel, old_win, false);
    }
    
    // Update new focused window
    if (new_win != None) {
        panel_set_task_active(&wm->panel, new_win, true);
    }
}
