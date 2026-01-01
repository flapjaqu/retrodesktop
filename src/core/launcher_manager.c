/**
 * Launcher Manager
 * 
 * Manages the application launcher integration with the window manager
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "retrowave/wm.h"
#include "retrowave/launcher.h"

// Global launcher instance
static Launcher *g_launcher = NULL;

// Forward declarations
static void on_app_launch(DesktopEntry *app, void *userdata);
static void on_launcher_close(void *userdata);

/**
 * Initialize launcher manager
 */
bool wm_init_launcher(WindowManager *wm) {
    if (!wm) return false;
    
    // Create launcher instance
    g_launcher = calloc(1, sizeof(Launcher));
    if (!g_launcher) {
        fprintf(stderr, "Failed to allocate launcher\n");
        return false;
    }
    
    // Initialize launcher
    if (!launcher_init(g_launcher, wm->display, wm->screen, wm->root)) {
        fprintf(stderr, "Failed to initialize launcher\n");
        free(g_launcher);
        g_launcher = NULL;
        return false;
    }
    
    // Set callbacks
    launcher_set_callbacks(g_launcher, on_app_launch, on_launcher_close, wm);
    
    // Store launcher reference in WM
    wm->launcher = g_launcher;
    
    printf("Launcher manager initialized\n");
    return true;
}

/**
 * Cleanup launcher manager
 */
void wm_cleanup_launcher(WindowManager *wm) {
    if (!wm || !g_launcher) return;
    
    launcher_cleanup(g_launcher);
    free(g_launcher);
    g_launcher = NULL;
    wm->launcher = NULL;
    
    printf("Launcher manager cleaned up\n");
}

/**
 * Show launcher
 */
void wm_show_launcher(WindowManager *wm) {
    if (!wm || !g_launcher) return;
    
    launcher_show(g_launcher);
}

/**
 * Hide launcher
 */
void wm_hide_launcher(WindowManager *wm) {
    if (!wm || !g_launcher) return;
    
    launcher_hide(g_launcher);
}

/**
 * Toggle launcher visibility
 */
void wm_toggle_launcher(WindowManager *wm) {
    if (!wm || !g_launcher) return;
    
    launcher_toggle(g_launcher);
}

/**
 * Handle launcher events
 */
void wm_handle_launcher_events(WindowManager *wm, XEvent *event) {
    if (!wm || !g_launcher || !event) return;
    
    // Check if event is for launcher
    if (event->xany.window == g_launcher->window ||
        event->xany.window == g_launcher->search_bar ||
        event->xany.window == g_launcher->category_list ||
        event->xany.window == g_launcher->app_list) {
        
        launcher_handle_event(g_launcher, event);
    }
}

/**
 * Update launcher state
 */
void wm_update_launcher(WindowManager *wm) {
    if (!wm || !g_launcher) return;
    
    launcher_update(g_launcher);
}

/**
 * Refresh launcher database
 */
void wm_refresh_launcher(WindowManager *wm) {
    if (!wm || !g_launcher) return;
    
    launcher_refresh_database(g_launcher);
}

// Callback implementations

static void on_app_launch(DesktopEntry *app, void *userdata) {
    WindowManager *wm = (WindowManager *)userdata;
    if (!wm || !app) return;
    
    printf("Launched application: %s\n", app->name);
    
    // TODO: Track launched applications for window assignment
    // This could involve monitoring for new windows and matching them
    // to the launched application based on startup WM class, etc.
}

static void on_launcher_close(void *userdata) {
    WindowManager *wm = (WindowManager *)userdata;
    if (!wm) return;
    
    // Launcher was closed, return focus to previously focused window
    if (wm->focused_window != None) {
        XSetInputFocus(wm->display, wm->focused_window, 
                       RevertToParent, CurrentTime);
    }
}
