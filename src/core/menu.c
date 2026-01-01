#include "retrowave/menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

// Menu configuration
#define MENU_OPACITY 0x80000000  // 50% transparency
#define MENU_GRID_COLS 4
#define MENU_GRID_ROWS 3
#define MENU_ITEM_MARGIN 20
#define MENU_ITEM_HEIGHT 80
#define MENU_BORDER_WIDTH 2

// Colors
#define MENU_BG_COLOR 0x1A1A1A
#define MENU_FG_COLOR 0xFFFFFF
#define MENU_SELECTED_COLOR 0x4A90E2
#define MENU_BORDER_COLOR 0x333333

// Initialize fullscreen menu
bool menu_init(FullscreenMenu *menu, Display *dpy, Window root, int screen_width, int screen_height) {
    if (!menu || !dpy) return false;
    
    menu->display = dpy;
    menu->root = root;
    menu->width = screen_width;
    menu->height = screen_height;
    menu->visible = false;
    menu->selected_item = 0;
    
    // Set colors
    menu->bg_color = MENU_BG_COLOR;
    menu->fg_color = MENU_FG_COLOR;
    menu->selected_color = MENU_SELECTED_COLOR;
    menu->border_color = MENU_BORDER_COLOR;
    
    // Set transparency
    menu->transparent = true;
    menu->opacity = MENU_OPACITY;
    
    // Initialize menu items
    menu->capacity = 20;
    menu->items = calloc(menu->capacity, sizeof(MenuItem));
    menu->num_items = 0;
    
    // Set grid layout
    menu->grid_cols = MENU_GRID_COLS;
    menu->grid_rows = MENU_GRID_ROWS;
    
    // Create menu window
    menu->window = XCreateSimpleWindow(
        dpy, root,
        0, 0, screen_width, screen_height,
        MENU_BORDER_WIDTH, menu->border_color, menu->bg_color
    );
    
    // Set window properties
    XSetWindowAttributes attr;
    attr.override_redirect = True;
    attr.event_mask = ExposureMask | KeyPressMask | ButtonPressMask | 
                      ButtonReleaseMask | PointerMotionMask | StructureNotifyMask;
    XChangeWindowAttributes(dpy, menu->window, CWOverrideRedirect | CWEventMask, &attr);
    
    // Populate menu with default applications
    menu_populate_default_apps(menu);
    
    return true;
}

// Populate menu with default applications
void menu_populate_default_apps(FullscreenMenu *menu) {
    if (!menu) return;
    
    // Add common applications
    menu_add_app(menu, "Terminal", "xterm");
    menu_add_app(menu, "File Manager", "nautilus");
    menu_add_app(menu, "Web Browser", "firefox");
    menu_add_app(menu, "Text Editor", "gedit");
    menu_add_app(menu, "Calculator", "gnome-calculator");
    menu_add_app(menu, "Image Viewer", "eog");
    menu_add_app(menu, "Music Player", "rhythmbox");
    menu_add_app(menu, "Video Player", "vlc");
    
    // Add separator
    menu_add_separator(menu);
    
    // Add workspace shortcuts
    menu_add_workspace(menu, "Workspace 1");
    menu_add_workspace(menu, "Workspace 2");
    menu_add_workspace(menu, "Workspace 3");
    menu_add_workspace(menu, "Workspace 4");
}

// Show menu
void menu_show(FullscreenMenu *menu) {
    if (!menu || menu->visible) return;
    
    XMapRaised(menu->display, menu->window);
    menu->visible = true;
    menu_draw(menu);
    XGrabKeyboard(menu->display, menu->window, False, GrabModeAsync, GrabModeAsync, CurrentTime);
    XGrabPointer(menu->display, menu->window, False, 
                ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
}

// Hide menu
void menu_hide(FullscreenMenu *menu) {
    if (!menu || !menu->visible) return;
    
    XUnmapWindow(menu->display, menu->window);
    menu->visible = false;
    XUngrabKeyboard(menu->display, CurrentTime);
    XUngrabPointer(menu->display, CurrentTime);
}

// Toggle menu visibility
void menu_toggle(FullscreenMenu *menu) {
    if (menu->visible) {
        menu_hide(menu);
    } else {
        menu_show(menu);
    }
}

// Add application to menu
void menu_add_app(FullscreenMenu *menu, const char *name, const char *command) {
    if (!menu || !name || !command) return;
    
    if (menu->num_items >= menu->capacity) {
        menu->capacity *= 2;
        menu->items = realloc(menu->items, menu->capacity * sizeof(MenuItem));
    }
    
    MenuItem *item = &menu->items[menu->num_items++];
    item->name = strdup(name);
    item->command = strdup(command);
    item->type = MENU_ITEM_APP;
    item->active = false;
}

// Add workspace to menu
void menu_add_workspace(FullscreenMenu *menu, const char *name) {
    if (!menu || !name) return;
    
    if (menu->num_items >= menu->capacity) {
        menu->capacity *= 2;
        menu->items = realloc(menu->items, menu->capacity * sizeof(MenuItem));
    }
    
    MenuItem *item = &menu->items[menu->num_items++];
    item->name = strdup(name);
    item->command = NULL;
    item->type = MENU_ITEM_WORKSPACE;
    item->workspace_id = menu->num_items - 1; // Auto-assign workspace ID
    item->window = None;
    item->active = false;
}

// Add separator to menu
void menu_add_separator(FullscreenMenu *menu) {
    if (!menu) return;
    
    if (menu->num_items >= menu->capacity) {
        menu->capacity *= 2;
        menu->items = realloc(menu->items, menu->capacity * sizeof(MenuItem));
    }
    
    MenuItem *item = &menu->items[menu->num_items++];
    item->name = NULL;
    item->command = NULL;
    item->type = MENU_ITEM_SEPARATOR;
    item->active = false;
}

// Select next item
void menu_select_next(FullscreenMenu *menu) {
    if (!menu || menu->num_items == 0) return;
    
    do {
        menu->selected_item = (menu->selected_item + 1) % menu->num_items;
    } while (menu->items[menu->selected_item].type == MENU_ITEM_SEPARATOR);
    
    menu_draw(menu);
}

// Select previous item
void menu_select_prev(FullscreenMenu *menu) {
    if (!menu || menu->num_items == 0) return;
    
    do {
        menu->selected_item = (menu->selected_item - 1 + menu->num_items) % menu->num_items;
    } while (menu->items[menu->selected_item].type == MENU_ITEM_SEPARATOR);
    
    menu_draw(menu);
}

// Activate selected item
void menu_activate_selected(FullscreenMenu *menu) {
    if (!menu || menu->num_items == 0) return;
    
    MenuItem *item = &menu->items[menu->selected_item];
    
    switch (item->type) {
        case MENU_ITEM_APP:
            if (item->command) {
                printf("Launching: %s (%s)\n", item->name, item->command);
                menu_launch_application(item->command);
            }
            break;
            
        case MENU_ITEM_WORKSPACE:
            if (item->name) {
                printf("Switching to: %s\n", item->name);
                // Extract workspace number from name (e.g., "Workspace 1" -> 0)
                int workspace_num = atoi(item->name + strlen("Workspace ")) - 1;
                if (workspace_num >= 0 && workspace_num < 8) {
                    // This would need to be passed the window manager instance
                    // For now, we'll just print the action
                    printf("Would switch to workspace %d\n", workspace_num);
                }
            }
            break;
            
        case MENU_ITEM_SEPARATOR:
            // Do nothing for separators
            break;
    }
    
    // Hide menu after activation
    menu_hide(menu);
}

// Launch an application
bool menu_launch_application(const char *command) {
    if (!command) return false;
    
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        setsid(); // Create new session
        execlp("/bin/sh", "sh", "-c", command, NULL);
        exit(1); // If exec fails
    } else if (pid > 0) {
        // Parent process
        printf("Application launched with PID: %d\n", pid);
        return true;
    } else {
        // Fork failed
        perror("fork");
        return false;
    }
}

// Draw menu
void menu_draw(FullscreenMenu *menu) {
    if (!menu || !menu->visible) return;
    
    // Clear background
    GC gc = XCreateGC(menu->display, menu->window, 0, NULL);
    XSetForeground(menu->display, gc, menu->bg_color);
    XFillRectangle(menu->display, menu->window, gc, 0, 0, menu->width, menu->height);
    
    // Draw menu items in grid
    int x = MENU_ITEM_MARGIN;
    int y = MENU_ITEM_MARGIN;
    
    for (int i = 0; i < menu->num_items; i++) {
        if (menu->items[i].type == MENU_ITEM_SEPARATOR) {
            // Move to next row
            y += menu->item_height + MENU_ITEM_MARGIN;
            x = MENU_ITEM_MARGIN;
            continue;
        }
        
        bool selected = (i == menu->selected_item);
        menu_draw_item(menu, &menu->items[i], x, y, selected);
        
        x += menu->item_width + MENU_ITEM_MARGIN;
        if ((i + 1) % menu->grid_cols == 0) {
            x = MENU_ITEM_MARGIN;
            y += menu->item_height + MENU_ITEM_MARGIN;
        }
    }
    
    XFreeGC(menu->display, gc);
    XFlush(menu->display);
}

// Draw individual menu item
void menu_draw_item(FullscreenMenu *menu, MenuItem *item, int x, int y, bool selected) {
    if (!menu || !item) return;
    
    GC gc = XCreateGC(menu->display, menu->window, 0, NULL);
    
    // Draw item background
    unsigned long bg_color = selected ? menu->selected_color : menu->bg_color;
    XSetForeground(menu->display, gc, bg_color);
    XFillRectangle(menu->display, menu->window, gc, x, y, menu->item_width, menu->item_height);
    
    // Draw border
    XSetForeground(menu->display, gc, menu->border_color);
    XDrawRectangle(menu->display, menu->window, gc, x, y, menu->item_width, menu->item_height);
    
    // Draw text
    if (item->name) {
        XSetForeground(menu->display, gc, menu->fg_color);
        XDrawString(menu->display, menu->window, gc, x + 10, y + menu->item_height / 2 + 4,
                   item->name, strlen(item->name));
    }
    
    XFreeGC(menu->display, gc);
}

// Handle key press events
void menu_handle_key_press(FullscreenMenu *menu, XEvent *e) {
    if (!menu || !e) return;
    
    KeySym keysym = XKeycodeToKeysym(menu->display, e->xkey.keycode, 0);
    
    switch (keysym) {
        case XK_Escape:
            menu_hide(menu);
            break;
            
        case XK_Return:
        case XK_KP_Enter:
        case XK_space:
            menu_activate_selected(menu);
            break;
            
        case XK_Up:
            menu_select_prev(menu);
            break;
            
        case XK_Down:
            menu_select_next(menu);
            break;
            
        case XK_Left:
            menu_select_prev(menu);
            break;
            
        case XK_Right:
            menu_select_next(menu);
            break;
            
        default:
            break;
    }
}

// Handle button press events
void menu_handle_button_press(FullscreenMenu *menu, XEvent *e) {
    if (!menu || !e) return;
    
    // Calculate which item was clicked
    int x = e->xbutton.x;
    int y = e->xbutton.y;
    
    int col = (x - MENU_ITEM_MARGIN) / (menu->item_width + MENU_ITEM_MARGIN);
    int row = (y - MENU_ITEM_MARGIN) / (menu->item_height + MENU_ITEM_MARGIN);
    
    if (col >= 0 && col < menu->grid_cols && row >= 0 && row < menu->grid_rows) {
        int item_index = row * menu->grid_cols + col;
        if (item_index < menu->num_items && menu->items[item_index].type != MENU_ITEM_SEPARATOR) {
            menu->selected_item = item_index;
            menu_draw(menu);
            menu_activate_selected(menu);
        }
    }
}

// Handle motion events
void menu_handle_motion_notify(FullscreenMenu *menu, XEvent *e) {
    if (!menu || !e) return;
    
    // Calculate which item the mouse is over
    int x = e->xmotion.x;
    int y = e->xmotion.y;
    
    int col = (x - MENU_ITEM_MARGIN) / (menu->item_width + MENU_ITEM_MARGIN);
    int row = (y - MENU_ITEM_MARGIN) / (menu->item_height + MENU_ITEM_MARGIN);
    
    if (col >= 0 && col < menu->grid_cols && row >= 0 && row < menu->grid_rows) {
        int item_index = row * menu->grid_cols + col;
        if (item_index < menu->num_items && menu->items[item_index].type != MENU_ITEM_SEPARATOR) {
            if (item_index != menu->selected_item) {
                menu->selected_item = item_index;
                menu_draw(menu);
            }
        }
    }
}

// Cleanup menu
void menu_cleanup(FullscreenMenu *menu) {
    if (!menu) return;
    
    // Free menu items
    for (int i = 0; i < menu->num_items; i++) {
        if (menu->items[i].name) free(menu->items[i].name);
        if (menu->items[i].command) free(menu->items[i].command);
    }
    
    if (menu->items) free(menu->items);
    
    // Destroy window
    if (menu->window) {
        XDestroyWindow(menu->display, menu->window);
    }
}
