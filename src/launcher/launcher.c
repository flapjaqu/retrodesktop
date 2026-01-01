/**
 * Application Launcher Implementation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include "retrowave/launcher.h"
#include "retrowave/theme.h"

// Animation duration in milliseconds
#define ANIMATION_DURATION 200

// Helper functions
static void create_launcher_window(Launcher *launcher);
static void setup_ui_elements(Launcher *launcher);
static void update_items(Launcher *launcher);
static void render_category_view(Launcher *launcher);
static void render_search_view(Launcher *launcher);
static void render_item(Launcher *launcher, LauncherItem *item);
static void handle_key_press(Launcher *launcher, XKeyEvent *event);
static void handle_button_press(Launcher *launcher, XButtonEvent *event);
static void handle_motion_notify(Launcher *launcher, XMotionEvent *event);
static void start_animation(Launcher *launcher);
static void update_animation(Launcher *launcher);

/**
 * Initialize launcher
 */
bool launcher_init(Launcher *launcher, Display *display, int screen, Window root) {
    if (!launcher || !display) return false;
    
    // Clear launcher structure
    memset(launcher, 0, sizeof(Launcher));
    
    launcher->display = display;
    launcher->screen = screen;
    launcher->root = root;
    launcher->selected_item = -1;
    
    // Get default configuration
    launcher_get_default_config(&launcher->config);
    
    // Initialize desktop database
    if (!desktop_database_init(&launcher->database)) {
        fprintf(stderr, "Failed to initialize desktop database\n");
        return false;
    }
    
    // Scan for applications
    if (!desktop_database_scan(&launcher->database)) {
        fprintf(stderr, "Failed to scan for applications\n");
        desktop_database_cleanup(&launcher->database);
        return false;
    }
    
    // Create launcher window
    create_launcher_window(launcher);
    
    // Setup UI elements
    setup_ui_elements(launcher);
    
    // Initialize items array
    launcher->max_items = 100;
    launcher->items = calloc(launcher->max_items, sizeof(LauncherItem));
    if (!launcher->items) {
        fprintf(stderr, "Failed to allocate launcher items\n");
        launcher_cleanup(launcher);
        return false;
    }
    
    // Update initial items
    update_items(launcher);
    
    launcher->running = true;
    printf("Launcher initialized with %d applications\n", launcher->database.num_entries);
    
    return true;
}

/**
 * Clean up launcher
 */
void launcher_cleanup(Launcher *launcher) {
    if (!launcher) return;
    
    // Save state
    launcher_save_state(launcher);
    
    // Cleanup desktop database
    desktop_database_cleanup(&launcher->database);
    
    // Free items
    free(launcher->items);
    
    // Cleanup X11 resources
    if (launcher->gc) {
        XFreeGC(launcher->display, launcher->gc);
    }
    if (launcher->font) {
        XFreeFont(launcher->display, launcher->font);
    }
    if (launcher->double_buffer) {
        XFreePixmap(launcher->display, launcher->double_buffer);
    }
    if (launcher->window) {
        XDestroyWindow(launcher->display, launcher->window);
    }
    if (launcher->search_bar) {
        XDestroyWindow(launcher->display, launcher->search_bar);
    }
    if (launcher->category_list) {
        XDestroyWindow(launcher->display, launcher->category_list);
    }
    if (launcher->app_list) {
        XDestroyWindow(launcher->display, launcher->app_list);
    }
    
    launcher->running = false;
}

/**
 * Show launcher
 */
bool launcher_show(Launcher *launcher) {
    if (!launcher || !launcher->running) return false;
    
    if (launcher->visible) {
        return true; // Already visible
    }
    
    // Reset state
    launcher->selected_item = 0;
    launcher->scroll_offset = 0;
    launcher->search_query[0] = '\0';
    launcher->view_mode = LAUNCHER_VIEW_CATEGORIES;
    
    // Update items
    update_items(launcher);
    
    // Show window
    XMapRaised(launcher->display, launcher->window);
    launcher->visible = true;
    
    // Set input focus
    XSetInputFocus(launcher->display, launcher->search_bar, 
                   RevertToParent, CurrentTime);
    
    // Start show animation
    if (launcher->config.enable_animations) {
        start_animation(launcher);
    }
    
    // Render
    launcher_render(launcher);
    
    return true;
}

/**
 * Hide launcher
 */
void launcher_hide(Launcher *launcher) {
    if (!launcher || !launcher->visible) return;
    
    // Hide window
    XUnmapWindow(launcher->display, launcher->window);
    launcher->visible = false;
    
    // Call close callback
    if (launcher->on_close) {
        launcher->on_close(launcher->userdata);
    }
}

/**
 * Toggle launcher visibility
 */
void launcher_toggle(Launcher *launcher) {
    if (launcher->visible) {
        launcher_hide(launcher);
    } else {
        launcher_show(launcher);
    }
}

/**
 * Handle X11 events for launcher
 */
void launcher_handle_event(Launcher *launcher, XEvent *event) {
    if (!launcher || !launcher->running) return;
    
    switch (event->type) {
        case Expose:
            if (event->xexpose.count == 0) {
                launcher_render(launcher);
            }
            break;
            
        case KeyPress:
            handle_key_press(launcher, &event->xkey);
            break;
            
        case ButtonPress:
            handle_button_press(launcher, &event->xbutton);
            break;
            
        case MotionNotify:
            handle_motion_notify(launcher, &event->xmotion);
            break;
            
        case FocusOut:
            // Hide when focus is lost (unless going to child window)
            if (event->xfocus.mode == NotifyNormal) {
                launcher_hide(launcher);
            }
            break;
    }
}

/**
 * Update launcher state
 */
void launcher_update(Launcher *launcher) {
    if (!launcher || !launcher->visible) return;
    
    // Update animations
    if (launcher->animating) {
        update_animation(launcher);
    }
    
    // Update search if needed
    // (Search updates are handled in key press events)
}

/**
 * Render launcher
 */
void launcher_render(Launcher *launcher) {
    if (!launcher || !launcher->visible) return;
    
    // Clear window
    XClearWindow(launcher->display, launcher->window);
    
    // Render based on current view mode
    switch (launcher->view_mode) {
        case LAUNCHER_VIEW_CATEGORIES:
            render_category_view(launcher);
            break;
        case LAUNCHER_VIEW_CATEGORY:
        case LAUNCHER_VIEW_FAVORITES:
        case LAUNCHER_VIEW_RECENT:
            // Render app list
            for (int i = 0; i < launcher->num_items; i++) {
                if (launcher->items[i].visible) {
                    render_item(launcher, &launcher->items[i]);
                }
            }
            break;
        case LAUNCHER_VIEW_SEARCH:
            render_search_view(launcher);
            break;
    }
    
    // Flush display
    XFlush(launcher->display);
}

/**
 * Get default launcher configuration
 */
void launcher_get_default_config(LauncherConfig *config) {
    if (!config) return;
    
    memset(config, 0, sizeof(LauncherConfig));
    
    config->width = 600;
    config->height = 400;
    config->item_height = 40;
    config->icon_size = 32;
    config->padding = 8;
    config->max_items = 10;
    config->show_categories = true;
    config->show_search = true;
    config->show_favorites = true;
    config->show_recent = true;
    config->enable_animations = true;
    strcpy(config->font_name, "sans-serif");
    
    // Get colors from theme
    config->bg_color = 0x2D2D2D;      // Dark background
    config->fg_color = 0xFFFFFF;      // White text
    config->sel_color = 0x4A90E2;     // Blue selection
    config->cat_color = 0x888888;      // Gray category text
}

/**
 * Switch to view mode
 */
void launcher_set_view_mode(Launcher *launcher, LauncherViewMode mode) {
    if (!launcher) return;
    
    launcher->view_mode = mode;
    launcher->selected_item = 0;
    launcher->scroll_offset = 0;
    update_items(launcher);
    launcher_render(launcher);
}

/**
 * Switch to category view
 */
void launcher_show_category(Launcher *launcher, ApplicationCategory category) {
    if (!launcher) return;
    
    launcher->view_mode = LAUNCHER_VIEW_CATEGORY;
    launcher->current_category = category;
    launcher->selected_item = 0;
    launcher->scroll_offset = 0;
    update_items(launcher);
    launcher_render(launcher);
}

/**
 * Perform search
 */
void launcher_search(Launcher *launcher, const char *query) {
    if (!launcher) return;
    
    strncpy(launcher->search_query, query, sizeof(launcher->search_query) - 1);
    launcher->search_query[sizeof(launcher->search_query) - 1] = '\0';
    
    if (strlen(query) == 0) {
        // Empty search - go back to categories
        launcher_set_view_mode(launcher, LAUNCHER_VIEW_CATEGORIES);
        return;
    }
    
    // Perform search
    launcher->num_search_results = desktop_database_search(
        &launcher->database, query,
        launcher->search_results, 50);
    
    launcher->view_mode = LAUNCHER_VIEW_SEARCH;
    launcher->selected_item = 0;
    launcher->scroll_offset = 0;
    update_items(launcher);
    launcher_render(launcher);
}

/**
 * Select next item
 */
void launcher_select_next(Launcher *launcher) {
    if (!launcher || launcher->num_items == 0) return;
    
    // Find next visible item
    int next = launcher->selected_item + 1;
    while (next < launcher->num_items && !launcher->items[next].visible) {
        next++;
    }
    
    if (next < launcher->num_items) {
        launcher->selected_item = next;
        
        // Auto-scroll if needed
        if (launcher->selected_item >= launcher->scroll_offset + launcher->config.max_items) {
            launcher->scroll_offset = launcher->selected_item - launcher->config.max_items + 1;
        }
        
        launcher_render(launcher);
    }
}

/**
 * Select previous item
 */
void launcher_select_previous(Launcher *launcher) {
    if (!launcher || launcher->num_items == 0) return;
    
    // Find previous visible item
    int prev = launcher->selected_item - 1;
    while (prev >= 0 && !launcher->items[prev].visible) {
        prev--;
    }
    
    if (prev >= 0) {
        launcher->selected_item = prev;
        
        // Auto-scroll if needed
        if (launcher->selected_item < launcher->scroll_offset) {
            launcher->scroll_offset = launcher->selected_item;
        }
        
        launcher_render(launcher);
    }
}

/**
 * Launch selected application
 */
bool launcher_launch_selected(Launcher *launcher) {
    if (!launcher) return false;
    
    LauncherItem *item = launcher_get_selected_item(launcher);
    if (!item || item->type != LAUNCHER_ITEM_APP) {
        return false;
    }
    
    return launcher_launch_app(launcher, item->app);
}

/**
 * Launch specific application
 */
bool launcher_launch_app(Launcher *launcher, DesktopEntry *app) {
    if (!launcher || !app) return false;
    
    // Increment launch count
    desktop_entry_increment_launch(&launcher->database, app);
    
    // Launch application
    bool success = desktop_entry_execute(app, NULL);
    
    // Call callback
    if (launcher->on_app_launch) {
        launcher->on_app_launch(app, launcher->userdata);
    }
    
    // Hide launcher
    launcher_hide(launcher);
    
    return success;
}

/**
 * Set callbacks
 */
void launcher_set_callbacks(Launcher *launcher,
                         void (*on_app_launch)(DesktopEntry *app, void *userdata),
                         void (*on_close)(void *userdata),
                         void *userdata) {
    if (!launcher) return;
    
    launcher->on_app_launch = on_app_launch;
    launcher->on_close = on_close;
    launcher->userdata = userdata;
}

/**
 * Get current selected item
 */
LauncherItem *launcher_get_selected_item(Launcher *launcher) {
    if (!launcher || 
        launcher->selected_item < 0 || 
        launcher->selected_item >= launcher->num_items) {
        return NULL;
    }
    
    return &launcher->items[launcher->selected_item];
}

/**
 * Get item at position
 */
LauncherItem *launcher_get_item_at(Launcher *launcher, int x, int y) {
    if (!launcher) return NULL;
    
    for (int i = 0; i < launcher->num_items; i++) {
        LauncherItem *item = &launcher->items[i];
        if (item->visible &&
            x >= item->x && x < item->x + item->width &&
            y >= item->y && y < item->y + item->height) {
            return item;
        }
    }
    
    return NULL;
}

/**
 * Refresh application database
 */
bool launcher_refresh_database(Launcher *launcher) {
    if (!launcher) return false;
    
    // Clear current database
    desktop_database_cleanup(&launcher->database);
    
    // Reinitialize
    if (!desktop_database_init(&launcher->database)) {
        return false;
    }
    
    // Rescan
    if (!desktop_database_scan(&launcher->database)) {
        desktop_database_cleanup(&launcher->database);
        return false;
    }
    
    // Update items
    update_items(launcher);
    
    return true;
}

/**
 * Save launcher state
 */
bool launcher_save_state(Launcher *launcher) {
    // TODO: Implement state saving (favorites, recent apps, etc.)
    (void)launcher;
    return true;
}

/**
 * Load launcher state
 */
bool launcher_load_state(Launcher *launcher) {
    // TODO: Implement state loading
    (void)launcher;
    return true;
}

// Helper function implementations

static void create_launcher_window(Launcher *launcher) {
    // Calculate window position (center on screen)
    int screen_width = DisplayWidth(launcher->display, launcher->screen);
    int screen_height = DisplayHeight(launcher->display, launcher->screen);
    
    int x = (screen_width - launcher->config.width) / 2;
    int y = (screen_height - launcher->config.height) / 2;
    
    // Set window attributes
    XSetWindowAttributes attr;
    attr.background_pixel = launcher->config.bg_color;
    attr.border_pixel = 0;
    attr.override_redirect = True; // Don't let WM manage this window
    attr.event_mask = ExposureMask | KeyPressMask | ButtonPressMask |
                     ButtonReleaseMask | PointerMotionMask | FocusChangeMask;
    
    // Create main window
    launcher->window = XCreateWindow(launcher->display, launcher->root,
                                   x, y, launcher->config.width, launcher->config.height,
                                   0, CopyFromParent, InputOutput, CopyFromParent,
                                   CWBackPixel | CWBorderPixel | CWOverrideRedirect | CWEventMask,
                                   &attr);
    
    // Set window properties
    XStoreName(launcher->display, launcher->window, "RetroFusion Launcher");
    
    // Set window type to DIALOG for EWMH compliance
    Atom dialog_type = XInternAtom(launcher->display, "_NET_WM_WINDOW_TYPE_DIALOG", False);
    XChangeProperty(launcher->display, launcher->window,
                   XInternAtom(launcher->display, "_NET_WM_WINDOW_TYPE", False),
                   XA_ATOM, 32, PropModeReplace,
                   (unsigned char *)&dialog_type, 1);
    
    // Create graphics context
    launcher->gc = XCreateGC(launcher->display, launcher->window, 0, NULL);
    
    // Load font
    launcher->font = XLoadQueryFont(launcher->display, launcher->config.font_name);
    if (!launcher->font) {
        // Fallback to fixed font
        launcher->font = XLoadQueryFont(launcher->display, "fixed");
    }
    
    if (launcher->font) {
        XSetFont(launcher->display, launcher->gc, launcher->font->fid);
    }
}

static void setup_ui_elements(Launcher *launcher) {
    // TODO: Create sub-windows for search bar, category list, etc.
    // For now, we'll draw everything in the main window
    (void)launcher;
}

static void update_items(Launcher *launcher) {
    if (!launcher) return;
    
    // Clear current items
    for (int i = 0; i < launcher->num_items; i++) {
        if (launcher->items[i].type == LAUNCHER_ITEM_APP) {
            // Don't free app data - it's owned by database
        }
    }
    launcher->num_items = 0;
    
    int y = launcher->config.padding;
    
    switch (launcher->view_mode) {
        case LAUNCHER_VIEW_CATEGORIES:
            // Add category items
            for (int i = 0; i < CAT_COUNT; i++) {
                if (launcher->num_items >= launcher->max_items) break;
                
                LauncherItem *item = &launcher->items[launcher->num_items++];
                memset(item, 0, sizeof(LauncherItem));
                
                item->type = LAUNCHER_ITEM_CATEGORY;
                item->category = (ApplicationCategory)i;
                strncpy(item->label, desktop_category_name(item->category), 
                       sizeof(item->label) - 1);
                strncpy(item->icon_path, desktop_category_icon(item->category),
                       sizeof(item->icon_path) - 1);
                
                item->x = launcher->config.padding;
                item->y = y;
                item->width = launcher->config.width - launcher->config.padding * 2;
                item->height = launcher->config.item_height;
                item->visible = true;
                
                y += item->height + launcher->config.padding;
            }
            break;
            
        case LAUNCHER_VIEW_CATEGORY: {
            // Add apps from specific category
            DesktopEntry *apps[50];
            int num_apps = desktop_database_find_by_category(
                &launcher->database, launcher->current_category,
                apps, 50);
            
            for (int i = 0; i < num_apps && launcher->num_items < launcher->max_items; i++) {
                LauncherItem *item = &launcher->items[launcher->num_items++];
                memset(item, 0, sizeof(LauncherItem));
                
                item->type = LAUNCHER_ITEM_APP;
                item->app = apps[i];
                strncpy(item->label, apps[i]->name, sizeof(item->label) - 1);
                strncpy(item->icon_path, apps[i]->icon, sizeof(item->icon_path) - 1);
                
                item->x = launcher->config.padding;
                item->y = y;
                item->width = launcher->config.width - launcher->config.padding * 2;
                item->height = launcher->config.item_height;
                item->visible = true;
                
                y += item->height + launcher->config.padding;
            }
            break;
        }
        
        case LAUNCHER_VIEW_SEARCH:
            // Add search results
            for (int i = 0; i < launcher->num_search_results && 
                 launcher->num_items < launcher->max_items; i++) {
                LauncherItem *item = &launcher->items[launcher->num_items++];
                memset(item, 0, sizeof(LauncherItem));
                
                item->type = LAUNCHER_ITEM_APP;
                item->app = launcher->search_results[i];
                strncpy(item->label, launcher->search_results[i]->name, 
                       sizeof(item->label) - 1);
                strncpy(item->icon_path, launcher->search_results[i]->icon,
                       sizeof(item->icon_path) - 1);
                
                item->x = launcher->config.padding;
                item->y = y;
                item->width = launcher->config.width - launcher->config.padding * 2;
                item->height = launcher->config.item_height;
                item->visible = true;
                
                y += item->height + launcher->config.padding;
            }
            break;
            
        default:
            break;
    }
}

static void render_category_view(Launcher *launcher) {
    // Render category items
    for (int i = 0; i < launcher->num_items; i++) {
        if (launcher->items[i].visible) {
            render_item(launcher, &launcher->items[i]);
        }
    }
}

static void render_search_view(Launcher *launcher) {
    // Render search bar
    int search_y = launcher->config.padding;
    XSetForeground(launcher->display, launcher->gc, launcher->config.fg_color);
    XDrawString(launcher->display, launcher->window, launcher->gc,
               launcher->config.padding, search_y + 20,
               "Search: ", 7);
    
    if (strlen(launcher->search_query) > 0) {
        XDrawString(launcher->display, launcher->window, launcher->gc,
                   launcher->config.padding + 50, search_y + 20,
                   launcher->search_query, strlen(launcher->search_query));
    }
    
    // Render search results
    int results_y = search_y + 40;
    for (int i = 0; i < launcher->num_items; i++) {
        if (launcher->items[i].visible) {
            launcher->items[i].y = results_y;
            render_item(launcher, &launcher->items[i]);
            results_y += launcher->items[i].height + launcher->config.padding;
        }
    }
}

static void render_item(Launcher *launcher, LauncherItem *item) {
    if (!launcher || !item || !item->visible) return;
    
    // Set colors based on selection state
    if (item->selected) {
        XSetForeground(launcher->display, launcher->gc, launcher->config.sel_color);
        XFillRectangle(launcher->display, launcher->window, launcher->gc,
                      item->x, item->y, item->width, item->height);
        XSetForeground(launcher->display, launcher->gc, launcher->config.fg_color);
    } else {
        XSetForeground(launcher->display, launcher->gc, launcher->config.fg_color);
    }
    
    // Draw icon placeholder
    int icon_x = item->x + launcher->config.padding;
    int icon_y = item->y + (item->height - launcher->config.icon_size) / 2;
    
    XDrawRectangle(launcher->display, launcher->window, launcher->gc,
                  icon_x, icon_y,
                  launcher->config.icon_size, launcher->config.icon_size);
    
    // Draw label
    int text_x = icon_x + launcher->config.icon_size + launcher->config.padding;
    int text_y = item->y + (item->height + 10) / 2; // Approximate vertical center
    
    XDrawString(launcher->display, launcher->window, launcher->gc,
               text_x, text_y,
               item->label, strlen(item->label));
}

static void handle_key_press(Launcher *launcher, XKeyEvent *event) {
    if (!launcher) return;
    
    KeySym keysym = XKeycodeToKeysym(launcher->display, event->keycode, 0);
    char buffer[10];
    int len = XLookupString(event, buffer, sizeof(buffer), &keysym, NULL);
    
    switch (keysym) {
        case XK_Escape:
            launcher_hide(launcher);
            break;
            
        case XK_Return:
        case XK_KP_Enter:
            if (launcher->selected_item >= 0 && 
                launcher->items[launcher->selected_item].type == LAUNCHER_ITEM_CATEGORY) {
                // Enter category
                launcher_show_category(launcher, 
                    launcher->items[launcher->selected_item].category);
            } else {
                // Launch application
                launcher_launch_selected(launcher);
            }
            break;
            
        case XK_Up:
            launcher_select_previous(launcher);
            break;
            
        case XK_Down:
            launcher_select_next(launcher);
            break;
            
        case XK_BackSpace:
            if (strlen(launcher->search_query) > 0) {
                launcher->search_query[strlen(launcher->search_query) - 1] = '\0';
                launcher_search(launcher, launcher->search_query);
            }
            break;
            
        default:
            if (len > 0 && isprint(buffer[0])) {
                // Add character to search
                char new_query[256];
                snprintf(new_query, sizeof(new_query), "%s%c", 
                        launcher->search_query, buffer[0]);
                launcher_search(launcher, new_query);
            }
            break;
    }
}

static void handle_button_press(Launcher *launcher, XButtonEvent *event) {
    if (!launcher) return;
    
    LauncherItem *item = launcher_get_item_at(launcher, event->x, event->y);
    if (item) {
        // Select and potentially activate item
        launcher->selected_item = item - launcher->items;
        
        for (int i = 0; i < launcher->num_items; i++) {
            launcher->items[i].selected = (i == launcher->selected_item);
        }
        
        launcher_render(launcher);
        
        if (event->button == Button1) {
            // Left click - activate
            if (item->type == LAUNCHER_ITEM_CATEGORY) {
                launcher_show_category(launcher, item->category);
            } else {
                launcher_launch_app(launcher, item->app);
            }
        }
    }
}

static void handle_motion_notify(Launcher *launcher, XMotionEvent *event) {
    if (!launcher) return;
    
    LauncherItem *item = launcher_get_item_at(launcher, event->x, event->y);
    if (item) {
        int new_selected = item - launcher->items;
        if (new_selected != launcher->selected_item) {
            launcher->selected_item = new_selected;
            
            for (int i = 0; i < launcher->num_items; i++) {
                launcher->items[i].selected = (i == launcher->selected_item);
            }
            
            launcher_render(launcher);
        }
    }
}

static void start_animation(Launcher *launcher) {
    if (!launcher) return;
    
    launcher->animating = true;
    launcher->animation_start = time(NULL) * 1000; // Current time in ms
    launcher->animation_duration = ANIMATION_DURATION;
    launcher->animation_progress = 0.0f;
}

static void update_animation(Launcher *launcher) {
    if (!launcher || !launcher->animating) return;
    
    int current_time = time(NULL) * 1000;
    int elapsed = current_time - launcher->animation_start;
    
    if (elapsed >= launcher->animation_duration) {
        launcher->animating = false;
        launcher->animation_progress = 1.0f;
    } else {
        launcher->animation_progress = (float)elapsed / launcher->animation_duration;
    }
    
    // TODO: Apply animation effects
    launcher_render(launcher);
}
