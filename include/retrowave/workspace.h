#ifndef RETROWAVE_WORKSPACE_H
#define RETROWAVE_WORKSPACE_H

#include <X11/Xlib.h>
#include <stdbool.h>

#define MAX_WORKSPACES 8

// Workspace structure
typedef struct {
    Window root_window;
    int id;
    char name[32];
    bool active;
    Window *windows;
    int num_windows;
    int capacity;
} Workspace;

// Workspace manager
typedef struct {
    Workspace workspaces[MAX_WORKSPACES];
    int current_workspace;
    int num_workspaces;
    Display *display;
    Window root;
} WorkspaceManager;

// Initialize workspace manager
bool workspace_manager_init(WorkspaceManager *wsm, Display *dpy, Window root);

// Switch to a specific workspace
bool workspace_switch_to(WorkspaceManager *wsm, int workspace_id);

// Add a window to a workspace
bool workspace_add_window(WorkspaceManager *wsm, Window win, int workspace_id);

// Remove a window from a workspace
bool workspace_remove_window(WorkspaceManager *wsm, Window win);

// Move a window to a different workspace
bool workspace_move_window(WorkspaceManager *wsm, Window win, int target_workspace);

// Get the workspace containing a window
int workspace_get_window_workspace(WorkspaceManager *wsm, Window win);

// Show/hide workspace windows
void workspace_show(WorkspaceManager *wsm, int workspace_id);
void workspace_hide(WorkspaceManager *wsm, int workspace_id);
void workspace_show_windows(WorkspaceManager *wsm, int workspace_id);
void workspace_hide_windows(WorkspaceManager *wsm, int workspace_id);

// Set workspace name
void workspace_set_name(WorkspaceManager *wsm, int workspace_id, const char *name);

// Get current workspace
int workspace_get_current(WorkspaceManager *wsm);

// Cleanup workspace manager
void workspace_manager_cleanup(WorkspaceManager *wsm);

#endif // RETROWAVE_WORKSPACE_H
