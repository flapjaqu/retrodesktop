// Application Switcher - Enhanced Alt+Tab with app grouping and previews
#include "retrowave/app_switcher.h"
#include "retrowave/win31_theme.h"
#include "retrowave/fluent_animations.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Switcher constants
#define SWITCHER_PADDING 20
#define APP_ITEM_WIDTH 200
#define APP_ITEM_HEIGHT 150
#define APP_ICON_SIZE 48
#define APP_PREVIEW_WIDTH 180
#define APP_PREVIEW_HEIGHT 100
#define MAX_APPS 32
#define MAX_WINDOWS_PER_APP 16

// Application group (windows grouped by WM_CLASS)
typedef struct {
    char class_name[128];
    char instance_name[128];
    Window windows[MAX_WINDOWS_PER_APP];
    char *titles[MAX_WINDOWS_PER_APP];
    int num_windows;
    int selected_window;
} AppGroup;

// Switcher state
typedef struct {
    Display *display;
    Window root;
    int screen;
    int screen_width;
    int screen_height;
    
    Window switcher_window;
    bool visible;
    
    AppGroup apps[MAX_APPS];
    int num_apps;
    int selected_app;
    
    // Sub-window selection (when app has multiple windows)
    bool selecting_window;
    
    // Animation
    double show_progress;
    bool animating;
    
    // Geometry
    int x, y, width, height;
    
    GC gc;
    XFontStruct *font;
    XFontStruct *small_font;
} AppSwitcher;

static AppSwitcher switcher = {0};

// Get window class
static bool get_window_class(Display *dpy, Window win, char *class_out, char *instance_out) {
    XClassHint class_hint;
    if (XGetClassHint(dpy, win, &class_hint)) {
        if (class_hint.res_class) {
            strncpy(class_out, class_hint.res_class, 127);
            XFree(class_hint.res_class);
        }
        if (class_hint.res_name) {
            strncpy(instance_out, class_hint.res_name, 127);
            XFree(class_hint.res_name);
        }
        return true;
    }
    return false;
}

// Get window title
static char* get_window_title(Display *dpy, Window win) {
    XTextProperty text_prop;
    char *title = NULL;
    
    Atom net_wm_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    
    if (XGetTextProperty(dpy, win, &text_prop, net_wm_name) && text_prop.value) {
        title = strdup((char *)text_prop.value);
        XFree(text_prop.value);
        return title;
    }
    
    if (XGetWMName(dpy, win, &text_prop) && text_prop.value) {
        title = strdup((char *)text_prop.value);
        XFree(text_prop.value);
        return title;
    }
    
    return strdup("Untitled");
}

// Check if window should be in switcher
static bool is_switchable_window(Display *dpy, Window win) {
    XWindowAttributes attr;
    if (!XGetWindowAttributes(dpy, win, &attr)) return false;
    if (attr.map_state != IsViewable) return false;
    if (attr.override_redirect) return false;
    
    // Check window type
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
            if (window_type != normal_atom && window_type != dialog_atom) {
                return false;
            }
        }
    }
    
    // Check for skip taskbar hint
    Atom state_atom = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom skip_taskbar = XInternAtom(dpy, "_NET_WM_STATE_SKIP_TASKBAR", False);
    
    if (XGetWindowProperty(dpy, win, state_atom, 0, 32, False, XA_ATOM,
                          &actual_type, &actual_format, &nitems, &bytes_after, &data) == Success) {
        if (data) {
            Atom *states = (Atom *)data;
            for (unsigned long i = 0; i < nitems; i++) {
                if (states[i] == skip_taskbar) {
                    XFree(data);
                    return false;
                }
            }
            XFree(data);
        }
    }
    
    return true;
}

// Find or create app group
static AppGroup* find_or_create_app(const char *class_name) {
    // Find existing
    for (int i = 0; i < switcher.num_apps; i++) {
        if (strcmp(switcher.apps[i].class_name, class_name) == 0) {
            return &switcher.apps[i];
        }
    }
    
    // Create new
    if (switcher.num_apps < MAX_APPS) {
        AppGroup *app = &switcher.apps[switcher.num_apps++];
        memset(app, 0, sizeof(AppGroup));
        strncpy(app->class_name, class_name, 127);
        return app;
    }
    
    return NULL;
}

// Build application list
static void build_app_list(void) {
    // Clear old list
    for (int i = 0; i < switcher.num_apps; i++) {
        for (int j = 0; j < switcher.apps[i].num_windows; j++) {
            if (switcher.apps[i].titles[j]) {
                free(switcher.apps[i].titles[j]);
            }
        }
    }
    switcher.num_apps = 0;
    
    // Get all windows
    Window root_return, parent_return;
    Window *children = NULL;
    unsigned int nchildren;
    
    if (!XQueryTree(switcher.display, switcher.root, &root_return, &parent_return,
                   &children, &nchildren)) {
        return;
    }
    
    // Group windows by class
    for (unsigned int i = 0; i < nchildren; i++) {
        if (!is_switchable_window(switcher.display, children[i])) continue;
        
        char class_name[128] = "Unknown";
        char instance_name[128] = "";
        get_window_class(switcher.display, children[i], class_name, instance_name);
        
        AppGroup *app = find_or_create_app(class_name);
        if (app && app->num_windows < MAX_WINDOWS_PER_APP) {
            app->windows[app->num_windows] = children[i];
            app->titles[app->num_windows] = get_window_title(switcher.display, children[i]);
            if (app->num_windows == 0) {
                strncpy(app->instance_name, instance_name, 127);
            }
            app->num_windows++;
        }
    }
    
    if (children) XFree(children);
}

// Calculate switcher geometry
static void calculate_geometry(void) {
    int cols = switcher.num_apps;
    if (cols > 5) cols = 5;
    if (cols < 1) cols = 1;
    
    int rows = (switcher.num_apps + cols - 1) / cols;
    
    switcher.width = cols * (APP_ITEM_WIDTH + SWITCHER_PADDING) + SWITCHER_PADDING;
    switcher.height = rows * (APP_ITEM_HEIGHT + SWITCHER_PADDING) + SWITCHER_PADDING + 40;
    
    switcher.x = (switcher.screen_width - switcher.width) / 2;
    switcher.y = (switcher.screen_height - switcher.height) / 2;
}

// Draw app item
static void draw_app_item(int index, int x, int y, bool selected) {
    AppGroup *app = &switcher.apps[index];
    GC gc = switcher.gc;
    Window win = switcher.switcher_window;
    
    // Background
    if (selected) {
        XSetForeground(switcher.display, gc, WIN31_NAVY_BLUE);
    } else {
        XSetForeground(switcher.display, gc, WIN31_LIGHT_GRAY);
    }
    XFillRectangle(switcher.display, win, gc, x, y, APP_ITEM_WIDTH, APP_ITEM_HEIGHT);
    
    // 3D border
    unsigned long light = selected ? WIN31_DARK_GRAY : WIN31_WHITE;
    unsigned long dark = selected ? WIN31_WHITE : WIN31_DARK_GRAY;
    
    XSetForeground(switcher.display, gc, light);
    XDrawLine(switcher.display, win, gc, x, y, x + APP_ITEM_WIDTH - 1, y);
    XDrawLine(switcher.display, win, gc, x, y, x, y + APP_ITEM_HEIGHT - 1);
    
    XSetForeground(switcher.display, gc, dark);
    XDrawLine(switcher.display, win, gc, x, y + APP_ITEM_HEIGHT - 1, 
             x + APP_ITEM_WIDTH - 1, y + APP_ITEM_HEIGHT - 1);
    XDrawLine(switcher.display, win, gc, x + APP_ITEM_WIDTH - 1, y,
             x + APP_ITEM_WIDTH - 1, y + APP_ITEM_HEIGHT - 1);
    
    // Preview area (mini window representation)
    int preview_x = x + (APP_ITEM_WIDTH - APP_PREVIEW_WIDTH) / 2;
    int preview_y = y + 10;
    
    // Draw mini window frame
    XSetForeground(switcher.display, gc, WIN31_WHITE);
    XFillRectangle(switcher.display, win, gc, preview_x, preview_y, 
                   APP_PREVIEW_WIDTH, APP_PREVIEW_HEIGHT);
    
    // Mini titlebar
    XSetForeground(switcher.display, gc, selected ? WIN31_TEAL : WIN31_NAVY_BLUE);
    XFillRectangle(switcher.display, win, gc, preview_x, preview_y, APP_PREVIEW_WIDTH, 12);
    
    // Mini window border
    XSetForeground(switcher.display, gc, WIN31_BLACK);
    XDrawRectangle(switcher.display, win, gc, preview_x, preview_y, 
                   APP_PREVIEW_WIDTH, APP_PREVIEW_HEIGHT);
    
    // Window count badge if multiple windows
    if (app->num_windows > 1) {
        char badge[8];
        snprintf(badge, sizeof(badge), "%d", app->num_windows);
        
        int badge_x = preview_x + APP_PREVIEW_WIDTH - 20;
        int badge_y = preview_y + APP_PREVIEW_HEIGHT - 20;
        
        XSetForeground(switcher.display, gc, 0xFF0000);  // Red badge
        XFillArc(switcher.display, win, gc, badge_x, badge_y, 18, 18, 0, 360 * 64);
        
        XSetForeground(switcher.display, gc, WIN31_WHITE);
        if (switcher.small_font) {
            XSetFont(switcher.display, gc, switcher.small_font->fid);
            XDrawString(switcher.display, win, gc, badge_x + 6, badge_y + 13, badge, strlen(badge));
        }
    }
    
    // App name
    if (switcher.font) {
        XSetFont(switcher.display, gc, switcher.font->fid);
        XSetForeground(switcher.display, gc, selected ? WIN31_WHITE : WIN31_BLACK);
        
        // Truncate name if needed
        char display_name[32];
        strncpy(display_name, app->class_name, 20);
        display_name[20] = '\0';
        if (strlen(app->class_name) > 20) {
            strcat(display_name, "...");
        }
        
        int text_width = XTextWidth(switcher.font, display_name, strlen(display_name));
        int text_x = x + (APP_ITEM_WIDTH - text_width) / 2;
        int text_y = y + APP_ITEM_HEIGHT - 15;
        
        XDrawString(switcher.display, win, gc, text_x, text_y, 
                   display_name, strlen(display_name));
    }
}

// Draw the switcher
static void draw_switcher(void) {
    if (!switcher.visible || switcher.switcher_window == None) return;
    
    GC gc = switcher.gc;
    Window win = switcher.switcher_window;
    
    // Background
    XSetForeground(switcher.display, gc, WIN31_LIGHT_GRAY);
    XFillRectangle(switcher.display, win, gc, 0, 0, switcher.width, switcher.height);
    
    // Outer 3D border
    XSetForeground(switcher.display, gc, WIN31_WHITE);
    XDrawLine(switcher.display, win, gc, 0, 0, switcher.width - 1, 0);
    XDrawLine(switcher.display, win, gc, 0, 0, 0, switcher.height - 1);
    
    XSetForeground(switcher.display, gc, WIN31_BLACK);
    XDrawLine(switcher.display, win, gc, 0, switcher.height - 1, 
             switcher.width - 1, switcher.height - 1);
    XDrawLine(switcher.display, win, gc, switcher.width - 1, 0, 
             switcher.width - 1, switcher.height - 1);
    
    // Title
    if (switcher.font) {
        XSetFont(switcher.display, gc, switcher.font->fid);
        XSetForeground(switcher.display, gc, WIN31_BLACK);
        
        const char *title = "Switch Application";
        int title_width = XTextWidth(switcher.font, title, strlen(title));
        XDrawString(switcher.display, win, gc, 
                   (switcher.width - title_width) / 2, 20, title, strlen(title));
    }
    
    // Draw app items
    int cols = 5;
    for (int i = 0; i < switcher.num_apps; i++) {
        int col = i % cols;
        int row = i / cols;
        
        int item_x = SWITCHER_PADDING + col * (APP_ITEM_WIDTH + SWITCHER_PADDING);
        int item_y = 35 + row * (APP_ITEM_HEIGHT + SWITCHER_PADDING);
        
        draw_app_item(i, item_x, item_y, i == switcher.selected_app);
    }
    
    // Instructions at bottom
    if (switcher.small_font) {
        XSetFont(switcher.display, gc, switcher.small_font->fid);
        XSetForeground(switcher.display, gc, WIN31_DARK_GRAY);
        
        const char *hint = "Tab: Next | Shift+Tab: Prev | Enter: Select | Esc: Cancel";
        int hint_width = XTextWidth(switcher.small_font, hint, strlen(hint));
        XDrawString(switcher.display, win, gc,
                   (switcher.width - hint_width) / 2, switcher.height - 8,
                   hint, strlen(hint));
    }
    
    XFlush(switcher.display);
}

// Initialize app switcher
void app_switcher_init(Display *dpy, Window root, int screen, int width, int height) {
    switcher.display = dpy;
    switcher.root = root;
    switcher.screen = screen;
    switcher.screen_width = width;
    switcher.screen_height = height;
    switcher.visible = false;
    switcher.switcher_window = None;
    switcher.num_apps = 0;
    switcher.selected_app = 0;
    switcher.selecting_window = false;
    
    // Create GC
    switcher.gc = XCreateGC(dpy, root, 0, NULL);
    
    // Load fonts
    switcher.font = XLoadQueryFont(dpy, "-*-helvetica-bold-r-*-*-12-*-*-*-*-*-*-*");
    if (!switcher.font) switcher.font = XLoadQueryFont(dpy, "fixed");
    
    switcher.small_font = XLoadQueryFont(dpy, "-*-helvetica-medium-r-*-*-10-*-*-*-*-*-*-*");
    if (!switcher.small_font) switcher.small_font = XLoadQueryFont(dpy, "fixed");
    
    printf("Application switcher initialized\n");
}

// Cleanup app switcher
void app_switcher_cleanup(void) {
    if (switcher.switcher_window != None) {
        XDestroyWindow(switcher.display, switcher.switcher_window);
    }
    
    for (int i = 0; i < switcher.num_apps; i++) {
        for (int j = 0; j < switcher.apps[i].num_windows; j++) {
            if (switcher.apps[i].titles[j]) {
                free(switcher.apps[i].titles[j]);
            }
        }
    }
    
    if (switcher.font) XFreeFont(switcher.display, switcher.font);
    if (switcher.small_font) XFreeFont(switcher.display, switcher.small_font);
    if (switcher.gc) XFreeGC(switcher.display, switcher.gc);
}

// Show the switcher
void app_switcher_show(void) {
    if (switcher.visible) return;
    
    build_app_list();
    if (switcher.num_apps == 0) return;
    
    calculate_geometry();
    
    // Create window if needed
    if (switcher.switcher_window == None) {
        XSetWindowAttributes attrs;
        attrs.override_redirect = True;
        attrs.background_pixel = WIN31_LIGHT_GRAY;
        attrs.border_pixel = WIN31_BLACK;
        attrs.save_under = True;
        
        switcher.switcher_window = XCreateWindow(
            switcher.display, switcher.root,
            switcher.x, switcher.y, switcher.width, switcher.height,
            2, CopyFromParent, InputOutput, CopyFromParent,
            CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWSaveUnder,
            &attrs);
        
        XSelectInput(switcher.display, switcher.switcher_window,
                    ExposureMask | KeyPressMask | KeyReleaseMask |
                    ButtonPressMask | PointerMotionMask);
    } else {
        XMoveResizeWindow(switcher.display, switcher.switcher_window,
                         switcher.x, switcher.y, switcher.width, switcher.height);
    }
    
    // Find currently focused app
    Window focused;
    int revert;
    XGetInputFocus(switcher.display, &focused, &revert);
    
    switcher.selected_app = 0;
    for (int i = 0; i < switcher.num_apps; i++) {
        for (int j = 0; j < switcher.apps[i].num_windows; j++) {
            if (switcher.apps[i].windows[j] == focused) {
                switcher.selected_app = i;
                break;
            }
        }
    }
    
    // Select next app
    switcher.selected_app = (switcher.selected_app + 1) % switcher.num_apps;
    
    XMapRaised(switcher.display, switcher.switcher_window);
    XGrabKeyboard(switcher.display, switcher.switcher_window, True,
                 GrabModeAsync, GrabModeAsync, CurrentTime);
    
    switcher.visible = true;
    draw_switcher();
}

// Hide the switcher and activate selected app
void app_switcher_hide(void) {
    if (!switcher.visible) return;
    
    XUngrabKeyboard(switcher.display, CurrentTime);
    XUnmapWindow(switcher.display, switcher.switcher_window);
    
    // Activate selected window
    if (switcher.selected_app >= 0 && switcher.selected_app < switcher.num_apps) {
        AppGroup *app = &switcher.apps[switcher.selected_app];
        if (app->num_windows > 0) {
            Window win = app->windows[app->selected_window];
            XRaiseWindow(switcher.display, win);
            XSetInputFocus(switcher.display, win, RevertToPointerRoot, CurrentTime);
        }
    }
    
    switcher.visible = false;
    XFlush(switcher.display);
}

// Select next app
void app_switcher_next(void) {
    if (!switcher.visible || switcher.num_apps == 0) return;
    switcher.selected_app = (switcher.selected_app + 1) % switcher.num_apps;
    draw_switcher();
}

// Select previous app
void app_switcher_prev(void) {
    if (!switcher.visible || switcher.num_apps == 0) return;
    switcher.selected_app = (switcher.selected_app - 1 + switcher.num_apps) % switcher.num_apps;
    draw_switcher();
}

// Select next window within app
void app_switcher_next_window(void) {
    if (!switcher.visible) return;
    
    AppGroup *app = &switcher.apps[switcher.selected_app];
    if (app->num_windows > 1) {
        app->selected_window = (app->selected_window + 1) % app->num_windows;
        draw_switcher();
    }
}

// Handle key events
bool app_switcher_handle_key(XKeyEvent *ev) {
    if (!switcher.visible) return false;
    
    KeySym keysym = XKeycodeToKeysym(switcher.display, ev->keycode, 0);
    
    if (ev->type == KeyPress) {
        switch (keysym) {
            case XK_Tab:
                if (ev->state & ShiftMask) {
                    app_switcher_prev();
                } else {
                    app_switcher_next();
                }
                return true;
                
            case XK_grave:  // ` key for window cycling within app
            case XK_asciitilde:
                app_switcher_next_window();
                return true;
                
            case XK_Escape:
                switcher.selected_app = -1;
                app_switcher_hide();
                return true;
                
            case XK_Return:
            case XK_space:
                app_switcher_hide();
                return true;
                
            case XK_Left:
                app_switcher_prev();
                return true;
                
            case XK_Right:
                app_switcher_next();
                return true;
        }
    }
    else if (ev->type == KeyRelease) {
        if (keysym == XK_Alt_L || keysym == XK_Alt_R) {
            app_switcher_hide();
            return true;
        }
    }
    
    return false;
}

// Handle expose
void app_switcher_handle_expose(XExposeEvent *ev) {
    if (ev->window == switcher.switcher_window && ev->count == 0) {
        draw_switcher();
    }
}

// Check if visible
bool app_switcher_is_visible(void) {
    return switcher.visible;
}

// Get selected window
Window app_switcher_get_selected(void) {
    if (switcher.selected_app >= 0 && switcher.selected_app < switcher.num_apps) {
        AppGroup *app = &switcher.apps[switcher.selected_app];
        if (app->num_windows > 0) {
            return app->windows[app->selected_window];
        }
    }
    return None;
}
