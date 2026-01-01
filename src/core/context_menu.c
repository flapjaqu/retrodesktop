// Context Menu System - Win3.1 style right-click menus
#include "retrowave/context_menu.h"
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Menu constants
#define MENU_ITEM_HEIGHT 20
#define MENU_PADDING 4
#define MENU_SEPARATOR_HEIGHT 8
#define MENU_MIN_WIDTH 120
#define MAX_MENU_ITEMS 32

// Menu item structure
typedef struct {
    char label[64];
    char shortcut[16];
    MenuItemType type;
    bool enabled;
    bool checked;
    int id;
    MenuCallback callback;
    void *user_data;
} MenuItem;

// Menu structure
typedef struct {
    Window window;
    MenuItem items[MAX_MENU_ITEMS];
    int num_items;
    int width;
    int height;
    int hover_index;
    bool visible;
    int x, y;
} Menu;

// Context menu manager
static struct {
    Display *display;
    Window root;
    int screen;
    
    Menu *active_menu;
    Menu desktop_menu;
    Menu window_menu;
    Menu icon_menu;
    
    GC gc;
    XFontStruct *font;
} ctx = {0};

// Calculate menu dimensions
static void calculate_menu_size(Menu *menu) {
    if (!menu || !ctx.font) return;
    
    int max_label_width = 0;
    int max_shortcut_width = 0;
    int total_height = MENU_PADDING * 2;
    
    for (int i = 0; i < menu->num_items; i++) {
        MenuItem *item = &menu->items[i];
        
        if (item->type == MENU_SEPARATOR) {
            total_height += MENU_SEPARATOR_HEIGHT;
        } else {
            int label_width = XTextWidth(ctx.font, item->label, strlen(item->label));
            if (label_width > max_label_width) {
                max_label_width = label_width;
            }
            
            if (strlen(item->shortcut) > 0) {
                int shortcut_width = XTextWidth(ctx.font, item->shortcut, strlen(item->shortcut));
                if (shortcut_width > max_shortcut_width) {
                    max_shortcut_width = shortcut_width;
                }
            }
            
            total_height += MENU_ITEM_HEIGHT;
        }
    }
    
    menu->width = max_label_width + max_shortcut_width + MENU_PADDING * 4 + 20;
    if (menu->width < MENU_MIN_WIDTH) {
        menu->width = MENU_MIN_WIDTH;
    }
    menu->height = total_height;
}

// Draw menu
static void draw_menu(Menu *menu) {
    if (!menu || menu->window == None) return;
    
    GC gc = ctx.gc;
    Window win = menu->window;
    
    // Background
    XSetForeground(ctx.display, gc, WIN31_LIGHT_GRAY);
    XFillRectangle(ctx.display, win, gc, 0, 0, menu->width, menu->height);
    
    // 3D border (raised)
    XSetForeground(ctx.display, gc, WIN31_WHITE);
    XDrawLine(ctx.display, win, gc, 0, 0, menu->width - 1, 0);
    XDrawLine(ctx.display, win, gc, 0, 0, 0, menu->height - 1);
    
    XSetForeground(ctx.display, gc, WIN31_BLACK);
    XDrawLine(ctx.display, win, gc, 0, menu->height - 1, menu->width - 1, menu->height - 1);
    XDrawLine(ctx.display, win, gc, menu->width - 1, 0, menu->width - 1, menu->height - 1);
    
    XSetForeground(ctx.display, gc, WIN31_DARK_GRAY);
    XDrawLine(ctx.display, win, gc, 1, menu->height - 2, menu->width - 2, menu->height - 2);
    XDrawLine(ctx.display, win, gc, menu->width - 2, 1, menu->width - 2, menu->height - 2);
    
    // Draw items
    int y = MENU_PADDING;
    XSetFont(ctx.display, gc, ctx.font->fid);
    
    for (int i = 0; i < menu->num_items; i++) {
        MenuItem *item = &menu->items[i];
        
        if (item->type == MENU_SEPARATOR) {
            // Draw separator line
            int sep_y = y + MENU_SEPARATOR_HEIGHT / 2;
            XSetForeground(ctx.display, gc, WIN31_DARK_GRAY);
            XDrawLine(ctx.display, win, gc, MENU_PADDING, sep_y, 
                     menu->width - MENU_PADDING, sep_y);
            XSetForeground(ctx.display, gc, WIN31_WHITE);
            XDrawLine(ctx.display, win, gc, MENU_PADDING, sep_y + 1, 
                     menu->width - MENU_PADDING, sep_y + 1);
            y += MENU_SEPARATOR_HEIGHT;
        } else {
            // Highlight if hovered
            if (i == menu->hover_index && item->enabled) {
                XSetForeground(ctx.display, gc, WIN31_NAVY_BLUE);
                XFillRectangle(ctx.display, win, gc, 
                              MENU_PADDING - 1, y, 
                              menu->width - MENU_PADDING * 2 + 2, MENU_ITEM_HEIGHT);
            }
            
            // Text color
            if (!item->enabled) {
                XSetForeground(ctx.display, gc, WIN31_DARK_GRAY);
            } else if (i == menu->hover_index) {
                XSetForeground(ctx.display, gc, WIN31_WHITE);
            } else {
                XSetForeground(ctx.display, gc, WIN31_BLACK);
            }
            
            // Draw checkmark if checked
            if (item->checked) {
                XDrawString(ctx.display, win, gc, MENU_PADDING, 
                           y + MENU_ITEM_HEIGHT - 5, "✓", 3);
            }
            
            // Draw label
            XDrawString(ctx.display, win, gc, MENU_PADDING + 16, 
                       y + MENU_ITEM_HEIGHT - 5, item->label, strlen(item->label));
            
            // Draw shortcut (right-aligned)
            if (strlen(item->shortcut) > 0) {
                int shortcut_width = XTextWidth(ctx.font, item->shortcut, strlen(item->shortcut));
                XDrawString(ctx.display, win, gc, 
                           menu->width - MENU_PADDING - shortcut_width - 4,
                           y + MENU_ITEM_HEIGHT - 5, 
                           item->shortcut, strlen(item->shortcut));
            }
            
            y += MENU_ITEM_HEIGHT;
        }
    }
    
    XFlush(ctx.display);
}

// Initialize context menu system
void context_menu_init(Display *dpy, Window root, int screen) {
    ctx.display = dpy;
    ctx.root = root;
    ctx.screen = screen;
    ctx.active_menu = NULL;
    
    // Create GC
    ctx.gc = XCreateGC(dpy, root, 0, NULL);
    
    // Load font
    ctx.font = XLoadQueryFont(dpy, "-*-helvetica-medium-r-*-*-12-*-*-*-*-*-*-*");
    if (!ctx.font) {
        ctx.font = XLoadQueryFont(dpy, "fixed");
    }
    
    // Initialize desktop menu
    memset(&ctx.desktop_menu, 0, sizeof(Menu));
    ctx.desktop_menu.window = None;
    
    // Initialize window menu
    memset(&ctx.window_menu, 0, sizeof(Menu));
    ctx.window_menu.window = None;
    
    // Initialize icon menu
    memset(&ctx.icon_menu, 0, sizeof(Menu));
    ctx.icon_menu.window = None;
    
    printf("Context menu system initialized\n");
}

// Cleanup context menu system
void context_menu_cleanup(void) {
    if (ctx.desktop_menu.window != None) {
        XDestroyWindow(ctx.display, ctx.desktop_menu.window);
    }
    if (ctx.window_menu.window != None) {
        XDestroyWindow(ctx.display, ctx.window_menu.window);
    }
    if (ctx.icon_menu.window != None) {
        XDestroyWindow(ctx.display, ctx.icon_menu.window);
    }
    
    if (ctx.font) {
        XFreeFont(ctx.display, ctx.font);
    }
    if (ctx.gc) {
        XFreeGC(ctx.display, ctx.gc);
    }
}

// Add item to menu
static void add_menu_item(Menu *menu, const char *label, const char *shortcut,
                          MenuItemType type, int id, MenuCallback callback, void *data) {
    if (menu->num_items >= MAX_MENU_ITEMS) return;
    
    MenuItem *item = &menu->items[menu->num_items];
    strncpy(item->label, label ? label : "", 63);
    strncpy(item->shortcut, shortcut ? shortcut : "", 15);
    item->type = type;
    item->id = id;
    item->enabled = true;
    item->checked = false;
    item->callback = callback;
    item->user_data = data;
    
    menu->num_items++;
}

// Build desktop context menu
void context_menu_build_desktop(void) {
    Menu *menu = &ctx.desktop_menu;
    menu->num_items = 0;
    
    add_menu_item(menu, "Arrange Icons", NULL, MENU_ITEM, 1, NULL, NULL);
    add_menu_item(menu, "Line up Icons", NULL, MENU_ITEM, 2, NULL, NULL);
    add_menu_item(menu, NULL, NULL, MENU_SEPARATOR, 0, NULL, NULL);
    add_menu_item(menu, "New Folder", NULL, MENU_ITEM, 3, NULL, NULL);
    add_menu_item(menu, "New Document", NULL, MENU_ITEM, 4, NULL, NULL);
    add_menu_item(menu, NULL, NULL, MENU_SEPARATOR, 0, NULL, NULL);
    add_menu_item(menu, "Paste", "Ctrl+V", MENU_ITEM, 5, NULL, NULL);
    add_menu_item(menu, NULL, NULL, MENU_SEPARATOR, 0, NULL, NULL);
    add_menu_item(menu, "Properties", NULL, MENU_ITEM, 6, NULL, NULL);
    
    calculate_menu_size(menu);
}

// Build window context menu
void context_menu_build_window(void) {
    Menu *menu = &ctx.window_menu;
    menu->num_items = 0;
    
    add_menu_item(menu, "Restore", NULL, MENU_ITEM, 10, NULL, NULL);
    add_menu_item(menu, "Move", NULL, MENU_ITEM, 11, NULL, NULL);
    add_menu_item(menu, "Size", NULL, MENU_ITEM, 12, NULL, NULL);
    add_menu_item(menu, "Minimize", NULL, MENU_ITEM, 13, NULL, NULL);
    add_menu_item(menu, "Maximize", NULL, MENU_ITEM, 14, NULL, NULL);
    add_menu_item(menu, NULL, NULL, MENU_SEPARATOR, 0, NULL, NULL);
    add_menu_item(menu, "Close", "Alt+F4", MENU_ITEM, 15, NULL, NULL);
    
    calculate_menu_size(menu);
}

// Build icon context menu
void context_menu_build_icon(void) {
    Menu *menu = &ctx.icon_menu;
    menu->num_items = 0;
    
    add_menu_item(menu, "Open", NULL, MENU_ITEM, 20, NULL, NULL);
    add_menu_item(menu, NULL, NULL, MENU_SEPARATOR, 0, NULL, NULL);
    add_menu_item(menu, "Cut", "Ctrl+X", MENU_ITEM, 21, NULL, NULL);
    add_menu_item(menu, "Copy", "Ctrl+C", MENU_ITEM, 22, NULL, NULL);
    add_menu_item(menu, NULL, NULL, MENU_SEPARATOR, 0, NULL, NULL);
    add_menu_item(menu, "Delete", "Del", MENU_ITEM, 23, NULL, NULL);
    add_menu_item(menu, "Rename", NULL, MENU_ITEM, 24, NULL, NULL);
    add_menu_item(menu, NULL, NULL, MENU_SEPARATOR, 0, NULL, NULL);
    add_menu_item(menu, "Properties", NULL, MENU_ITEM, 25, NULL, NULL);
    
    calculate_menu_size(menu);
}

// Show menu at position
static void show_menu(Menu *menu, int x, int y) {
    if (!menu) return;
    
    // Hide any existing menu
    context_menu_hide();
    
    // Create window if needed
    if (menu->window == None) {
        XSetWindowAttributes attrs;
        attrs.override_redirect = True;
        attrs.background_pixel = WIN31_LIGHT_GRAY;
        attrs.border_pixel = WIN31_BLACK;
        attrs.save_under = True;
        attrs.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask |
                          PointerMotionMask | LeaveWindowMask;
        
        menu->window = XCreateWindow(ctx.display, ctx.root,
                                     x, y, menu->width, menu->height,
                                     1, CopyFromParent, InputOutput, CopyFromParent,
                                     CWOverrideRedirect | CWBackPixel | CWBorderPixel |
                                     CWSaveUnder | CWEventMask, &attrs);
    } else {
        XMoveResizeWindow(ctx.display, menu->window, x, y, menu->width, menu->height);
    }
    
    menu->x = x;
    menu->y = y;
    menu->hover_index = -1;
    menu->visible = true;
    
    XMapRaised(ctx.display, menu->window);
    XGrabPointer(ctx.display, menu->window, True,
                ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
    
    ctx.active_menu = menu;
    draw_menu(menu);
}

// Show desktop context menu
void context_menu_show_desktop(int x, int y) {
    context_menu_build_desktop();
    show_menu(&ctx.desktop_menu, x, y);
}

// Show window context menu
void context_menu_show_window(int x, int y) {
    context_menu_build_window();
    show_menu(&ctx.window_menu, x, y);
}

// Show icon context menu
void context_menu_show_icon(int x, int y) {
    context_menu_build_icon();
    show_menu(&ctx.icon_menu, x, y);
}

// Hide context menu
void context_menu_hide(void) {
    if (ctx.active_menu && ctx.active_menu->visible) {
        XUngrabPointer(ctx.display, CurrentTime);
        XUnmapWindow(ctx.display, ctx.active_menu->window);
        ctx.active_menu->visible = false;
        ctx.active_menu = NULL;
        XFlush(ctx.display);
    }
}

// Get item at position
static int get_item_at_pos(Menu *menu, int y) {
    if (!menu) return -1;
    
    int item_y = MENU_PADDING;
    
    for (int i = 0; i < menu->num_items; i++) {
        MenuItem *item = &menu->items[i];
        int item_height = (item->type == MENU_SEPARATOR) ? MENU_SEPARATOR_HEIGHT : MENU_ITEM_HEIGHT;
        
        if (y >= item_y && y < item_y + item_height) {
            if (item->type == MENU_SEPARATOR) {
                return -1;
            }
            return i;
        }
        
        item_y += item_height;
    }
    
    return -1;
}

// Handle context menu events
bool context_menu_handle_event(XEvent *ev) {
    Menu *menu = ctx.active_menu;
    if (!menu || !menu->visible) return false;
    
    switch (ev->type) {
        case Expose:
            if (ev->xexpose.window == menu->window && ev->xexpose.count == 0) {
                draw_menu(menu);
            }
            return true;
            
        case MotionNotify:
            if (ev->xmotion.window == menu->window) {
                int new_hover = get_item_at_pos(menu, ev->xmotion.y);
                if (new_hover != menu->hover_index) {
                    menu->hover_index = new_hover;
                    draw_menu(menu);
                }
            }
            return true;
            
        case ButtonRelease:
            if (ev->xbutton.button == Button1 || ev->xbutton.button == Button3) {
                int item_index = get_item_at_pos(menu, ev->xbutton.y);
                
                if (item_index >= 0 && item_index < menu->num_items) {
                    MenuItem *item = &menu->items[item_index];
                    if (item->enabled && item->callback) {
                        item->callback(item->id, item->user_data);
                    }
                }
                
                context_menu_hide();
            }
            return true;
            
        case LeaveNotify:
            if (ev->xcrossing.window == menu->window) {
                menu->hover_index = -1;
                draw_menu(menu);
            }
            return true;
            
        case ButtonPress:
            // Click outside menu - close it
            if (ev->xbutton.window != menu->window) {
                context_menu_hide();
            }
            return true;
    }
    
    return false;
}

// Check if menu is visible
bool context_menu_is_visible(void) {
    return ctx.active_menu && ctx.active_menu->visible;
}

// Get selected item ID
int context_menu_get_selected(void) {
    if (ctx.active_menu && ctx.active_menu->hover_index >= 0) {
        return ctx.active_menu->items[ctx.active_menu->hover_index].id;
    }
    return -1;
}
