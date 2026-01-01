// MATE Desktop Workspace Integration - Multi-workspace support compatible with Linux MATE
#include "retrowave/mate_workspace.h"
#include "retrowave/fluent_animations.h"
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// EWMH atoms for workspace management
static Atom NET_CURRENT_DESKTOP;
static Atom NET_NUMBER_OF_DESKTOPS;
static Atom NET_DESKTOP_NAMES;
static Atom NET_DESKTOP_GEOMETRY;
static Atom NET_DESKTOP_VIEWPORT;
static Atom NET_WORKAREA;
static Atom NET_WM_DESKTOP;
static Atom NET_SHOWING_DESKTOP;
static Atom NET_CLIENT_LIST;
static Atom NET_CLIENT_LIST_STACKING;
static Atom NET_ACTIVE_WINDOW;

// Workspace manager state
static Display *ws_display = NULL;
static Window ws_root = None;
static int ws_screen = 0;

// Workspace data
#define MAX_WORKSPACES 16
#define MAX_WINDOWS_PER_WORKSPACE 64

typedef struct {
    int id;
    char name[64];
    Window windows[MAX_WINDOWS_PER_WORKSPACE];
    int num_windows;
    bool visible;
} MateWorkspace;

static MateWorkspace workspaces[MAX_WORKSPACES];
static int num_workspaces = 4;  // Default 4 workspaces
static int current_workspace = 0;
static int screen_width = 0;
static int screen_height = 0;

// Initialize EWMH atoms
static void init_atoms(Display *dpy) {
    NET_CURRENT_DESKTOP = XInternAtom(dpy, "_NET_CURRENT_DESKTOP", False);
    NET_NUMBER_OF_DESKTOPS = XInternAtom(dpy, "_NET_NUMBER_OF_DESKTOPS", False);
    NET_DESKTOP_NAMES = XInternAtom(dpy, "_NET_DESKTOP_NAMES", False);
    NET_DESKTOP_GEOMETRY = XInternAtom(dpy, "_NET_DESKTOP_GEOMETRY", False);
    NET_DESKTOP_VIEWPORT = XInternAtom(dpy, "_NET_DESKTOP_VIEWPORT", False);
    NET_WORKAREA = XInternAtom(dpy, "_NET_WORKAREA", False);
    NET_WM_DESKTOP = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
    NET_SHOWING_DESKTOP = XInternAtom(dpy, "_NET_SHOWING_DESKTOP", False);
    NET_CLIENT_LIST = XInternAtom(dpy, "_NET_CLIENT_LIST", False);
    NET_CLIENT_LIST_STACKING = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    NET_ACTIVE_WINDOW = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
}

// Set EWMH property on root window
static void set_root_property_cardinal(Atom prop, long value) {
    XChangeProperty(ws_display, ws_root, prop, XA_CARDINAL, 32,
                   PropModeReplace, (unsigned char *)&value, 1);
}

static void set_root_property_cardinal_array(Atom prop, long *values, int count) {
    XChangeProperty(ws_display, ws_root, prop, XA_CARDINAL, 32,
                   PropModeReplace, (unsigned char *)values, count);
}

// Initialize workspace manager
bool mate_workspace_init(Display *dpy, Window root, int screen,
                         int num_ws, int scr_width, int scr_height) {
    ws_display = dpy;
    ws_root = root;
    ws_screen = screen;
    screen_width = scr_width;
    screen_height = scr_height;
    
    // Initialize atoms
    init_atoms(dpy);
    
    // Set number of workspaces
    num_workspaces = (num_ws > 0 && num_ws <= MAX_WORKSPACES) ? num_ws : 4;
    
    // Initialize workspace data
    for (int i = 0; i < num_workspaces; i++) {
        workspaces[i].id = i;
        snprintf(workspaces[i].name, sizeof(workspaces[i].name), "Workspace %d", i + 1);
        workspaces[i].num_windows = 0;
        workspaces[i].visible = (i == 0);
        memset(workspaces[i].windows, 0, sizeof(workspaces[i].windows));
    }
    
    current_workspace = 0;
    
    // Set EWMH properties
    set_root_property_cardinal(NET_NUMBER_OF_DESKTOPS, num_workspaces);
    set_root_property_cardinal(NET_CURRENT_DESKTOP, current_workspace);
    
    // Set desktop geometry
    long geometry[2] = { screen_width, screen_height };
    set_root_property_cardinal_array(NET_DESKTOP_GEOMETRY, geometry, 2);
    
    // Set viewport (all at 0,0 for non-large desktop mode)
    long *viewports = calloc(num_workspaces * 2, sizeof(long));
    set_root_property_cardinal_array(NET_DESKTOP_VIEWPORT, viewports, num_workspaces * 2);
    free(viewports);
    
    // Set workarea (full screen minus panel)
    int panel_height = 28;  // Win3.1 style panel
    long *workareas = malloc(num_workspaces * 4 * sizeof(long));
    for (int i = 0; i < num_workspaces; i++) {
        workareas[i * 4 + 0] = 0;                          // x
        workareas[i * 4 + 1] = 0;                          // y
        workareas[i * 4 + 2] = screen_width;               // width
        workareas[i * 4 + 3] = screen_height - panel_height; // height
    }
    set_root_property_cardinal_array(NET_WORKAREA, workareas, num_workspaces * 4);
    free(workareas);
    
    // Set desktop names
    char names_buffer[1024];
    int offset = 0;
    for (int i = 0; i < num_workspaces; i++) {
        int len = strlen(workspaces[i].name) + 1;
        memcpy(names_buffer + offset, workspaces[i].name, len);
        offset += len;
    }
    
    Atom utf8_string = XInternAtom(dpy, "UTF8_STRING", False);
    XChangeProperty(dpy, root, NET_DESKTOP_NAMES, utf8_string, 8,
                   PropModeReplace, (unsigned char *)names_buffer, offset);
    
    printf("MATE workspace manager initialized with %d workspaces\n", num_workspaces);
    return true;
}

// Cleanup workspace manager
void mate_workspace_cleanup(void) {
    // Clear all workspace data
    for (int i = 0; i < MAX_WORKSPACES; i++) {
        workspaces[i].num_windows = 0;
    }
    ws_display = NULL;
    ws_root = None;
}

// Add window to workspace
void mate_workspace_add_window(Window win, int workspace_id) {
    if (workspace_id < 0 || workspace_id >= num_workspaces) {
        workspace_id = current_workspace;
    }
    
    MateWorkspace *ws = &workspaces[workspace_id];
    
    // Check if already in workspace
    for (int i = 0; i < ws->num_windows; i++) {
        if (ws->windows[i] == win) return;
    }
    
    // Add to workspace
    if (ws->num_windows < MAX_WINDOWS_PER_WORKSPACE) {
        ws->windows[ws->num_windows++] = win;
        
        // Set _NET_WM_DESKTOP property
        XChangeProperty(ws_display, win, NET_WM_DESKTOP, XA_CARDINAL, 32,
                       PropModeReplace, (unsigned char *)&workspace_id, 1);
        
        // Update client list
        mate_workspace_update_client_list();
        
        // Show/hide based on current workspace
        if (workspace_id == current_workspace) {
            XMapWindow(ws_display, win);
        } else {
            XUnmapWindow(ws_display, win);
        }
    }
}

// Remove window from workspace
void mate_workspace_remove_window(Window win) {
    for (int ws_id = 0; ws_id < num_workspaces; ws_id++) {
        MateWorkspace *ws = &workspaces[ws_id];
        
        for (int i = 0; i < ws->num_windows; i++) {
            if (ws->windows[i] == win) {
                // Shift remaining windows
                memmove(&ws->windows[i], &ws->windows[i + 1],
                       (ws->num_windows - i - 1) * sizeof(Window));
                ws->num_windows--;
                
                mate_workspace_update_client_list();
                return;
            }
        }
    }
}

// Move window to different workspace
void mate_workspace_move_window(Window win, int target_workspace) {
    if (target_workspace < 0 || target_workspace >= num_workspaces) return;
    
    // Find current workspace
    int source_workspace = -1;
    for (int ws_id = 0; ws_id < num_workspaces; ws_id++) {
        MateWorkspace *ws = &workspaces[ws_id];
        for (int i = 0; i < ws->num_windows; i++) {
            if (ws->windows[i] == win) {
                source_workspace = ws_id;
                break;
            }
        }
        if (source_workspace >= 0) break;
    }
    
    if (source_workspace < 0 || source_workspace == target_workspace) return;
    
    // Remove from source
    MateWorkspace *src = &workspaces[source_workspace];
    for (int i = 0; i < src->num_windows; i++) {
        if (src->windows[i] == win) {
            memmove(&src->windows[i], &src->windows[i + 1],
                   (src->num_windows - i - 1) * sizeof(Window));
            src->num_windows--;
            break;
        }
    }
    
    // Add to target
    MateWorkspace *dst = &workspaces[target_workspace];
    if (dst->num_windows < MAX_WINDOWS_PER_WORKSPACE) {
        dst->windows[dst->num_windows++] = win;
    }
    
    // Update property
    XChangeProperty(ws_display, win, NET_WM_DESKTOP, XA_CARDINAL, 32,
                   PropModeReplace, (unsigned char *)&target_workspace, 1);
    
    // Update visibility
    if (target_workspace == current_workspace) {
        XMapWindow(ws_display, win);
    } else {
        XUnmapWindow(ws_display, win);
    }
    
    mate_workspace_update_client_list();
}

// Switch to workspace with animation
void mate_workspace_switch(int workspace_id, bool animate) {
    if (workspace_id < 0 || workspace_id >= num_workspaces) return;
    if (workspace_id == current_workspace) return;
    
    int old_workspace = current_workspace;
    current_workspace = workspace_id;
    
    // Update EWMH property
    set_root_property_cardinal(NET_CURRENT_DESKTOP, current_workspace);
    
    // Hide windows from old workspace
    MateWorkspace *old_ws = &workspaces[old_workspace];
    for (int i = 0; i < old_ws->num_windows; i++) {
        if (animate) {
            // Animate slide out
            int direction = (workspace_id > old_workspace) ? -1 : 1;
            XWindowAttributes attr;
            if (XGetWindowAttributes(ws_display, old_ws->windows[i], &attr)) {
                fluent_animate_position(old_ws->windows[i],
                                       attr.x, attr.y,
                                       attr.x + direction * screen_width, attr.y,
                                       0.3, EASING_IN_OUT_CUBIC);
            }
        }
        XUnmapWindow(ws_display, old_ws->windows[i]);
    }
    old_ws->visible = false;
    
    // Show windows from new workspace
    MateWorkspace *new_ws = &workspaces[workspace_id];
    for (int i = 0; i < new_ws->num_windows; i++) {
        XMapWindow(ws_display, new_ws->windows[i]);
        
        if (animate) {
            // Animate slide in
            int direction = (workspace_id > old_workspace) ? 1 : -1;
            XWindowAttributes attr;
            if (XGetWindowAttributes(ws_display, new_ws->windows[i], &attr)) {
                // Start from off-screen
                XMoveWindow(ws_display, new_ws->windows[i], 
                           attr.x - direction * screen_width, attr.y);
                
                fluent_animate_position(new_ws->windows[i],
                                       attr.x - direction * screen_width, attr.y,
                                       attr.x, attr.y,
                                       0.3, EASING_OUT_CUBIC);
            }
        }
    }
    new_ws->visible = true;
    
    XFlush(ws_display);
    printf("Switched to workspace %d (%s)\n", workspace_id + 1, new_ws->name);
}

// Switch to next/previous workspace
void mate_workspace_next(bool animate) {
    int next = (current_workspace + 1) % num_workspaces;
    mate_workspace_switch(next, animate);
}

void mate_workspace_prev(bool animate) {
    int prev = (current_workspace - 1 + num_workspaces) % num_workspaces;
    mate_workspace_switch(prev, animate);
}

// Get current workspace
int mate_workspace_get_current(void) {
    return current_workspace;
}

// Get number of workspaces
int mate_workspace_get_count(void) {
    return num_workspaces;
}

// Get workspace name
const char* mate_workspace_get_name(int workspace_id) {
    if (workspace_id < 0 || workspace_id >= num_workspaces) return NULL;
    return workspaces[workspace_id].name;
}

// Set workspace name
void mate_workspace_set_name(int workspace_id, const char *name) {
    if (workspace_id < 0 || workspace_id >= num_workspaces) return;
    strncpy(workspaces[workspace_id].name, name, 63);
    workspaces[workspace_id].name[63] = '\0';
    
    // Update EWMH property
    char names_buffer[1024];
    int offset = 0;
    for (int i = 0; i < num_workspaces; i++) {
        int len = strlen(workspaces[i].name) + 1;
        memcpy(names_buffer + offset, workspaces[i].name, len);
        offset += len;
    }
    
    Atom utf8_string = XInternAtom(ws_display, "UTF8_STRING", False);
    XChangeProperty(ws_display, ws_root, NET_DESKTOP_NAMES, utf8_string, 8,
                   PropModeReplace, (unsigned char *)names_buffer, offset);
}

// Get windows in workspace
int mate_workspace_get_windows(int workspace_id, Window *windows, int max_windows) {
    if (workspace_id < 0 || workspace_id >= num_workspaces) return 0;
    
    MateWorkspace *ws = &workspaces[workspace_id];
    int count = (ws->num_windows < max_windows) ? ws->num_windows : max_windows;
    
    memcpy(windows, ws->windows, count * sizeof(Window));
    return count;
}

// Get workspace for window
int mate_workspace_get_for_window(Window win) {
    for (int ws_id = 0; ws_id < num_workspaces; ws_id++) {
        MateWorkspace *ws = &workspaces[ws_id];
        for (int i = 0; i < ws->num_windows; i++) {
            if (ws->windows[i] == win) {
                return ws_id;
            }
        }
    }
    return -1;
}

// Update _NET_CLIENT_LIST
void mate_workspace_update_client_list(void) {
    // Collect all windows
    Window all_windows[MAX_WORKSPACES * MAX_WINDOWS_PER_WORKSPACE];
    int total = 0;
    
    for (int ws_id = 0; ws_id < num_workspaces; ws_id++) {
        MateWorkspace *ws = &workspaces[ws_id];
        for (int i = 0; i < ws->num_windows; i++) {
            all_windows[total++] = ws->windows[i];
        }
    }
    
    XChangeProperty(ws_display, ws_root, NET_CLIENT_LIST, XA_WINDOW, 32,
                   PropModeReplace, (unsigned char *)all_windows, total);
    XChangeProperty(ws_display, ws_root, NET_CLIENT_LIST_STACKING, XA_WINDOW, 32,
                   PropModeReplace, (unsigned char *)all_windows, total);
}

// Handle EWMH client messages
bool mate_workspace_handle_client_message(XClientMessageEvent *ev) {
    if (ev->message_type == NET_CURRENT_DESKTOP) {
        // Request to switch desktop
        int target = ev->data.l[0];
        mate_workspace_switch(target, true);
        return true;
    }
    else if (ev->message_type == NET_WM_DESKTOP) {
        // Request to move window to desktop
        Window win = ev->window;
        int target = ev->data.l[0];
        
        if (target == 0xFFFFFFFF) {
            // Sticky window - show on all desktops
            // For now, just keep on current
        } else {
            mate_workspace_move_window(win, target);
        }
        return true;
    }
    else if (ev->message_type == NET_ACTIVE_WINDOW) {
        // Request to activate window
        Window win = ev->window;
        int ws = mate_workspace_get_for_window(win);
        
        if (ws >= 0 && ws != current_workspace) {
            mate_workspace_switch(ws, true);
        }
        
        XRaiseWindow(ws_display, win);
        XSetInputFocus(ws_display, win, RevertToPointerRoot, CurrentTime);
        return true;
    }
    
    return false;
}

// Toggle show desktop
static bool showing_desktop = false;
static Window saved_focus = None;

void mate_workspace_toggle_show_desktop(void) {
    showing_desktop = !showing_desktop;
    
    MateWorkspace *ws = &workspaces[current_workspace];
    
    if (showing_desktop) {
        // Save current focus
        int revert;
        XGetInputFocus(ws_display, &saved_focus, &revert);
        
        // Minimize all windows
        for (int i = 0; i < ws->num_windows; i++) {
            XUnmapWindow(ws_display, ws->windows[i]);
        }
        
        // Focus root
        XSetInputFocus(ws_display, ws_root, RevertToPointerRoot, CurrentTime);
    } else {
        // Restore all windows
        for (int i = 0; i < ws->num_windows; i++) {
            XMapWindow(ws_display, ws->windows[i]);
        }
        
        // Restore focus
        if (saved_focus != None) {
            XSetInputFocus(ws_display, saved_focus, RevertToPointerRoot, CurrentTime);
        }
    }
    
    // Update property
    long val = showing_desktop ? 1 : 0;
    XChangeProperty(ws_display, ws_root, NET_SHOWING_DESKTOP, XA_CARDINAL, 32,
                   PropModeReplace, (unsigned char *)&val, 1);
    
    XFlush(ws_display);
}

// Check if showing desktop
bool mate_workspace_is_showing_desktop(void) {
    return showing_desktop;
}
