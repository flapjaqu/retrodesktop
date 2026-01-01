#ifndef RETROWAVE_MENU_H
#define RETROWAVE_MENU_H

#include <X11/Xlib.h>
#include <stdbool.h>

typedef enum {
    MENU_ITEM_APP,
    MENU_ITEM_WORKSPACE,
    MENU_ITEM_SEPARATOR
} MenuItemType;

typedef struct {
    char *name;
    char *command;
    MenuItemType type;
    int workspace_id;
    Window window;
    bool active;
} MenuItem;

typedef struct {
    Display *display;
    Window root;
    Window window;
    
    int x, y;
    int width, height;
    bool visible;
    bool transparent;
    unsigned long opacity;
    
    unsigned long bg_color;
    unsigned long fg_color;
    unsigned long selected_color;
    unsigned long border_color;
    
    MenuItem *items;
    int num_items;
    int capacity;
    int selected_item;
    
    int grid_cols;
    int grid_rows;
    int item_width;
    int item_height;
} FullscreenMenu;

// Menu management functions
bool menu_init(FullscreenMenu *menu, Display *dpy, Window root, int screen_width, int screen_height);
void menu_show(FullscreenMenu *menu);
void menu_hide(FullscreenMenu *menu);
void menu_toggle(FullscreenMenu *menu);
void menu_add_app(FullscreenMenu *menu, const char *name, const char *command);
void menu_add_workspace(FullscreenMenu *menu, const char *name);
void menu_add_separator(FullscreenMenu *menu);
void menu_select_next(FullscreenMenu *menu);
void menu_select_prev(FullscreenMenu *menu);
void menu_activate_selected(FullscreenMenu *menu);
bool menu_launch_application(const char *command);
void menu_draw(FullscreenMenu *menu);
void menu_draw_item(FullscreenMenu *menu, MenuItem *item, int x, int y, bool selected);
void menu_handle_key_press(FullscreenMenu *menu, XEvent *e);
void menu_handle_button_press(FullscreenMenu *menu, XEvent *e);
void menu_handle_motion_notify(FullscreenMenu *menu, XEvent *e);
void menu_populate_default_apps(FullscreenMenu *menu);
void menu_cleanup(FullscreenMenu *menu);

#endif // RETROWAVE_MENU_H
