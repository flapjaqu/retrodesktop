#include "retrowave/launcher.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xft/Xft.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <glib.h>

// Default launcher dimensions and appearance
#define LAUNCHER_ITEM_HEIGHT 40
#define LAUNCHER_ICON_SIZE 32
#define LAUNCHER_PADDING 10
#define LAUNCHER_BORDER 2
#define MAX_VISIBLE_ITEMS 10

// Create a new launcher menu
LauncherMenu* launcher_menu_create(Display *dpy, Window parent, int x, int y, int width, int height) {
    LauncherMenu *menu = calloc(1, sizeof(LauncherMenu));
    if (!menu) return NULL;
    
    menu->display = dpy;
    menu->parent = parent;
    menu->x = x;
    menu->y = y;
    menu->width = width;
    menu->height = height;
    menu->selected = -1;
    menu->scroll_offset = 0;
    
    // Default colors (can be customized later)
    menu->bg_color = 0x1E1E2E;      // Dark background
    menu->fg_color = 0xCDD6F4;      // Light text
    menu->hover_color = 0x45475A;   // Hover highlight
    menu->border_color = 0x89B4FA;  // Accent color
    
    // Create the window
    XSetWindowAttributes attr;
    attr.background_pixel = menu->bg_color;
    attr.border_pixel = menu->border_color;
    attr.override_redirect = True;  // Don't let window manager manage this window
    attr.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | 
                     ButtonMotionMask | PointerMotionMask | LeaveWindowMask;
    
    menu->window = XCreateWindow(dpy, parent, x, y, width, height, 0,
                               CopyFromParent, InputOutput, CopyFromParent,
                               CWBackPixel | CWBorderPixel | CWOverrideRedirect | CWEventMask,
                               &attr);
    
    if (!menu->window) {
        free(menu);
        return NULL;
    }
    
    // Set window class and name
    XStoreName(dpy, menu->window, "RetroWave Launcher");
    
    // Set window type to be a menu
    Atom net_wm_window_type = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    Atom net_wm_window_type_menu = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_MENU", False);
    XChangeProperty(dpy, menu->window, net_wm_window_type, XA_ATOM, 32,
                   PropModeReplace, (unsigned char *)&net_wm_window_type_menu, 1);
    
    // Load applications from standard locations
    const char *xdg_data_dirs = getenv("XDG_DATA_DIRS");
    if (!xdg_data_dirs) {
        xdg_data_dirs = "/usr/local/share/:/usr/share/";
    }
    
    // Parse desktop files
    AppEntry *apps = NULL;
    int app_count = 0;
    
    char *data_dirs = strdup(xdg_data_dirs);
    char *dir = strtok(data_dirs, ":");
    while (dir) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/applications", dir);
        
        int count = 0;
        AppEntry *new_apps = NULL;
        
        // Try to parse desktop files
        DIR *d = opendir(path);
        if (d) {
            struct dirent *entry;
            while ((entry = readdir(d)) != NULL) {
                if (strstr(entry->d_name, ".desktop")) {
                    char filepath[2048];
                    snprintf(filepath, sizeof(filepath), "%s/%s", path, entry->d_name);
                    
                    // Try to parse the desktop file
                    GKeyFile *keyfile = g_key_file_new();
                    if (g_key_file_load_from_file(keyfile, filepath, G_KEY_FILE_NONE, NULL)) {
                        // Skip hidden or non-application entries
                        if (g_key_file_get_boolean(keyfile, "Desktop Entry", "NoDisplay", NULL) ||
                            g_key_file_get_boolean(keyfile, "Desktop Entry", "Hidden", NULL)) {
                            g_key_file_free(keyfile);
                            continue;
                        }
                        
                        // Only show applications (not directories, links, etc.)
                        char *type = g_key_file_get_string(keyfile, "Desktop Entry", "Type", NULL);
                        if (!type || strcmp(type, "Application") != 0) {
                            g_free(type);
                            g_key_file_free(keyfile);
                            continue;
                        }
                        g_free(type);
                        
                        // Allocate memory for the new app
                        new_apps = realloc(new_apps, (count + 1) * sizeof(AppEntry));
                        AppEntry *app = &new_apps[count];
                        
                        // Read application info
                        app->name = g_key_file_get_locale_string(keyfile, "Desktop Entry", "Name", NULL, NULL);
                        app->exec = g_key_file_get_string(keyfile, "Desktop Entry", "Exec", NULL);
                        app->icon_name = g_key_file_get_string(keyfile, "Desktop Entry", "Icon", NULL);
                        app->comment = g_key_file_get_locale_string(keyfile, "Desktop Entry", "Comment", NULL, NULL);
                        app->categories = g_key_file_get_string(keyfile, "Desktop Entry", "Categories", NULL);
                        
                        // Only add if we have the required fields
                        if (app->name && app->exec) {
                            count++;
                        } else {
                            // Free partially allocated app
                            g_free(app->name);
                            g_free(app->exec);
                            g_free(app->icon_name);
                            g_free(app->comment);
                            g_free(app->categories);
                        }
                    }
                    g_key_file_free(keyfile);
                }
            }
            closedir(d);
        }
        
        // Merge with existing apps
        if (count > 0) {
            apps = realloc(apps, (app_count + count) * sizeof(AppEntry));
            memcpy(apps + app_count, new_apps, count * sizeof(AppEntry));
            app_count += count;
            free(new_apps);
        }
        
        dir = strtok(NULL, ":");
    }
    
    free(data_dirs);
    
    // Set the applications
    launcher_menu_set_apps(menu, apps, app_count);
    
    // Free temporary apps array
    for (int i = 0; i < app_count; i++) {
        g_free(apps[i].name);
        g_free(apps[i].exec);
        g_free(apps[i].icon_name);
        g_free(apps[i].comment);
        g_free(apps[i].categories);
    }
    free(apps);
    
    return menu;
}

// Set the list of applications in the launcher
void launcher_menu_set_apps(LauncherMenu *menu, const AppEntry *apps, int count) {
    // Free existing apps
    if (menu->apps) {
        for (int i = 0; i < menu->num_apps; i++) {
            free(menu->apps[i].name);
            free(menu->apps[i].exec);
            free(menu->apps[i].icon_name);
            free(menu->apps[i].comment);
            free(menu->apps[i].categories);
        }
        free(menu->apps);
        menu->apps = NULL;
        menu->num_apps = 0;
    }
    
    if (count > 0 && apps) {
        // Allocate new array and copy apps
        menu->apps = malloc(count * sizeof(AppEntry));
        if (!menu->apps) return;
        
        for (int i = 0; i < count; i++) {
            menu->apps[i].name = apps[i].name ? strdup(apps[i].name) : NULL;
            menu->apps[i].exec = apps[i].exec ? strdup(apps[i].exec) : NULL;
            menu->apps[i].icon_name = apps[i].icon_name ? strdup(apps[i].icon_name) : NULL;
            menu->apps[i].comment = apps[i].comment ? strdup(apps[i].comment) : NULL;
            menu->apps[i].categories = apps[i].categories ? strdup(apps[i].categories) : NULL;
        }
        
        menu->num_apps = count;
    }
    
    // Redraw the menu
    if (menu->visible) {
        XClearWindow(menu->display, menu->window);
    }
}

// Set the application selected callback
void launcher_menu_set_app_selected_callback(LauncherMenu *menu, 
                                           void (*callback)(const char *exec, void *data),
                                           void *user_data) {
    menu->on_app_selected = callback;
    menu->user_data = user_data;
}

// Show the launcher menu
void launcher_menu_show(LauncherMenu *menu) {
    if (!menu || menu->visible) return;
    
    // Position the menu below the panel
    XMoveResizeWindow(menu->display, menu->window, 
                     menu->x, menu->y, 
                     menu->width, menu->height);
    
    XMapRaised(menu->display, menu->window);
    XFlush(menu->display);
    
    menu->visible = true;
    menu->selected = -1;
    
    // Set input focus to the launcher
    XSetInputFocus(menu->display, menu->window, RevertToPointerRoot, CurrentTime);
    
    // Grab the pointer and keyboard
    XGrabPointer(menu->display, menu->window, True, 
                ButtonPressMask | ButtonReleaseMask | PointerMotionMask | LeaveWindowMask,
                GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
    
    XGrabKeyboard(menu->display, menu->window, False, 
                 GrabModeAsync, GrabModeAsync, CurrentTime);
}

// Hide the launcher menu
void launcher_menu_hide(LauncherMenu *menu) {
    if (!menu || !menu->visible) return;
    
    // Ungrab pointer and keyboard
    XUngrabPointer(menu->display, CurrentTime);
    XUngrabKeyboard(menu->display, CurrentTime);
    
    XUnmapWindow(menu->display, menu->window);
    XFlush(menu->display);
    
    menu->visible = false;
}

// Set menu position
void launcher_menu_set_position(LauncherMenu *menu, int x, int y) {
    if (!menu) return;
    
    menu->x = x;
    menu->y = y;
    
    if (menu->visible) {
        XMoveWindow(menu->display, menu->window, x, y);
    }
}

// Set menu size
void launcher_menu_set_size(LauncherMenu *menu, int width, int height) {
    if (!menu) return;
    
    menu->width = width;
    menu->height = height;
    
    if (menu->visible) {
        XResizeWindow(menu->display, menu->window, width, height);
    }
}

// Set menu colors
void launcher_menu_set_colors(LauncherMenu *menu, 
                             unsigned long bg, 
                             unsigned long fg, 
                             unsigned long hover, 
                             unsigned long border) {
    if (!menu) return;
    
    menu->bg_color = bg;
    menu->fg_color = fg;
    menu->hover_color = hover;
    menu->border_color = border;
    
    // Update window attributes
    XSetWindowBackground(menu->display, menu->window, bg);
    XSetWindowBorder(menu->display, menu->window, border);
    
    if (menu->visible) {
        XClearWindow(menu->display, menu->window);
    }
}

// Handle events for the launcher menu
void launcher_menu_handle_event(LauncherMenu *menu, XEvent *event) {
    if (!menu || !menu->visible) return;
    
    switch (event->type) {
        case Expose:
            // Handle expose event (redraw)
            // TODO: Implement drawing code
            break;
            
        case ButtonPress:
            // Handle mouse button press
            if (event->xbutton.button == Button1) {
                // Left mouse button
                int y = event->xbutton.y - LAUNCHER_PADDING;
                int item_height = LAUNCHER_ITEM_HEIGHT;
                int visible_items = (menu->height - 2 * LAUNCHER_PADDING) / item_height;
                
                // Calculate which item was clicked
                int clicked_item = menu->scroll_offset + (y / item_height);
                
                if (clicked_item >= 0 && clicked_item < menu->num_apps) {
                    // Launch the selected application
                    if (menu->on_app_selected && menu->apps[clicked_item].exec) {
                        menu->on_app_selected(menu->apps[clicked_item].exec, menu->user_data);
                    }
                    
                    // Hide the menu after selection
                    launcher_menu_hide(menu);
                }
            }
            break;
            
        case MotionNotify:
            // Handle mouse motion (update hover state)
            {
                int y = event->xmotion.y - LAUNCHER_PADDING;
                int item_height = LAUNCHER_ITEM_HEIGHT;
                int visible_items = (menu->height - 2 * LAUNCHER_PADDING) / item_height;
                
                int hovered_item = -1;
                if (y >= 0 && y < visible_items * item_height) {
                    hovered_item = menu->scroll_offset + (y / item_height);
                    if (hovered_item >= menu->num_apps) {
                        hovered_item = -1;
                    }
                }
                
                if (hovered_item != menu->selected) {
                    menu->selected = hovered_item;
                    XClearWindow(menu->display, menu->window);
                }
            }
            break;
            
        case LeaveNotify:
            // Handle mouse leave
            if (menu->selected != -1) {
                menu->selected = -1;
                XClearWindow(menu->display, menu->window);
            }
            break;
            
        case KeyPress:
            // Handle keyboard navigation
            {
                KeySym keysym = XLookupKeysym(&event->xkey, 0);
                
                switch (keysym) {
                    case XK_Escape:
                        // Close menu on Escape
                        launcher_menu_hide(menu);
                        break;
                        
                    case XK_Up:
                        // Move selection up
                        if (menu->selected > 0) {
                            menu->selected--;
                            
                            // Scroll if needed
                            if (menu->selected < menu->scroll_offset) {
                                menu->scroll_offset = menu->selected;
                            }
                            
                            XClearWindow(menu->display, menu->window);
                        }
                        break;
                        
                    case XK_Down:
                        // Move selection down
                        if (menu->selected < menu->num_apps - 1) {
                            menu->selected++;
                            
                            // Scroll if needed
                            int visible_items = (menu->height - 2 * LAUNCHER_PADDING) / LAUNCHER_ITEM_HEIGHT;
                            if (menu->selected >= menu->scroll_offset + visible_items) {
                                menu->scroll_offset++;
                            }
                            
                            XClearWindow(menu->display, menu->window);
                        }
                        break;
                        
                    case XK_Return:
                    case XK_KP_Enter:
                        // Launch selected application
                        if (menu->selected >= 0 && menu->selected < menu->num_apps) {
                            if (menu->on_app_selected && menu->apps[menu->selected].exec) {
                                menu->on_app_selected(menu->apps[menu->selected].exec, menu->user_data);
                            }
                            launcher_menu_hide(menu);
                        }
                        break;
                }
            }
            break;
    }
}

// Destroy the launcher menu and free resources
void launcher_menu_destroy(LauncherMenu *menu) {
    if (!menu) return;
    
    // Free applications
    if (menu->apps) {
        for (int i = 0; i < menu->num_apps; i++) {
            free(menu->apps[i].name);
            free(menu->apps[i].exec);
            free(menu->apps[i].icon_name);
            free(menu->apps[i].comment);
            free(menu->apps[i].categories);
        }
        free(menu->apps);
    }
    
    // Destroy the window
    if (menu->window) {
        XDestroyWindow(menu->display, menu->window);
    }
    
    free(menu);
}

// Parse desktop files from a directory
int launcher_parse_desktop_files(const char *dir_path, AppEntry **apps) {
    // This is a simplified version of the desktop file parsing logic
    // that's already implemented in launcher_menu_create
    // You can call launcher_menu_create and then access the apps array
    // or refactor the code to share the parsing logic
    
    // For now, just return 0 apps
    *apps = NULL;
    return 0;
}

// Free an array of AppEntry structures
void launcher_free_apps(AppEntry *apps, int count) {
    if (!apps) return;
    
    for (int i = 0; i < count; i++) {
        free(apps[i].name);
        free(apps[i].exec);
        free(apps[i].icon_name);
        free(apps[i].comment);
        free(apps[i].categories);
    }
    
    free(apps);
}
