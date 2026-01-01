/**
 * Application Launcher
 * 
 * Main launcher interface and data structures
 */

#ifndef RETROWAVE_LAUNCHER_H
#define RETROWAVE_LAUNCHER_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include "retrowave/desktop.h"

// Launcher configuration
typedef struct {
    int width;                   // Launcher window width
    int height;                  // Launcher window height
    int item_height;              // Height of each item
    int icon_size;               // Icon size
    int padding;                 // Padding around items
    int max_items;               // Maximum items to show
    bool show_categories;         // Show category sidebar
    bool show_search;             // Show search bar
    bool show_favorites;         // Show favorites section
    bool show_recent;             // Show recent applications
    bool enable_animations;       // Enable UI animations
    char font_name[64];          // Font name for text
    unsigned long bg_color;       // Background color
    unsigned long fg_color;       // Text color
    unsigned long sel_color;      // Selection color
    unsigned long cat_color;      // Category color
} LauncherConfig;

// Launcher view modes
typedef enum {
    LAUNCHER_VIEW_CATEGORIES,    // Show all categories
    LAUNCHER_VIEW_CATEGORY,      // Show specific category
    LAUNCHER_VIEW_SEARCH,        // Show search results
    LAUNCHER_VIEW_FAVORITES,     // Show favorites
    LAUNCHER_VIEW_RECENT         // Show recent apps
} LauncherViewMode;

// Launcher item types
typedef enum {
    LAUNCHER_ITEM_APP,           // Application
    LAUNCHER_ITEM_CATEGORY,      // Category
    LAUNCHER_ITEM_SEPARATOR,     // Separator
    LAUNCHER_ITEM_ACTION         // Action (e.g., run command)
} LauncherItemType;

// Launcher item
typedef struct {
    LauncherItemType type;
    DesktopEntry *app;           // Application data
    ApplicationCategory category;  // Category data
    char label[256];            // Display label
    char icon_path[256];        // Icon path
    int x, y;                  // Position
    int width, height;           // Dimensions
    bool selected;              // Selected state
    bool visible;               // Visible state
    void *data;                 // Additional data
} LauncherItem;

// Launcher state
typedef struct {
    Display *display;            // X11 display
    Window window;              // Launcher window
    int screen;                 // Screen number
    Window root;                // Root window
    
    // Configuration
    LauncherConfig config;        // Launcher configuration
    
    // State
    bool running;                // Is launcher running?
    bool visible;               // Is launcher visible?
    LauncherViewMode view_mode;   // Current view mode
    ApplicationCategory current_category; // Current category
    
    // Items
    LauncherItem *items;         // All items
    int num_items;              // Number of items
    int max_items;              // Maximum items
    int selected_item;           // Selected item index
    int scroll_offset;           // Scroll offset
    
    // Search
    char search_query[256];      // Current search query
    DesktopEntry *search_results[50]; // Search results
    int num_search_results;      // Number of search results
    
    // Database
    DesktopDatabase database;     // Application database
    
    // UI elements
    Window search_bar;           // Search input window
    Window category_list;        // Category list window
    Window app_list;            // Application list window
    
    // Fonts and graphics
    XFontStruct *font;           // Main font
    GC gc;                      // Graphics context
    Pixmap double_buffer;        // Double buffer for smooth rendering
    
    // Callbacks
    void (*on_app_launch)(DesktopEntry *app, void *userdata);
    void (*on_close)(void *userdata);
    void *userdata;              // User data for callbacks
    
    // Animation
    bool animating;              // Currently animating
    int animation_start;          // Animation start time
    int animation_duration;       // Animation duration
    float animation_progress;     // Animation progress (0.0-1.0)
} Launcher;

// Function declarations

/**
 * Initialize launcher
 */
bool launcher_init(Launcher *launcher, Display *display, int screen, Window root);

/**
 * Clean up launcher
 */
void launcher_cleanup(Launcher *launcher);

/**
 * Show launcher
 */
bool launcher_show(Launcher *launcher);

/**
 * Hide launcher
 */
void launcher_hide(Launcher *launcher);

/**
 * Toggle launcher visibility
 */
void launcher_toggle(Launcher *launcher);

/**
 * Handle X11 events for launcher
 */
void launcher_handle_event(Launcher *launcher, XEvent *event);

/**
 * Update launcher state
 */
void launcher_update(Launcher *launcher);

/**
 * Render launcher
 */
void launcher_render(Launcher *launcher);

/**
 * Set launcher configuration
 */
void launcher_set_config(Launcher *launcher, const LauncherConfig *config);

/**
 * Get default launcher configuration
 */
void launcher_get_default_config(LauncherConfig *config);

/**
 * Switch to view mode
 */
void launcher_set_view_mode(Launcher *launcher, LauncherViewMode mode);

/**
 * Switch to category view
 */
void launcher_show_category(Launcher *launcher, ApplicationCategory category);

/**
 * Perform search
 */
void launcher_search(Launcher *launcher, const char *query);

/**
 * Select next item
 */
void launcher_select_next(Launcher *launcher);

/**
 * Select previous item
 */
void launcher_select_previous(Launcher *launcher);

/**
 * Launch selected application
 */
bool launcher_launch_selected(Launcher *launcher);

/**
 * Launch specific application
 */
bool launcher_launch_app(Launcher *launcher, DesktopEntry *app);

/**
 * Add application to favorites
 */
void launcher_add_favorite(Launcher *launcher, DesktopEntry *app);

/**
 * Remove application from favorites
 */
void launcher_remove_favorite(Launcher *launcher, DesktopEntry *app);

/**
 * Is application in favorites?
 */
bool launcher_is_favorite(Launcher *launcher, DesktopEntry *app);

/**
 * Set callbacks
 */
void launcher_set_callbacks(Launcher *launcher,
                         void (*on_app_launch)(DesktopEntry *app, void *userdata),
                         void (*on_close)(void *userdata),
                         void *userdata);

/**
 * Get current selected item
 */
LauncherItem *launcher_get_selected_item(Launcher *launcher);

/**
 * Get item at position
 */
LauncherItem *launcher_get_item_at(Launcher *launcher, int x, int y);

/**
 * Refresh application database
 */
bool launcher_refresh_database(Launcher *launcher);

/**
 * Save launcher state
 */
bool launcher_save_state(Launcher *launcher);

/**
 * Load launcher state
 */
bool launcher_load_state(Launcher *launcher);

#endif // RETROWAVE_LAUNCHER_H
