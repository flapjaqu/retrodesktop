#ifndef RETROWAVE_TILING_H
#define RETROWAVE_TILING_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Tiling layout types
typedef enum {
    LAYOUT_FLOATING,
    LAYOUT_GRID,
    LAYOUT_MASTER_STACK,
    LAYOUT_VERTICAL_SPLIT,
    LAYOUT_HORIZONTAL_SPLIT,
    LAYOUT_SPIRAL
} TilingLayout;

// Window area for tiling
typedef struct {
    int x, y;
    int width, height;
} WindowArea;

// Tiled window info
typedef struct {
    Window window;
    WindowArea area;
    bool is_master;
    int index;
} TiledWindow;

// Tiling manager
typedef struct {
    Display *display;
    Window root;
    int screen_width, screen_height;
    
    // Current layout
    TilingLayout current_layout;
    
    // Tiled windows
    TiledWindow *windows;
    int max_windows;
    int num_windows;
    
    // Master window count (for master-stack layout)
    int master_count;
    
    // Gap settings
    int gap_size;
    int border_size;
    
    // Screen areas (exclude panels, trays, etc.)
    WindowArea usable_area;
    
} TilingManager;

// Initialize tiling manager
bool tiling_init(TilingManager *tiling, Display *display, Window root, int screen_width, int screen_height);

// Cleanup tiling manager
void tiling_cleanup(TilingManager *tiling);

// Add window to tiling
bool tiling_add_window(TilingManager *tiling, Window window);

// Remove window from tiling
void tiling_remove_window(TilingManager *tiling, Window window);

// Update tiling layout
void tiling_update_layout(TilingManager *tiling);

// Set tiling layout
void tiling_set_layout(TilingManager *tiling, TilingLayout layout);

// Cycle through layouts
void tiling_cycle_layout(TilingManager *tiling);

// Focus next/previous window
void tiling_focus_next(TilingManager *tiling);
void tiling_focus_prev(TilingManager *tiling);

// Swap windows
void tiling_swap_with_master(TilingManager *tiling, Window window);
void tiling_swap_windows(TilingManager *tiling, Window win1, Window win2);

// Increase/decrease master count
void tiling_inc_master(TilingManager *tiling);
void tiling_dec_master(TilingManager *tiling);

// Window snapping
void tiling_snap_left(TilingManager *tiling, Window window);
void tiling_snap_right(TilingManager *tiling, Window window);
void tiling_snap_top(TilingManager *tiling, Window window);
void tiling_snap_bottom(TilingManager *tiling, Window window);

// Check if window is tiled
bool tiling_is_tiled(TilingManager *tiling, Window window);

// Get window area
WindowArea tiling_get_window_area(TilingManager *tiling, Window window);

// Set usable area (exclude panels, etc.)
void tiling_set_usable_area(TilingManager *tiling, int x, int y, int width, int height);

#endif // RETROWAVE_TILING_H
