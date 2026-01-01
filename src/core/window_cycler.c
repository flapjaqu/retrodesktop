// Window Cycler - Alt+Tab style window cycling with Win3.1 aesthetics
#include "retrowave/window_cycler.h"
#include "retrowave/win31_theme.h"
#include "retrowave/fluent_animations.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Cycler UI constants
#define CYCLER_ITEM_WIDTH 120
#define CYCLER_ITEM_HEIGHT 90
#define CYCLER_PADDING 10
#define CYCLER_ICON_SIZE 48
#define CYCLER_TITLE_HEIGHT 20
#define CYCLER_MAX_VISIBLE 7

// Cycler state
typedef struct {
    Display *display;
    Window root;
    int screen;
    
    // Cycler window
    Window cycler_window;
    bool visible;
    
    // Window list
    Window windows[128];
    char *titles[128];
    int num_windows;
    int selected_index;
    
    // Animation
    bool animating;
    double anim_progress;
    int anim_direction;  // 1 = forward, -1 = backward
    
    // Geometry
    int x, y;
    int width, height;
    int screen_width, screen_height;
} WindowCycler;

static WindowCycler cycler = {0};

// Get window title
static char* get_window_title(Display *dpy, Window win) {
    XTextProperty text_prop;
    char *title = NULL;
    
    // Try _NET_WM_NAME first (UTF-8)
    Atom net_wm_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom utf8_string = XInternAtom(dpy, "UTF8_STRING", False);
    
    if (XGetTextProperty(dpy, win, &text_prop, net_wm_name) && text_prop.value) {
        title = strdup((char *)text_prop.value);
        XFree(text_prop.value);
        return title;
    }
    
    // Fall back to WM_NAME
    if (XGetWMName(dpy, win, &text_prop) && text_prop.value) {
        title = strdup((char *)text_prop.value);
        XFree(text_prop.value);
        return title;
    }
    
    return strdup("Untitled");
}

// Check if window should be in cycler
static bool is_normal_window(Display *dpy, Window win) {
    XWindowAttributes attr;
    if (!XGetWindowAttributes(dpy, win, &attr)) return false;
    if (attr.map_state != IsViewable) return false;
    if (attr.override_redirect) return false;
    
    // Check _NET_WM_WINDOW_TYPE
    Atom type_atom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    Atom normal_atom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_NORMAL", False);
    Atom dialog_atom = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DIALOG", False);
    
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *data = NULL;
    
    if (XGetWindowProperty(dpy, win, type_atom, 0, 1, False, XA_ATOM,
                          &actual_type, &actual_format, &nitems, &bytes_after, &data) == Success) {
        if (data && nitems > 0) {
            Atom window_type = *(Atom *)data;
            XFree(data);
            
            // Accept normal windows and dialogs
            if (window_type != normal_atom && window_type != dialog_atom) {
                return false;
            }
        }
    }
    
    return true;
}

// Build window list
static void build_window_list(void) {
    // Clear old list
    for (int i = 0; i < cycler.num_windows; i++) {
        if (cycler.titles[i]) {
            free(cycler.titles[i]);
            cycler.titles[i] = NULL;
        }
    }
    cycler.num_windows = 0;
    
    // Get all windows
    Window root_return, parent_return;
    Window *children = NULL;
    unsigned int nchildren;
    
    if (!XQueryTree(cycler.display, cycler.root, &root_return, &parent_return, 
                   &children, &nchildren)) {
        return;
    }
    
    // Filter and add windows
    for (unsigned int i = 0; i < nchildren && cycler.num_windows < 128; i++) {
        if (is_normal_window(cycler.display, children[i])) {
            cycler.windows[cycler.num_windows] = children[i];
            cycler.titles[cycler.num_windows] = get_window_title(cycler.display, children[i]);
            cycler.num_windows++;
        }
    }
    
    if (children) XFree(children);
}

// Calculate cycler geometry
static void calculate_geometry(void) {
    int visible_count = (cycler.num_windows < CYCLER_MAX_VISIBLE) ? 
                        cycler.num_windows : CYCLER_MAX_VISIBLE;
    
    cycler.width = visible_count * (CYCLER_ITEM_WIDTH + CYCLER_PADDING) + CYCLER_PADDING;
    cycler.height = CYCLER_ITEM_HEIGHT + CYCLER_PADDING * 2 + CYCLER_TITLE_HEIGHT;
    
    // Center on screen
    cycler.x = (cycler.screen_width - cycler.width) / 2;
    cycler.y = (cycler.screen_height - cycler.height) / 2;
}

// Draw Win3.1 style cycler item
static void draw_cycler_item(int index, int x, int y, bool selected) {
    GC gc = XCreateGC(cycler.display, cycler.cycler_window, 0, NULL);
    
    // Item background
    if (selected) {
        XSetForeground(cycler.display, gc, WIN31_NAVY_BLUE);
    } else {
        XSetForeground(cycler.display, gc, WIN31_LIGHT_GRAY);
    }
    XFillRectangle(cycler.display, cycler.cycler_window, gc, 
                   x, y, CYCLER_ITEM_WIDTH, CYCLER_ITEM_HEIGHT);
    
    // 3D bevel
    win31_draw_bevel(cycler.display, cycler.cycler_window, gc,
                     x, y, CYCLER_ITEM_WIDTH, CYCLER_ITEM_HEIGHT,
                     !selected, 2);
    
    // Window icon placeholder (centered)
    int icon_x = x + (CYCLER_ITEM_WIDTH - CYCLER_ICON_SIZE) / 2;
    int icon_y = y + 10;
    
    // Draw mini window representation
    XSetForeground(cycler.display, gc, WIN31_WHITE);
    XFillRectangle(cycler.display, cycler.cycler_window, gc,
                   icon_x, icon_y, CYCLER_ICON_SIZE, CYCLER_ICON_SIZE);
    
    // Mini titlebar
    XSetForeground(cycler.display, gc, selected ? WIN31_TEAL : WIN31_NAVY_BLUE);
    XFillRectangle(cycler.display, cycler.cycler_window, gc,
                   icon_x, icon_y, CYCLER_ICON_SIZE, 8);
    
    // Mini window border
    XSetForeground(cycler.display, gc, WIN31_BLACK);
    XDrawRectangle(cycler.display, cycler.cycler_window, gc,
                   icon_x, icon_y, CYCLER_ICON_SIZE, CYCLER_ICON_SIZE);
    
    // Window title (truncated)
    if (index < cycler.num_windows && cycler.titles[index]) {
        char truncated[16];
        strncpy(truncated, cycler.titles[index], 12);
        truncated[12] = '\0';
        if (strlen(cycler.titles[index]) > 12) {
            strcat(truncated, "...");
        }
        
        XFontStruct *font = XLoadQueryFont(cycler.display, "fixed");
        if (font) {
            XSetFont(cycler.display, gc, font->fid);
            XSetForeground(cycler.display, gc, selected ? WIN31_WHITE : WIN31_BLACK);
            
            int text_width = XTextWidth(font, truncated, strlen(truncated));
            int text_x = x + (CYCLER_ITEM_WIDTH - text_width) / 2;
            int text_y = y + CYCLER_ICON_SIZE + 20;
            
            XDrawString(cycler.display, cycler.cycler_window, gc,
                       text_x, text_y, truncated, strlen(truncated));
            XFreeFont(cycler.display, font);
        }
    }
    
    XFreeGC(cycler.display, gc);
}

// Draw the cycler window
static void draw_cycler(void) {
    if (!cycler.visible || cycler.cycler_window == None) return;
    
    GC gc = XCreateGC(cycler.display, cycler.cycler_window, 0, NULL);
    
    // Background
    XSetForeground(cycler.display, gc, WIN31_LIGHT_GRAY);
    XFillRectangle(cycler.display, cycler.cycler_window, gc,
                   0, 0, cycler.width, cycler.height);
    
    // Outer bevel
    win31_draw_bevel(cycler.display, cycler.cycler_window, gc,
                     0, 0, cycler.width, cycler.height, true, 2);
    
    // Draw items
    int visible_count = (cycler.num_windows < CYCLER_MAX_VISIBLE) ? 
                        cycler.num_windows : CYCLER_MAX_VISIBLE;
    
    int start_index = 0;
    if (cycler.num_windows > CYCLER_MAX_VISIBLE) {
        // Center selected item
        start_index = cycler.selected_index - CYCLER_MAX_VISIBLE / 2;
        if (start_index < 0) start_index = 0;
        if (start_index > cycler.num_windows - CYCLER_MAX_VISIBLE) {
            start_index = cycler.num_windows - CYCLER_MAX_VISIBLE;
        }
    }
    
    for (int i = 0; i < visible_count; i++) {
        int index = start_index + i;
        int item_x = CYCLER_PADDING + i * (CYCLER_ITEM_WIDTH + CYCLER_PADDING);
        int item_y = CYCLER_PADDING;
        
        draw_cycler_item(index, item_x, item_y, index == cycler.selected_index);
    }
    
    // Draw full title at bottom
    if (cycler.selected_index < cycler.num_windows && cycler.titles[cycler.selected_index]) {
        XFontStruct *font = XLoadQueryFont(cycler.display, "-*-helvetica-bold-r-*-*-12-*-*-*-*-*-*-*");
        if (!font) font = XLoadQueryFont(cycler.display, "fixed");
        
        if (font) {
            XSetFont(cycler.display, gc, font->fid);
            XSetForeground(cycler.display, gc, WIN31_BLACK);
            
            const char *title = cycler.titles[cycler.selected_index];
            int text_width = XTextWidth(font, title, strlen(title));
            int text_x = (cycler.width - text_width) / 2;
            int text_y = cycler.height - 8;
            
            XDrawString(cycler.display, cycler.cycler_window, gc,
                       text_x, text_y, title, strlen(title));
            XFreeFont(cycler.display, font);
        }
    }
    
    XFreeGC(cycler.display, gc);
    XFlush(cycler.display);
}

// Initialize window cycler
void window_cycler_init(Display *dpy, Window root, int screen, 
                        int screen_width, int screen_height) {
    cycler.display = dpy;
    cycler.root = root;
    cycler.screen = screen;
    cycler.screen_width = screen_width;
    cycler.screen_height = screen_height;
    cycler.visible = false;
    cycler.cycler_window = None;
    cycler.num_windows = 0;
    cycler.selected_index = 0;
    
    printf("Window cycler initialized\n");
}

// Cleanup window cycler
void window_cycler_cleanup(void) {
    if (cycler.cycler_window != None) {
        XDestroyWindow(cycler.display, cycler.cycler_window);
        cycler.cycler_window = None;
    }
    
    for (int i = 0; i < cycler.num_windows; i++) {
        if (cycler.titles[i]) {
            free(cycler.titles[i]);
            cycler.titles[i] = NULL;
        }
    }
    cycler.num_windows = 0;
}

// Show the cycler
void window_cycler_show(void) {
    if (cycler.visible) return;
    
    // Build window list
    build_window_list();
    
    if (cycler.num_windows == 0) return;
    
    // Calculate geometry
    calculate_geometry();
    
    // Create cycler window if needed
    if (cycler.cycler_window == None) {
        XSetWindowAttributes attrs;
        attrs.override_redirect = True;
        attrs.background_pixel = WIN31_LIGHT_GRAY;
        attrs.border_pixel = WIN31_BLACK;
        attrs.save_under = True;
        
        cycler.cycler_window = XCreateWindow(
            cycler.display, cycler.root,
            cycler.x, cycler.y, cycler.width, cycler.height,
            2, CopyFromParent, InputOutput, CopyFromParent,
            CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWSaveUnder,
            &attrs);
        
        XSelectInput(cycler.display, cycler.cycler_window,
                    ExposureMask | KeyPressMask | KeyReleaseMask);
    } else {
        XMoveResizeWindow(cycler.display, cycler.cycler_window,
                         cycler.x, cycler.y, cycler.width, cycler.height);
    }
    
    // Find currently focused window
    Window focused;
    int revert;
    XGetInputFocus(cycler.display, &focused, &revert);
    
    cycler.selected_index = 0;
    for (int i = 0; i < cycler.num_windows; i++) {
        if (cycler.windows[i] == focused) {
            cycler.selected_index = i;
            break;
        }
    }
    
    // Select next window
    cycler.selected_index = (cycler.selected_index + 1) % cycler.num_windows;
    
    // Show and grab keyboard
    XMapRaised(cycler.display, cycler.cycler_window);
    XGrabKeyboard(cycler.display, cycler.cycler_window, True,
                 GrabModeAsync, GrabModeAsync, CurrentTime);
    
    cycler.visible = true;
    draw_cycler();
}

// Hide the cycler and activate selected window
void window_cycler_hide(void) {
    if (!cycler.visible) return;
    
    XUngrabKeyboard(cycler.display, CurrentTime);
    XUnmapWindow(cycler.display, cycler.cycler_window);
    
    // Activate selected window
    if (cycler.selected_index < cycler.num_windows) {
        Window win = cycler.windows[cycler.selected_index];
        XRaiseWindow(cycler.display, win);
        XSetInputFocus(cycler.display, win, RevertToPointerRoot, CurrentTime);
    }
    
    cycler.visible = false;
    XFlush(cycler.display);
}

// Cycle to next window
void window_cycler_next(void) {
    if (!cycler.visible || cycler.num_windows == 0) return;
    
    cycler.selected_index = (cycler.selected_index + 1) % cycler.num_windows;
    draw_cycler();
}

// Cycle to previous window
void window_cycler_prev(void) {
    if (!cycler.visible || cycler.num_windows == 0) return;
    
    cycler.selected_index = (cycler.selected_index - 1 + cycler.num_windows) % cycler.num_windows;
    draw_cycler();
}

// Handle key events
bool window_cycler_handle_key(XKeyEvent *ev) {
    if (!cycler.visible) return false;
    
    KeySym keysym = XKeycodeToKeysym(cycler.display, ev->keycode, 0);
    
    if (ev->type == KeyPress) {
        switch (keysym) {
            case XK_Tab:
                if (ev->state & ShiftMask) {
                    window_cycler_prev();
                } else {
                    window_cycler_next();
                }
                return true;
                
            case XK_Escape:
                // Cancel - don't switch
                cycler.selected_index = -1;
                window_cycler_hide();
                return true;
                
            case XK_Return:
            case XK_space:
                window_cycler_hide();
                return true;
                
            case XK_Left:
            case XK_Up:
                window_cycler_prev();
                return true;
                
            case XK_Right:
            case XK_Down:
                window_cycler_next();
                return true;
        }
    }
    else if (ev->type == KeyRelease) {
        // Check if Alt was released
        if (keysym == XK_Alt_L || keysym == XK_Alt_R) {
            window_cycler_hide();
            return true;
        }
    }
    
    return false;
}

// Handle expose events
void window_cycler_handle_expose(XExposeEvent *ev) {
    if (ev->window == cycler.cycler_window && ev->count == 0) {
        draw_cycler();
    }
}

// Check if cycler is visible
bool window_cycler_is_visible(void) {
    return cycler.visible;
}

// Get selected window
Window window_cycler_get_selected(void) {
    if (cycler.selected_index >= 0 && cycler.selected_index < cycler.num_windows) {
        return cycler.windows[cycler.selected_index];
    }
    return None;
}
