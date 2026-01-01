/**
 * Window Management Callbacks
 * 
 * Handles window-related callbacks to keep the panel in sync with window operations.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <string.h>
#include "retrowave/wm.h"

/**
 * Called when a new window is mapped (opened)
 */
void wm_on_window_map(WindowManager *wm, Window window) {
    if (!wm || !wm->panel.running) return;
    
    // Get window title
    XTextProperty prop;
    char **list = NULL;
    int count = 0;
    
    if (XGetWMName(wm->display, window, &prop) && prop.value && prop.nitems > 0) {
        if (XmbTextPropertyToTextList(wm->display, &prop, &list, &count) == Success && count > 0 && *list) {
            panel_add_task(&wm->panel, window, *list);
            XFreeStringList(list);
        }
    } else {
        // Fallback to a default name if we can't get the window title
        char default_name[32];
        snprintf(default_name, sizeof(default_name), "Window %lu", window);
        panel_add_task(&wm->panel, window, default_name);
    }
    
    // Update the panel to show the new window
    panel_render(&wm->panel);
}

/**
 * Called when a window is unmapped (closed)
 */
void wm_on_window_unmap(WindowManager *wm, Window window) {
    if (!wm || !wm->panel.running) return;
    
    // Remove the window from the panel
    panel_remove_task(&wm->panel, window);
    
    // Update the panel
    panel_render(&wm->panel);
}

/**
 * Called when a window's title changes
 */
void wm_on_window_title_change(WindowManager *wm, Window window) {
    if (!wm || !wm->panel.running) return;
    
    // Get the new window title
    XTextProperty prop;
    char **list = NULL;
    int count = 0;
    
    if (XGetWMName(wm->display, window, &prop) && prop.value && prop.nitems > 0) {
        if (XmbTextPropertyToTextList(wm->display, &prop, &list, &count) == Success && count > 0 && *list) {
            // Update the task title in the panel
            wm_update_task_title(wm, window);
            XFreeStringList(list);
            
            // Update the panel
            panel_render(&wm->panel);
        }
    }
}

/**
 * Called when window focus changes
 */
void wm_on_focus_change(WindowManager *wm, Window old_win, Window new_win) {
    if (!wm || !wm->panel.running) return;
    
    // Update the panel to reflect the focus change
    wm_update_focused_window(wm, old_win, new_win);
    
    // Update the panel
    panel_render(&wm->panel);
}

/**
 * Called when a window is moved or resized
 */
void wm_on_configure_notify(WindowManager *wm, XConfigureEvent *ev) {
    if (!wm || !wm->panel.running) return;
    
    // If the panel was configured, make sure it stays on top
    if (ev->window == wm->panel.window) {
        XRaiseWindow(wm->display, wm->panel.window);
    }
}

/**
 * Called when a window is minimized
 */
void wm_on_window_minimize(WindowManager *wm, Window window) {
    if (!wm || !wm->panel.running) return;
    
    // Update the task state in the panel
    PanelTask *task = NULL;
    for (int i = 0; i < wm->panel.num_tasks; i++) {
        if (wm->panel.tasks[i].window == window) {
            task = &wm->panel.tasks[i];
            task->minimized = true;
            break;
        }
    }
    
    // Update the panel
    panel_render(&wm->panel);
}

/**
 * Called when a window is restored from being minimized
 */
void wm_on_window_restore(WindowManager *wm, Window window) {
    if (!wm || !wm->panel.running) return;
    
    // Update the task state in the panel
    PanelTask *task = NULL;
    for (int i = 0; i < wm->panel.num_tasks; i++) {
        if (wm->panel.tasks[i].window == window) {
            task = &wm->panel.tasks[i];
            task->minimized = false;
            break;
        }
    }
    
    // Update the panel
    panel_render(&wm->panel);
}
