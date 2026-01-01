#ifndef RETROWAVE_MENU_H
#define RETROWAVE_MENU_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Menu item types
typedef enum {
    MENU_ITEM_APP = 0,
    MENU_ITEM_WORKSPACE = 1,
    MENU_ITEM_SEPARATOR = 2,
    MENU_ITEM_CATEGORY = 3
} MenuItemType;

// Menu item structure
typedef struct {
    char *name;
    char *command;
    MenuItemType type;
    int workspace_id; // For workspace items
    Window window;    // For window items
    bool active;
} MenuItem;

// Fullscreen menu structure
typedef struct {
    Window window;
    Display *display;
    Window root;
    int width;
    int height;
    bool visible;
    
    // Menu items
    MenuItem *items;
    int num_items;
    int capacity;
    int selected_item;
    
    // Layout
    int grid_cols;
    int grid_rows;
    int item_width;
    int item_height;
    
    // Colors
    unsigned long bg_color;
    unsigned long fg_color;
    unsigned long selected_color;
    unsigned long border_color;
    
    // Transparency
    bool transparent;
    unsigned int opacity;
} FullscreenMenu;

// Initialize fullscreen menu
bool menu_init(FullscreenMenu *menu, Display *dpy, Window root, int screen_width, int screen_height);

// Show/hide menu
void menu_show(FullscreenMenu *menu);
void menu_hide(FullscreenMenu *menu);
void menu_toggle(FullscreenMenu *menu);

// Menu item management
void menu_add_app(FullscreenMenu *menu, const char *name, const char *command);
void menu_add_workspace(FullscreenMenu *menu, const char *name);
void menu_add_window(FullscreenMenu *menu, Window win, const char *name);
void menu_add_separator(FullscreenMenu *menu);

// Menu population
void menu_populate_default_apps(FullscreenMenu *menu);

// Application launching
bool menu_launch_application(const char *command);

// Menu navigation
void menu_select_next(FullscreenMenu *menu);
void menu_select_prev(FullscreenMenu *menu);
void menu_select_next_row(FullscreenMenu *menu);
void menu_select_prev_row(FullscreenMenu *menu);
void menu_activate_selected(FullscreenMenu *menu);

// Menu rendering
void menu_draw(FullscreenMenu *menu);
void menu_draw_item(FullscreenMenu *menu, MenuItem *item, int x, int y, bool selected);

// Event handling
void menu_handle_key_press(FullscreenMenu *menu, XEvent *e);
void menu_handle_button_press(FullscreenMenu *menu, XEvent *e);
void menu_handle_motion_notify(FullscreenMenu *menu, XEvent *e);

// Cleanup
void menu_cleanup(FullscreenMenu *menu);

#endif // RETROWAVE_MENU_H
