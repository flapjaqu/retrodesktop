// src/panel/panel_utils.c
#include <X11/Xlib.h>
#include <X11/Xft/Xft.h>
#include <string.h>
#include "retrowave/panel.h"
#include "retrowave/theme.h"

/**
 * Update a task's title
 * @param panel Panel structure
 * @param window Window to update
 * @param title New window title
 */
void panel_update_task(Panel *panel, Window window, const char *title) {
    if (!panel || !title) return;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            free(panel->tasks[i].title);
            panel->tasks[i].title = strdup(title);
            panel_render(panel);
            break;
        }
    }
}

/**
 * Set a task as active/inactive
 * @param panel Panel structure
 * @param window Window to update
 * @param active Whether the window is active
 */
void panel_set_task_active(Panel *panel, Window window, bool active) {
    if (!panel) return;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            panel->tasks[i].active = active;
            panel_render(panel);
            break;
        }
    }
}

/**
 * Show the panel
 * @param panel Panel structure
 */
void panel_show(Panel *panel) {
    if (!panel || !panel->auto_hidden) return;
    
    XMapWindow(panel->display, panel->window);
    XRaiseWindow(panel->display, panel->window);
    panel->auto_hidden = false;
    panel_render(panel);
}

/**
 * Hide the panel
 * @param panel Panel structure
 */
void panel_hide(Panel *panel) {
    if (!panel || !panel->auto_hide || panel->auto_hidden) return;
    
    XUnmapWindow(panel->display, panel->window);
    panel->auto_hidden = true;
}

/**
 * Toggle panel visibility
 * @param panel Panel structure
 */
void panel_toggle_visibility(Panel *panel) {
    if (!panel) return;
    
    if (panel->auto_hidden) {
        panel_show(panel);
    } else {
        panel_hide(panel);
    }
}

/**
 * Check if the panel is running
 * @param panel Panel structure
 * @return true if running, false otherwise
 */
bool panel_is_running(const Panel *panel) {
    return panel && panel->running;
}

/**
 * Set the task click callback
 * @param panel Panel structure
 * @param callback Callback function
 * @param userdata User data to pass to the callback
 */
void panel_set_task_click_callback(Panel *panel, 
                                  void (*callback)(Window, void*), 
                                  void *userdata) {
    if (panel) {
        panel->on_task_click = callback;
        panel->userdata = userdata;
    }
}
