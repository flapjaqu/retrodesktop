#include "retrowave/icons.h"
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Window type atoms
static Atom _NET_WM_WINDOW_TYPE;
static Atom _NET_WM_WINDOW_TYPE_NORMAL;
static Atom _NET_WM_WINDOW_TYPE_DIALOG;
static Atom _NET_WM_WINDOW_TYPE_UTILITY;
static Atom _NET_WM_WINDOW_TYPE_DESKTOP;
static Atom _NET_WM_WINDOW_TYPE_DOCK;
static Atom _NET_WM_WINDOW_TYPE_MENU;
static Atom _NET_WM_WINDOW_TYPE_TOOLBAR;
static Atom _NET_WM_WINDOW_TYPE_SPLASH;
static Atom _NET_WM_WINDOW_TYPE_NOTIFICATION;

// Icon cache structure
typedef struct {
    Window window;
    WindowType type;
    Pixmap icon_pixmap;
    bool cached;
} IconCache;

#define MAX_CACHED_ICONS 100
static IconCache icon_cache[MAX_CACHED_ICONS];
static int cache_count = 0;

// Initialize icons system
void icons_init(Display *display) {
    if (!display) return;
    
    // Initialize atoms
    _NET_WM_WINDOW_TYPE = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    _NET_WM_WINDOW_TYPE_NORMAL = XInternAtom(display, "_NET_WM_WINDOW_TYPE_NORMAL", False);
    _NET_WM_WINDOW_TYPE_DIALOG = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DIALOG", False);
    _NET_WM_WINDOW_TYPE_UTILITY = XInternAtom(display, "_NET_WM_WINDOW_TYPE_UTILITY", False);
    _NET_WM_WINDOW_TYPE_DESKTOP = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    _NET_WM_WINDOW_TYPE_DOCK = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DOCK", False);
    _NET_WM_WINDOW_TYPE_MENU = XInternAtom(display, "_NET_WM_WINDOW_TYPE_MENU", False);
    _NET_WM_WINDOW_TYPE_TOOLBAR = XInternAtom(display, "_NET_WM_WINDOW_TYPE_TOOLBAR", False);
    _NET_WM_WINDOW_TYPE_SPLASH = XInternAtom(display, "_NET_WM_WINDOW_TYPE_SPLASH", False);
    _NET_WM_WINDOW_TYPE_NOTIFICATION = XInternAtom(display, "_NET_WM_WINDOW_TYPE_NOTIFICATION", False);
    
    // Clear cache
    memset(icon_cache, 0, sizeof(icon_cache));
    cache_count = 0;
}

// Get window type from properties
WindowType get_window_type(Display *display, Window window) {
    if (!display || window == None) return WINDOW_TYPE_NORMAL;
    
    // Check cache first
    for (int i = 0; i < cache_count; i++) {
        if (icon_cache[i].window == window && icon_cache[i].cached) {
            return icon_cache[i].type;
        }
    }
    
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop = NULL;
    
    // Get _NET_WM_WINDOW_TYPE property
    if (XGetWindowProperty(display, window, _NET_WM_WINDOW_TYPE, 0, 1024, False,
                           AnyPropertyType, &actual_type, &actual_format,
                           &nitems, &bytes_after, &prop) == Success) {
        
        WindowType type = WINDOW_TYPE_NORMAL;
        
        if (prop && nitems > 0) {
            Atom *atoms = (Atom *)prop;
            
            // Check for specific window types
            for (unsigned long i = 0; i < nitems; i++) {
                if (atoms[i] == _NET_WM_WINDOW_TYPE_DIALOG) {
                    type = WINDOW_TYPE_DIALOG;
                    break;
                } else if (atoms[i] == _NET_WM_WINDOW_TYPE_UTILITY) {
                    type = WINDOW_TYPE_UTILITY;
                    break;
                } else if (atoms[i] == _NET_WM_WINDOW_TYPE_DESKTOP) {
                    type = WINDOW_TYPE_DESKTOP;
                    break;
                } else if (atoms[i] == _NET_WM_WINDOW_TYPE_DOCK) {
                    type = WINDOW_TYPE_DOCK;
                    break;
                } else if (atoms[i] == _NET_WM_WINDOW_TYPE_MENU) {
                    type = WINDOW_TYPE_MENU;
                    break;
                } else if (atoms[i] == _NET_WM_WINDOW_TYPE_TOOLBAR) {
                    type = WINDOW_TYPE_TOOLBAR;
                    break;
                } else if (atoms[i] == _NET_WM_WINDOW_TYPE_SPLASH) {
                    type = WINDOW_TYPE_SPLASH;
                    break;
                } else if (atoms[i] == _NET_WM_WINDOW_TYPE_NOTIFICATION) {
                    type = WINDOW_TYPE_NOTIFICATION;
                    break;
                }
            }
        }
        
        if (prop) XFree(prop);
        
        // Cache the result
        if (cache_count < MAX_CACHED_ICONS) {
            icon_cache[cache_count].window = window;
            icon_cache[cache_count].type = type;
            icon_cache[cache_count].cached = true;
            cache_count++;
        }
        
        return type;
    }
    
    // Default to normal window type
    return WINDOW_TYPE_NORMAL;
}

// Draw a simple icon for the window type
void draw_window_type_icon(Display *display, Window window, Drawable drawable, GC gc, 
                           int x, int y, int size, unsigned long fg_color, unsigned long bg_color) {
    if (!display || window == None || drawable == None || gc == None) return;
    
    WindowType type = get_window_type(display, window);
    
    // Set colors
    XSetForeground(display, gc, bg_color);
    XFillRectangle(display, drawable, gc, x, y, size, size);
    
    XSetForeground(display, gc, fg_color);
    
    switch (type) {
        case WINDOW_TYPE_NORMAL:
            // Draw a simple window icon
            XDrawRectangle(display, drawable, gc, x + 2, y + 2, size - 4, size - 4);
            XDrawLine(display, drawable, gc, x + 2, y + size/3, x + size - 2, y + size/3);
            XDrawLine(display, drawable, gc, x + size/3, y + 2, x + size/3, y + size - 2);
            break;
            
        case WINDOW_TYPE_DIALOG:
            // Draw a dialog icon with question mark
            XDrawRectangle(display, drawable, gc, x + 2, y + 2, size - 4, size - 4);
            // Draw question mark
            XDrawArc(display, drawable, gc, x + size/3, y + size/4, size/3, size/3, 0, 360*64);
            XFillArc(display, drawable, gc, x + size/2 - 2, y + size/2 - 2, 4, 4, 0, 360*64);
            break;
            
        case WINDOW_TYPE_UTILITY:
            // Draw a utility icon (gear)
            XFillArc(display, drawable, gc, x + size/4, y + size/4, size/2, size/2, 0, 360*64);
            XSetForeground(display, gc, bg_color);
            XFillArc(display, drawable, gc, x + size/3, y + size/3, size/3, size/3, 0, 360*64);
            XSetForeground(display, gc, fg_color);
            break;
            
        case WINDOW_TYPE_DESKTOP:
            // Draw a desktop icon (monitor)
            XDrawRectangle(display, drawable, gc, x + 2, y + 2, size - 4, size - 2);
            XDrawLine(display, drawable, gc, x + size/2, y + size - 2, x + size/2, y + size - 4);
            XDrawLine(display, drawable, gc, x + 4, y + size - 4, x + size - 4, y + size - 4);
            break;
            
        case WINDOW_TYPE_DOCK:
            // Draw a dock icon (panel)
            XDrawRectangle(display, drawable, gc, x + 2, y + size - 6, size - 4, 4);
            break;
            
        case WINDOW_TYPE_MENU:
            // Draw a menu icon (list)
            XDrawLine(display, drawable, gc, x + 4, y + 4, x + size - 4, y + 4);
            XDrawLine(display, drawable, gc, x + 4, y + size/2, x + size - 4, y + size/2);
            XDrawLine(display, drawable, gc, x + 4, y + size - 4, x + size - 4, y + size - 4);
            break;
            
        case WINDOW_TYPE_TOOLBAR:
            // Draw a toolbar icon (horizontal bar with buttons)
            XDrawRectangle(display, drawable, gc, x + 2, y + size/2 - 2, size - 4, 4);
            XFillRectangle(display, drawable, gc, x + 6, y + size/2 - 1, 2, 2);
            XFillRectangle(display, drawable, gc, x + 10, y + size/2 - 1, 2, 2);
            XFillRectangle(display, drawable, gc, x + 14, y + size/2 - 1, 2, 2);
            break;
            
        case WINDOW_TYPE_SPLASH:
            // Draw a splash icon (star)
            {
                int cx = x + size/2;
                int cy = y + size/2;
                int radius = size/3;
                
                // Draw a simple star shape
                for (int i = 0; i < 5; i++) {
                    int angle = (i * 72 - 90) * 3.14159 / 180;
                    int x1 = cx + radius * cos(angle);
                    int y1 = cy + radius * sin(angle);
                    XDrawLine(display, drawable, gc, cx, cy, x1, y1);
                }
            }
            break;
            
        case WINDOW_TYPE_NOTIFICATION:
            // Draw a notification icon (bell)
            XDrawArc(display, drawable, gc, x + size/4, y + size/4, size/2, size/2, 0, 360*64);
            // Draw bell clapper
            XFillArc(display, drawable, gc, x + size/2 - 2, y + size*3/4 - 2, 4, 4, 0, 360*64);
            break;
            
        default:
            // Default window icon
            XDrawRectangle(display, drawable, gc, x + 2, y + 2, size - 4, size - 4);
            break;
    }
}

// Get window type as string
const char* get_window_type_string(WindowType type) {
    switch (type) {
        case WINDOW_TYPE_NORMAL: return "Normal";
        case WINDOW_TYPE_DIALOG: return "Dialog";
        case WINDOW_TYPE_UTILITY: return "Utility";
        case WINDOW_TYPE_DESKTOP: return "Desktop";
        case WINDOW_TYPE_DOCK: return "Dock";
        case WINDOW_TYPE_MENU: return "Menu";
        case WINDOW_TYPE_TOOLBAR: return "Toolbar";
        case WINDOW_TYPE_SPLASH: return "Splash";
        case WINDOW_TYPE_NOTIFICATION: return "Notification";
        default: return "Unknown";
    }
}

// Clear icon cache for a window
void clear_icon_cache(Window window) {
    for (int i = 0; i < cache_count; i++) {
        if (icon_cache[i].window == window) {
            icon_cache[i].cached = false;
            if (icon_cache[i].icon_pixmap != None) {
                // Note: We can't free the pixmap here as we don't have the display
                // This should be handled by the caller
            }
            break;
        }
    }
}

// Clear all icon cache
void clear_all_icon_cache(void) {
    memset(icon_cache, 0, sizeof(icon_cache));
    cache_count = 0;
}
