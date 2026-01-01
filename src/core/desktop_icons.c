// Desktop Icons System - Win3.1 style desktop icons with drag support
#include "retrowave/desktop_icons.h"
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Icon constants
#define ICON_WIDTH 64
#define ICON_HEIGHT 64
#define ICON_LABEL_HEIGHT 16
#define ICON_SPACING 20
#define ICON_GRID_X 80
#define ICON_GRID_Y 80
#define MAX_ICONS 64

// Built-in icon patterns (16x16 bitmap data)
static unsigned char icon_computer[] = {
    0xFF, 0xFF, 0x81, 0x81, 0xBD, 0xBD, 0xA5, 0xA5,
    0xA5, 0xA5, 0xBD, 0xBD, 0x81, 0x81, 0xFF, 0xFF,
    0x00, 0x00, 0x7E, 0x7E, 0x00, 0x00, 0x18, 0x18,
    0x18, 0x18, 0x3C, 0x3C, 0x7E, 0x7E, 0x00, 0x00
};

static unsigned char icon_folder[] = {
    0x00, 0x00, 0x78, 0x00, 0xFC, 0x00, 0xFE, 0xFF,
    0x02, 0x80, 0x02, 0x80, 0x02, 0x80, 0x02, 0x80,
    0x02, 0x80, 0x02, 0x80, 0x02, 0x80, 0x02, 0x80,
    0x02, 0x80, 0xFE, 0xFF, 0x00, 0x00, 0x00, 0x00
};

static unsigned char icon_document[] = {
    0x00, 0x00, 0x7F, 0x00, 0x41, 0x00, 0x41, 0x3E,
    0x41, 0x22, 0x7F, 0x22, 0x40, 0x22, 0x40, 0x3E,
    0x40, 0x20, 0x40, 0x20, 0x40, 0x20, 0x40, 0x20,
    0x40, 0x20, 0x7F, 0xFE, 0x00, 0x00, 0x00, 0x00
};

static unsigned char icon_terminal[] = {
    0xFF, 0xFF, 0x80, 0x01, 0xBF, 0xFD, 0xA0, 0x05,
    0xA0, 0x05, 0xA0, 0x05, 0xA0, 0x05, 0xA0, 0x05,
    0xA0, 0x05, 0xA0, 0x05, 0xA0, 0x05, 0xA0, 0x05,
    0xBF, 0xFD, 0x80, 0x01, 0xFF, 0xFF, 0x00, 0x00
};

static unsigned char icon_settings[] = {
    0x00, 0x00, 0x0C, 0x30, 0x1E, 0x78, 0x3F, 0xFC,
    0x7F, 0xFE, 0x7F, 0xFE, 0xFC, 0x3F, 0xF8, 0x1F,
    0xF8, 0x1F, 0xFC, 0x3F, 0x7F, 0xFE, 0x7F, 0xFE,
    0x3F, 0xFC, 0x1E, 0x78, 0x0C, 0x30, 0x00, 0x00
};

// Desktop icon structure
typedef struct {
    int id;
    char label[64];
    char command[256];
    int x, y;
    int grid_x, grid_y;
    Window window;
    Pixmap icon_pixmap;
    Pixmap mask_pixmap;
    DesktopIconType type;
    bool selected;
    bool dragging;
    int drag_offset_x, drag_offset_y;
} DesktopIcon;

// Desktop icons manager
static struct {
    Display *display;
    Window root;
    int screen;
    int screen_width;
    int screen_height;
    
    DesktopIcon icons[MAX_ICONS];
    int num_icons;
    
    int selected_icon;
    bool grid_occupied[32][32];  // Track occupied grid positions
    
    GC gc;
    XFontStruct *font;
} desktop = {0};

// Find next free grid position
static void find_free_grid_pos(int *gx, int *gy) {
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            if (!desktop.grid_occupied[x][y]) {
                *gx = x;
                *gy = y;
                return;
            }
        }
    }
    *gx = 0;
    *gy = 0;
}

// Convert grid position to screen coordinates
static void grid_to_screen(int gx, int gy, int *sx, int *sy) {
    *sx = 10 + gx * ICON_GRID_X;
    *sy = 10 + gy * ICON_GRID_Y;
}

// Convert screen coordinates to grid position
static void screen_to_grid(int sx, int sy, int *gx, int *gy) {
    *gx = (sx - 10 + ICON_GRID_X / 2) / ICON_GRID_X;
    *gy = (sy - 10 + ICON_GRID_Y / 2) / ICON_GRID_Y;
    
    if (*gx < 0) *gx = 0;
    if (*gy < 0) *gy = 0;
    if (*gx >= 32) *gx = 31;
    if (*gy >= 32) *gy = 31;
}

// Create icon pixmap from bitmap data
static Pixmap create_icon_pixmap(unsigned char *data, int width, int height) {
    return XCreateBitmapFromData(desktop.display, desktop.root, 
                                  (char*)data, width, height);
}

// Draw a single icon
static void draw_icon(DesktopIcon *icon) {
    if (!icon || icon->window == None) return;
    
    GC gc = desktop.gc;
    Window win = icon->window;
    
    // Clear background (transparent - use desktop color)
    XSetForeground(desktop.display, gc, WIN31_DESKTOP_TEAL);
    XFillRectangle(desktop.display, win, gc, 0, 0, ICON_WIDTH, ICON_HEIGHT + ICON_LABEL_HEIGHT);
    
    // Draw selection highlight
    if (icon->selected) {
        XSetForeground(desktop.display, gc, WIN31_NAVY_BLUE);
        XFillRectangle(desktop.display, win, gc, 0, 0, ICON_WIDTH, ICON_HEIGHT + ICON_LABEL_HEIGHT);
    }
    
    // Draw icon image (scaled up from 16x16 to 32x32)
    if (icon->icon_pixmap != None) {
        // Draw icon centered
        int icon_x = (ICON_WIDTH - 32) / 2;
        int icon_y = 8;
        
        XSetForeground(desktop.display, gc, WIN31_WHITE);
        XSetBackground(desktop.display, gc, icon->selected ? WIN31_NAVY_BLUE : WIN31_DESKTOP_TEAL);
        
        // Scale 16x16 to 32x32 by drawing each pixel as 2x2
        XCopyPlane(desktop.display, icon->icon_pixmap, win, gc,
                   0, 0, 16, 16, icon_x + 8, icon_y + 8, 1);
    }
    
    // Draw 3D border around icon
    int bx = (ICON_WIDTH - 36) / 2;
    int by = 6;
    
    XSetForeground(desktop.display, gc, WIN31_WHITE);
    XDrawLine(desktop.display, win, gc, bx, by, bx + 35, by);
    XDrawLine(desktop.display, win, gc, bx, by, bx, by + 35);
    
    XSetForeground(desktop.display, gc, WIN31_DARK_GRAY);
    XDrawLine(desktop.display, win, gc, bx, by + 35, bx + 35, by + 35);
    XDrawLine(desktop.display, win, gc, bx + 35, by, bx + 35, by + 35);
    
    // Draw label
    if (desktop.font) {
        XSetFont(desktop.display, gc, desktop.font->fid);
        
        int text_width = XTextWidth(desktop.font, icon->label, strlen(icon->label));
        int text_x = (ICON_WIDTH - text_width) / 2;
        int text_y = ICON_HEIGHT + 12;
        
        // Label background
        if (icon->selected) {
            XSetForeground(desktop.display, gc, WIN31_NAVY_BLUE);
        } else {
            XSetForeground(desktop.display, gc, WIN31_DESKTOP_TEAL);
        }
        XFillRectangle(desktop.display, win, gc, 
                       text_x - 2, ICON_HEIGHT, text_width + 4, ICON_LABEL_HEIGHT);
        
        // Label text
        XSetForeground(desktop.display, gc, WIN31_WHITE);
        XDrawString(desktop.display, win, gc, text_x, text_y, 
                   icon->label, strlen(icon->label));
    }
    
    XFlush(desktop.display);
}

// Initialize desktop icons system
void desktop_icons_init(Display *dpy, Window root, int screen, int width, int height) {
    desktop.display = dpy;
    desktop.root = root;
    desktop.screen = screen;
    desktop.screen_width = width;
    desktop.screen_height = height;
    desktop.num_icons = 0;
    desktop.selected_icon = -1;
    
    memset(desktop.grid_occupied, 0, sizeof(desktop.grid_occupied));
    
    // Create GC
    desktop.gc = XCreateGC(dpy, root, 0, NULL);
    
    // Load font
    desktop.font = XLoadQueryFont(dpy, "-*-helvetica-medium-r-*-*-10-*-*-*-*-*-*-*");
    if (!desktop.font) {
        desktop.font = XLoadQueryFont(dpy, "fixed");
    }
    
    printf("Desktop icons system initialized\n");
}

// Cleanup desktop icons
void desktop_icons_cleanup(void) {
    for (int i = 0; i < desktop.num_icons; i++) {
        if (desktop.icons[i].window != None) {
            XDestroyWindow(desktop.display, desktop.icons[i].window);
        }
        if (desktop.icons[i].icon_pixmap != None) {
            XFreePixmap(desktop.display, desktop.icons[i].icon_pixmap);
        }
    }
    
    if (desktop.font) {
        XFreeFont(desktop.display, desktop.font);
    }
    
    if (desktop.gc) {
        XFreeGC(desktop.display, desktop.gc);
    }
    
    desktop.num_icons = 0;
}

// Add a desktop icon
int desktop_icons_add(const char *label, const char *command, DesktopIconType type) {
    if (desktop.num_icons >= MAX_ICONS) return -1;
    
    DesktopIcon *icon = &desktop.icons[desktop.num_icons];
    memset(icon, 0, sizeof(DesktopIcon));
    
    icon->id = desktop.num_icons;
    strncpy(icon->label, label, 63);
    strncpy(icon->command, command, 255);
    icon->type = type;
    icon->selected = false;
    icon->dragging = false;
    
    // Find grid position
    find_free_grid_pos(&icon->grid_x, &icon->grid_y);
    desktop.grid_occupied[icon->grid_x][icon->grid_y] = true;
    grid_to_screen(icon->grid_x, icon->grid_y, &icon->x, &icon->y);
    
    // Create icon pixmap based on type
    unsigned char *icon_data = icon_document;
    switch (type) {
        case ICON_COMPUTER: icon_data = icon_computer; break;
        case ICON_FOLDER: icon_data = icon_folder; break;
        case ICON_DOCUMENT: icon_data = icon_document; break;
        case ICON_TERMINAL: icon_data = icon_terminal; break;
        case ICON_SETTINGS: icon_data = icon_settings; break;
        default: icon_data = icon_document; break;
    }
    icon->icon_pixmap = create_icon_pixmap(icon_data, 16, 16);
    
    // Create icon window
    XSetWindowAttributes attrs;
    attrs.background_pixel = WIN31_DESKTOP_TEAL;
    attrs.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask |
                       Button1MotionMask | EnterWindowMask | LeaveWindowMask;
    
    icon->window = XCreateWindow(desktop.display, desktop.root,
                                  icon->x, icon->y,
                                  ICON_WIDTH, ICON_HEIGHT + ICON_LABEL_HEIGHT,
                                  0, CopyFromParent, InputOutput, CopyFromParent,
                                  CWBackPixel | CWEventMask, &attrs);
    
    XMapWindow(desktop.display, icon->window);
    draw_icon(icon);
    
    desktop.num_icons++;
    return icon->id;
}

// Add default desktop icons
void desktop_icons_add_defaults(void) {
    desktop_icons_add("My Computer", "", ICON_COMPUTER);
    desktop_icons_add("Documents", "xdg-open ~", ICON_FOLDER);
    desktop_icons_add("Terminal", "xterm", ICON_TERMINAL);
    desktop_icons_add("Settings", "", ICON_SETTINGS);
}

// Find icon by window
static DesktopIcon* find_icon_by_window(Window win) {
    for (int i = 0; i < desktop.num_icons; i++) {
        if (desktop.icons[i].window == win) {
            return &desktop.icons[i];
        }
    }
    return NULL;
}

// Handle icon events
bool desktop_icons_handle_event(XEvent *ev) {
    DesktopIcon *icon = NULL;
    
    // Find which icon this event is for
    if (ev->type == Expose || ev->type == ButtonPress || 
        ev->type == ButtonRelease || ev->type == MotionNotify) {
        icon = find_icon_by_window(ev->xany.window);
        if (!icon) return false;
    }
    
    switch (ev->type) {
        case Expose:
            if (ev->xexpose.count == 0) {
                draw_icon(icon);
            }
            return true;
            
        case ButtonPress:
            if (ev->xbutton.button == Button1) {
                // Deselect all others
                for (int i = 0; i < desktop.num_icons; i++) {
                    if (desktop.icons[i].selected && &desktop.icons[i] != icon) {
                        desktop.icons[i].selected = false;
                        draw_icon(&desktop.icons[i]);
                    }
                }
                
                // Select this icon
                icon->selected = true;
                desktop.selected_icon = icon->id;
                
                // Start drag
                icon->dragging = true;
                icon->drag_offset_x = ev->xbutton.x;
                icon->drag_offset_y = ev->xbutton.y;
                
                draw_icon(icon);
            }
            else if (ev->xbutton.button == Button3) {
                // Right-click - could show context menu
                icon->selected = true;
                draw_icon(icon);
            }
            return true;
            
        case ButtonRelease:
            if (ev->xbutton.button == Button1 && icon->dragging) {
                icon->dragging = false;
                
                // Snap to grid
                int new_gx, new_gy;
                screen_to_grid(icon->x, icon->y, &new_gx, &new_gy);
                
                // Check if position is free
                if (!desktop.grid_occupied[new_gx][new_gy] || 
                    (new_gx == icon->grid_x && new_gy == icon->grid_y)) {
                    // Update grid
                    desktop.grid_occupied[icon->grid_x][icon->grid_y] = false;
                    icon->grid_x = new_gx;
                    icon->grid_y = new_gy;
                    desktop.grid_occupied[new_gx][new_gy] = true;
                }
                
                // Snap to grid position
                grid_to_screen(icon->grid_x, icon->grid_y, &icon->x, &icon->y);
                XMoveWindow(desktop.display, icon->window, icon->x, icon->y);
                
                // Check for double-click (launch)
                static Time last_click = 0;
                if (ev->xbutton.time - last_click < 400) {
                    // Double-click - launch
                    if (strlen(icon->command) > 0) {
                        if (fork() == 0) {
                            execlp("/bin/sh", "sh", "-c", icon->command, NULL);
                            exit(1);
                        }
                    }
                }
                last_click = ev->xbutton.time;
            }
            return true;
            
        case MotionNotify:
            if (icon->dragging) {
                icon->x = ev->xmotion.x_root - icon->drag_offset_x;
                icon->y = ev->xmotion.y_root - icon->drag_offset_y;
                XMoveWindow(desktop.display, icon->window, icon->x, icon->y);
            }
            return true;
    }
    
    return false;
}

// Deselect all icons
void desktop_icons_deselect_all(void) {
    for (int i = 0; i < desktop.num_icons; i++) {
        if (desktop.icons[i].selected) {
            desktop.icons[i].selected = false;
            draw_icon(&desktop.icons[i]);
        }
    }
    desktop.selected_icon = -1;
}

// Get selected icon
int desktop_icons_get_selected(void) {
    return desktop.selected_icon;
}

// Redraw all icons
void desktop_icons_redraw_all(void) {
    for (int i = 0; i < desktop.num_icons; i++) {
        draw_icon(&desktop.icons[i]);
    }
}
