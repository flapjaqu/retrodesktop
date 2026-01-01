/**
 * Panel Task Management
 * 
 * Handles task management for the panel, including adding, removing, and updating tasks.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "retrowave/panel.h"
#include "retrowave/theme.h"

// Internal function declarations
static void update_task_geometry(Panel *panel, int index);
static void render_task(Panel *panel, int index);

/**
 * Add a new task to the panel
 */
bool panel_add_task(Panel *panel, Window window, const char *title) {
    if (!panel || !title) return false;
    
    // Check if task already exists
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            // Update existing task
            free(panel->tasks[i].title);
            panel->tasks[i].title = strdup(title);
            update_task_geometry(panel, i);
            return true;
        }
    }
    
    // Resize tasks array if needed
    if (panel->num_tasks >= panel->max_tasks) {
        int new_max = panel->max_tasks * 2;
        if (new_max < 16) new_max = 16;
        
        PanelTask *new_tasks = realloc(panel->tasks, new_max * sizeof(PanelTask));
        if (!new_tasks) return false;
        
        panel->tasks = new_tasks;
        panel->max_tasks = new_max;
    }
    
    // Add new task
    PanelTask *task = &panel->tasks[panel->num_tasks++];
    memset(task, 0, sizeof(PanelTask));
    
    task->window = window;
    task->title = strdup(title);
    task->active = false;
    task->minimized = false;
    
    // Set initial geometry
    update_task_geometry(panel, panel->num_tasks - 1);
    
    // Request window icon
    // TODO: Implement icon loading
    
    return true;
}

/**
 * Remove a task from the panel
 */
void panel_remove_task(Panel *panel, Window window) {
    if (!panel) return;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            // Free task resources
            free(panel->tasks[i].title);
            
            // Shift remaining tasks
            for (int j = i; j < panel->num_tasks - 1; j++) {
                panel->tasks[j] = panel->tasks[j + 1];
            }
            
            panel->num_tasks--;
            
            // Update geometry for remaining tasks
            for (int j = 0; j < panel->num_tasks; j++) {
                update_task_geometry(panel, j);
            }
            
            break;
        }
    }
}

/**
 * Update task title
 */
void panel_update_task_title(Panel *panel, Window window, const char *title) {
    if (!panel || !title) return;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            free(panel->tasks[i].title);
            panel->tasks[i].title = strdup(title);
            
            // Update task width based on new title
            update_task_geometry(panel, i);
            
            // Redraw the panel
            if (panel->running) {
                XClearArea(panel->display, panel->window, 
                          panel->tasks[i].x, 0,
                          panel->tasks[i].width, panel->height,
                          False);
            }
            break;
        }
    }
}

/**
 * Set task active state
 */
void panel_set_task_active(Panel *panel, Window window, bool active) {
    if (!panel) return;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            if (panel->tasks[i].active != active) {
                panel->tasks[i].active = active;
                
                // Redraw the task
                if (panel->running) {
                    XClearArea(panel->display, panel->window, 
                              panel->tasks[i].x, 0,
                              panel->tasks[i].width, panel->height,
                              False);
                }
            }
            break;
        }
    }
}

/**
 * Set task minimized state
 */
void panel_set_task_minimized(Panel *panel, Window window, bool minimized) {
    if (!panel) return;
    
    for (int i = 0; i < panel->num_tasks; i++) {
        if (panel->tasks[i].window == window) {
            if (panel->tasks[i].minimized != minimized) {
                panel->tasks[i].minimized = minimized;
                
                // Redraw the task
                if (panel->running) {
                    XClearArea(panel->display, panel->window, 
                              panel->tasks[i].x, 0,
                              panel->tasks[i].width, panel->height,
                              False);
                }
            }
            break;
        }
    }
}

/**
 * Update task geometry based on its position in the panel
 */
static void update_task_geometry(Panel *panel, int index) {
    if (!panel || index < 0 || index >= panel->num_tasks) return;
    
    PanelTask *task = &panel->tasks[index];
    
    // Calculate position based on previous tasks
    if (index == 0) {
        task->x = panel->config.padding;
    } else {
        PanelTask *prev = &panel->tasks[index - 1];
        task->x = prev->x + prev->width + panel->config.spacing;
    }
    
    // Calculate width based on title length
    // TODO: Use X11 text extents for more accurate measurement
    int title_width = strlen(task->title) * 8; // Approximate width
    
    // Add space for icon and padding
    task->width = panel->config.icon_size + panel->config.padding * 2 + title_width;
    
    // Ensure minimum width
    if (task->width < 80) {
        task->width = 80;
    }
    
    // If this is the last task, make sure it doesn't overflow
    if (index == panel->num_tasks - 1) {
        int max_width = panel->width - task->x - panel->config.padding;
        if (task->width > max_width) {
            task->width = max_width;
        }
    }
}

/**
 * Render a single task
 */
static void render_task(Panel *panel, int index) {
    if (!panel || index < 0 || index >= panel->num_tasks) return;
    
    PanelTask *task = &panel->tasks[index];
    GC gc = XCreateGC(panel->display, panel->window, 0, NULL);
    
    // Set colors based on state
    if (task->active) {
        XSetForeground(panel->display, gc, panel->active_color);
    } else if (task->minimized) {
        XSetForeground(panel->display, gc, panel->bg_color);
    } else {
        XSetForeground(panel->display, gc, panel->fg_color);
    }
    
    // Draw task background
    XFillRectangle(panel->display, panel->window, gc,
                  task->x, 0, task->width, panel->height);
    
    // Draw border
    XSetForeground(panel->display, gc, panel->border_color);
    XDrawRectangle(panel->display, panel->window, gc,
                  task->x, 0, task->width - 1, panel->height - 1);
    
    // Draw icon (placeholder)
    int icon_x = task->x + panel->config.padding;
    int icon_y = (panel->height - panel->config.icon_size) / 2;
    
    // TODO: Draw actual window icon
    XSetForeground(panel->display, gc, panel->fg_color);
    XDrawRectangle(panel->display, panel->window, gc,
                  icon_x, icon_y,
                  panel->config.icon_size, panel->config.icon_size);
    
    // Draw title
    int text_x = icon_x + panel->config.icon_size + panel->config.padding;
    int text_y = (panel->height + 8) / 2; // Approximate vertical centering
    
    XSetForeground(panel->display, gc, task->minimized ? panel->bg_color : panel->fg_color);
    XDrawString(panel->display, panel->window, gc,
               text_x, text_y,
               task->title, strlen(task->title));
    
    XFreeGC(panel->display, gc);
}

/**
 * Handle task button press
 */
void panel_handle_task_click(Panel *panel, int x, int y, int button) {
    if (!panel) return;
    
    // Find which task was clicked
    for (int i = 0; i < panel->num_tasks; i++) {
        PanelTask *task = &panel->tasks[i];
        
        if (x >= task->x && x < task->x + task->width) {
            // Task was clicked
            if (button == Button1) {
                // Left click - focus or restore window
                if (panel->on_task_click) {
                    panel->on_task_click(task->window, panel->userdata);
                }
            } else if (button == Button2) {
                // Middle click - close window
                if (panel->on_task_middle_click) {
                    panel->on_task_middle_click(task->window, panel->userdata);
                }
            } else if (button == Button3) {
                // Right click - show context menu
                if (panel->on_task_right_click) {
                    panel->on_task_right_click(task->window, panel->userdata);
                }
            }
            break;
        }
    }
}
