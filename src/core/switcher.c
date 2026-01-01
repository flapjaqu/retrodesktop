#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "../../include/retrowave/switcher.h"
#include "../../include/retrowave/window_stack.h"
#include "../../include/retrowave/theme.h"

#define SWITCHER_WIDTH 400
#define SWITCHER_ITEM_HEIGHT 60
#define SWITCHER_MAX_ITEMS 8
#define SWITCHER_PADDING 10
#define SWITCHER_MARGIN 20

bool switcher_init(SwitcherManager* sm, Display* display, Window root, int screen, WindowStack* window_stack) {
    if (!sm || !display || !window_stack) return false;
    
    sm->display = display;
    sm->root = root;
    sm->screen = screen;
    sm->window_stack = window_stack;
    
    // Initialize switcher
    Switcher* sw = &sm->switcher;
    sw->active = false;
    sw->current_index = 0;
    sw->windows = NULL;
    sw->window_count = 0;
    sw->selected_window = None;
    sw->item_height = SWITCHER_ITEM_HEIGHT;
    sw->max_width = SWITCHER_WIDTH;
    sw->max_items = SWITCHER_MAX_ITEMS;
    
    // Set colors (retro theme)
    sm->bg_color = 0xC0C0C0;      // Light gray
    sm->fg_color = 0x000000;      // Black
    sm->border_color = 0x808080; // Gray
    sm->selected_color = 0x000080; // Dark blue
    
    // Create graphics context
    XGCValues gcv;
    gcv.foreground = sm->fg_color;
    gcv.background = sm->bg_color;
    gcv.graphics_exposures = False;
    sw->gc = XCreateGC(display, root, GCForeground | GCBackground | GCGraphicsExposures, &gcv);
    
    // Load font
    sw->font = XLoadQueryFont(display, "-*-fixed-medium-r-*-*-12-*-*-*-*-*-*-*");
    if (!sw->font) {
        sw->font = XLoadQueryFont(display, "fixed");
    }
    
    if (sw->font) {
        XSetFont(display, sw->gc, sw->font->fid);
    }
    
    // Create switcher window (initially hidden)
    int screen_width = DisplayWidth(display, screen);
    int screen_height = DisplayHeight(display, screen);
    
    XSetWindowAttributes swa;
    swa.background_pixel = sm->bg_color;
    swa.border_pixel = sm->border_color;
    swa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask;
    swa.override_redirect = True; // Make it a popup
    
    sw->window = XCreateWindow(
        display,
        root,
        0, 0, SWITCHER_WIDTH, SWITCHER_ITEM_HEIGHT * SWITCHER_MAX_ITEMS + 2 * SWITCHER_PADDING,
        2, // border width
        CopyFromParent,
        InputOutput,
        CopyFromParent,
        CWBackPixel | CWBorderPixel | CWEventMask | CWOverrideRedirect,
        &swa
    );
    
    // Set window properties
    XSetWindowAttributes attr;
    attr.override_redirect = True;
    XChangeWindowAttributes(display, sw->window, CWOverrideRedirect, &attr);
    
    return true;
}

void switcher_cleanup(SwitcherManager* sm) {
    if (!sm) return;
    
    Switcher* sw = &sm->switcher;
    
    if (sw->window) {
        XDestroyWindow(sm->display, sw->window);
    }
    
    if (sw->gc) {
        XFreeGC(sm->display, sw->gc);
    }
    
    if (sw->font) {
        XFreeFont(sm->display, sw->font);
    }
    
    if (sw->windows) {
        free(sw->windows);
    }
}

void switcher_update_window_list(SwitcherManager* sm) {
    if (!sm) return;
    
    Switcher* sw = &sm->switcher;
    
    // Free previous window list
    if (sw->windows) {
        free(sw->windows);
    }
    
    // Get current window list from stack
    sw->windows = window_stack_get_windows(sm->window_stack, &sw->window_count);
    
    // Reset selection
    sw->current_index = 0;
    if (sw->window_count > 0) {
        sw->selected_window = sw->windows[0];
    } else {
        sw->selected_window = None;
    }
}

void switcher_position_centered(SwitcherManager* sm) {
    if (!sm) return;
    
    Switcher* sw = &sm->switcher;
    int screen_width = DisplayWidth(sm->display, sm->screen);
    int screen_height = DisplayHeight(sm->display, sm->screen);
    
    // Calculate height based on number of items (but don't exceed max)
    int display_items = (sw->window_count < sw->max_items) ? sw->window_count : sw->max_items;
    int height = display_items * sw->item_height + 2 * SWITCHER_PADDING;
    
    int x = (screen_width - sw->max_width) / 2;
    int y = (screen_height - height) / 2;
    
    XMoveResizeWindow(sm->display, sw->window, x, y, sw->max_width, height);
}

void switcher_render(SwitcherManager* sm) {
    if (!sm || !sm->switcher.active) return;
    
    Switcher* sw = &sm->switcher;
    
    // Clear background
    XClearWindow(sm->display, sw->window);
    
    // Draw border
    XDrawRectangle(sm->display, sw->window, sw->gc, 0, 0, 
                   sw->max_width - 1, 
                   (sw->window_count * sw->item_height + 2 * SWITCHER_PADDING) - 1);
    
    // Draw window items
    for (size_t i = 0; i < sw->window_count && i < sw->max_items; i++) {
        int y = SWITCHER_PADDING + i * sw->item_height;
        
        // Highlight selected item
        if (i == sw->current_index) {
            XSetForeground(sm->display, sw->gc, sm->selected_color);
            XFillRectangle(sm->display, sw->window, sw->gc,
                          SWITCHER_PADDING, y,
                          sw->max_width - 2 * SWITCHER_PADDING, sw->item_height - 2);
            XSetForeground(sm->display, sw->gc, sm->fg_color);
        }
        
        // Draw window info
        char window_info[256];
        snprintf(window_info, sizeof(window_info), "Window %lu", sw->windows[i]);
        
        XDrawString(sm->display, sw->window, sw->gc,
                    SWITCHER_PADDING + 10, y + sw->item_height / 2,
                    window_info, strlen(window_info));
        
        // Draw selection indicator
        if (i == sw->current_index) {
            XDrawRectangle(sm->display, sw->window, sw->gc,
                          SWITCHER_PADDING + 5, y + 5,
                          sw->max_width - 2 * SWITCHER_PADDING - 10, sw->item_height - 12);
        }
    }
}

void switcher_show(SwitcherManager* sm) {
    if (!sm || sm->switcher.active) return;
    
    // Update window list
    switcher_update_window_list(sm);
    
    if (sm->switcher.window_count == 0) {
        return; // No windows to switch between
    }
    
    sm->switcher.active = true;
    sm->switcher.current_index = 0;
    
    // Position and show window
    switcher_position_centered(sm);
    XMapWindow(sm->display, sm->switcher.window);
    XFlush(sm->display);
    
    // Render initial state
    switcher_render(sm);
}

void switcher_hide(SwitcherManager* sm) {
    if (!sm || !sm->switcher.active) return;
    
    sm->switcher.active = false;
    XUnmapWindow(sm->display, sm->switcher.window);
    XFlush(sm->display);
}

void switcher_next(SwitcherManager* sm) {
    if (!sm || !sm->switcher.active || sm->switcher.window_count == 0) return;
    
    Switcher* sw = &sm->switcher;
    sw->current_index = (sw->current_index + 1) % sw->window_count;
    sw->selected_window = sw->windows[sw->current_index];
    
    switcher_render(sm);
    XFlush(sm->display);
}

void switcher_prev(SwitcherManager* sm) {
    if (!sm || !sm->switcher.active || sm->switcher.window_count == 0) return;
    
    Switcher* sw = &sm->switcher;
    sw->current_index = (sw->current_index == 0) ? sw->window_count - 1 : sw->current_index - 1;
    sw->selected_window = sw->windows[sw->current_index];
    
    switcher_render(sm);
    XFlush(sm->display);
}

Window switcher_select(SwitcherManager* sm) {
    if (!sm || !sm->switcher.active) return None;
    
    Window selected = sm->switcher.selected_window;
    switcher_hide(sm);
    
    return selected;
}

bool switcher_handle_event(SwitcherManager* sm, XEvent* event) {
    if (!sm || !sm->switcher.active) return false;
    
    Switcher* sw = &sm->switcher;
    
    switch (event->type) {
        case Expose:
            if (event->xexpose.window == sw->window) {
                switcher_render(sm);
            }
            break;
            
        case KeyPress:
            if (event->xkey.window == sw->window) {
                KeySym keysym = XLookupKeysym(&event->xkey, 0);
                
                if (keysym == XK_Tab) {
                    if (event->xkey.state & ShiftMask) {
                        switcher_prev(sm);
                    } else {
                        switcher_next(sm);
                    }
                    return true;
                } else if (keysym == XK_Return || keysym == XK_space) {
                    switcher_select(sm);
                    return true;
                } else if (keysym == XK_Escape) {
                    switcher_hide(sm);
                    return true;
                }
            }
            break;
            
        case KeyRelease:
            if (event->xkey.window == sw->window) {
                KeySym keysym = XLookupKeysym(&event->xkey, 0);
                
                // Hide switcher when Alt is released
                if (keysym == XK_Alt_L || keysym == XK_Alt_R) {
                    switcher_select(sm);
                    return true;
                }
            }
            break;
    }
    
    return false;
}

bool switcher_is_active(const SwitcherManager* sm) {
    return sm ? sm->switcher.active : false;
}
