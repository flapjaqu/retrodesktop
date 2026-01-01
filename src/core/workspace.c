#include "retrowave/workspace.h"
#include <X11/Xlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Initialize workspace manager
bool workspace_manager_init(WorkspaceManager *wsm, Display *dpy, Window root) {
    if (!wsm || !dpy) return false;
    
    wsm->display = dpy;
    wsm->root = root;
    wsm->current_workspace = 0;
    wsm->num_workspaces = MAX_WORKSPACES;
    
    // Initialize each workspace
    for (int i = 0; i < MAX_WORKSPACES; i++) {
        wsm->workspaces[i].id = i;
        wsm->workspaces[i].active = (i == 0);
        wsm->workspaces[i].num_windows = 0;
        wsm->workspaces[i].capacity = 10;
        wsm->workspaces[i].windows = calloc(10, sizeof(Window));
        
        // Set default workspace names
        snprintf(wsm->workspaces[i].name, sizeof(wsm->workspaces[i].name), 
                "Workspace %d", i + 1);
    }
    
    return true;
}

// Switch to a specific workspace
bool workspace_switch_to(WorkspaceManager *wsm, int workspace_id) {
    if (!wsm || workspace_id < 0 || workspace_id >= MAX_WORKSPACES) return false;
    
    if (workspace_id == wsm->current_workspace) return true;
    
    // Hide current workspace windows
    workspace_hide(wsm, wsm->current_workspace);
    
    // Show new workspace windows
    workspace_show(wsm, workspace_id);
    
    // Update current workspace
    wsm->workspaces[wsm->current_workspace].active = false;
    wsm->workspaces[workspace_id].active = true;
    wsm->current_workspace = workspace_id;
    
    printf("Switched to workspace %d: %s\n", workspace_id + 1, 
           wsm->workspaces[workspace_id].name);
    
    return true;
}

// Add a window to a workspace
bool workspace_add_window(WorkspaceManager *wsm, Window win, int workspace_id) {
    if (!wsm || workspace_id < 0 || workspace_id >= MAX_WORKSPACES) return false;
    
    Workspace *ws = &wsm->workspaces[workspace_id];
    
    // Check if window already exists
    for (int i = 0; i < ws->num_windows; i++) {
        if (ws->windows[i] == win) return true;
    }
    
    // Resize array if needed
    if (ws->num_windows >= ws->capacity) {
        ws->capacity *= 2;
        ws->windows = realloc(ws->windows, ws->capacity * sizeof(Window));
        if (!ws->windows) return false;
    }
    
    // Add window
    ws->windows[ws->num_windows++] = win;
    
    // Show window if this is the current workspace
    if (workspace_id == wsm->current_workspace) {
        XMapWindow(wsm->display, win);
    } else {
        XUnmapWindow(wsm->display, win);
    }
    
    return true;
}

// Remove a window from a workspace
bool workspace_remove_window(WorkspaceManager *wsm, Window win) {
    if (!wsm) return false;
    
    // Find which workspace contains this window
    int workspace_id = workspace_get_window_workspace(wsm, win);
    if (workspace_id < 0) return false;
    
    Workspace *ws = &wsm->workspaces[workspace_id];
    
    // Find and remove the window
    for (int i = 0; i < ws->num_windows; i++) {
        if (ws->windows[i] == win) {
            // Shift remaining windows
            memmove(&ws->windows[i], &ws->windows[i + 1], 
                   (ws->num_windows - i - 1) * sizeof(Window));
            ws->num_windows--;
            return true;
        }
    }
    
    return false;
}

// Move a window to a different workspace
bool workspace_move_window(WorkspaceManager *wsm, Window win, int target_workspace) {
    if (!wsm || target_workspace < 0 || target_workspace >= MAX_WORKSPACES) return false;
    
    // Find current workspace
    int current_workspace = workspace_get_window_workspace(wsm, win);
    if (current_workspace < 0) return false;
    
    if (current_workspace == target_workspace) return true;
    
    // Remove from current workspace
    workspace_remove_window(wsm, win);
    
    // Add to target workspace
    workspace_add_window(wsm, win, target_workspace);
    
    printf("Moved window to workspace %d: %s\n", target_workspace + 1, 
           wsm->workspaces[target_workspace].name);
    
    return true;
}

// Get the workspace containing a window
int workspace_get_window_workspace(WorkspaceManager *wsm, Window win) {
    if (!wsm) return -1;
    
    for (int i = 0; i < MAX_WORKSPACES; i++) {
        Workspace *ws = &wsm->workspaces[i];
        for (int j = 0; j < ws->num_windows; j++) {
            if (ws->windows[j] == win) return i;
        }
    }
    
    return -1;
}

// Show workspace windows
void workspace_show(WorkspaceManager *wsm, int workspace_id) {
    if (!wsm || workspace_id < 0 || workspace_id >= MAX_WORKSPACES) return;
    
    Workspace *ws = &wsm->workspaces[workspace_id];
    for (int i = 0; i < ws->num_windows; i++) {
        XMapWindow(wsm->display, ws->windows[i]);
    }
}

// Hide workspace windows
void workspace_hide(WorkspaceManager *wsm, int workspace_id) {
    if (!wsm || workspace_id < 0 || workspace_id >= MAX_WORKSPACES) return;
    
    Workspace *ws = &wsm->workspaces[workspace_id];
    for (int i = 0; i < ws->num_windows; i++) {
        XUnmapWindow(wsm->display, ws->windows[i]);
    }
}

// Set workspace name
void workspace_set_name(WorkspaceManager *wsm, int workspace_id, const char *name) {
    if (!wsm || !name || workspace_id < 0 || workspace_id >= MAX_WORKSPACES) return;
    
    strncpy(wsm->workspaces[workspace_id].name, name, 
            sizeof(wsm->workspaces[workspace_id].name) - 1);
    wsm->workspaces[workspace_id].name[sizeof(wsm->workspaces[workspace_id].name) - 1] = '\0';
}

// Get current workspace
int workspace_get_current(WorkspaceManager *wsm) {
    if (!wsm) return -1;
    return wsm->current_workspace;
}

// Cleanup workspace manager
void workspace_manager_cleanup(WorkspaceManager *wsm) {
    if (!wsm) return;
    
    for (int i = 0; i < MAX_WORKSPACES; i++) {
        if (wsm->workspaces[i].windows) {
            free(wsm->workspaces[i].windows);
            wsm->workspaces[i].windows = NULL;
        }
    }
}

// Show/hide workspace windows
void workspace_show_windows(WorkspaceManager *wsm, int workspace_id) {
    if (!wsm || workspace_id < 0 || workspace_id >= MAX_WORKSPACES) return;
    
    Workspace *ws = &wsm->workspaces[workspace_id];
    
    for (int i = 0; i < ws->num_windows; i++) {
        XMapWindow(wsm->display, ws->windows[i]);
    }
    
    ws->active = true;
}

void workspace_hide_windows(WorkspaceManager *wsm, int workspace_id) {
    if (!wsm || workspace_id < 0 || workspace_id >= MAX_WORKSPACES) return;
    
    Workspace *ws = &wsm->workspaces[workspace_id];
    
    for (int i = 0; i < ws->num_windows; i++) {
        XUnmapWindow(wsm->display, ws->windows[i]);
    }
    
    ws->active = false;
}
