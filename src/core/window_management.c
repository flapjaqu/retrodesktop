// src/core/window_management.c
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "retrowave/wm.h"

// Focus a window and update its appearance
void wm_focus_window(WindowManager *wm, WindowFrame *frame) {
    if (!wm || !frame) return;
    
    // Unfocus previously focused window
    for (int i = 0; i < wm->num_windows; i++) {
        if (wm->windows[i] && wm->windows[i] != frame && wm->windows[i]->focused) {
            wm->windows[i]->focused = false;
            // Update window border to indicate unfocused state
            XSetWindowBorder(wm->display, wm->windows[i]->window, 
                           wm->theme.unfocused_border_color);
        }
    }
    
    // Focus the new window
    frame->focused = true;
    
    // Raise the window to the top of the stack
    XRaiseWindow(wm->display, frame->window);
    
    // Set input focus
    XSetInputFocus(wm->display, frame->window, RevertToPointerRoot, CurrentTime);
    
    // Update window border to indicate focused state
    XSetWindowBorder(wm->display, frame->window, 
                    wm->theme.focused_border_color);
    
    // Update any window decorator
    if (frame->decorated) {
        // Update titlebar appearance
        XSetWindowBackground(wm->display, frame->titlebar, 
                            frame->focused ? wm->theme.titlebar_active_bg : 
                                           wm->theme.titlebar_inactive_bg);
        XClearWindow(wm->display, frame->titlebar);
    }
    
    // Generate focus change event for plugins
    PluginEvent event = {
        .type = PLUGIN_EVENT_WINDOW_FOCUS,
        .window = frame->window,
        .data = NULL,
        .data_size = 0
    };
    wm_broadcast_plugin_event(wm, &event);
}
