#include "retrowave/tiling.h"
#include "retrowave/wm.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <X11/Xatom.h>

// Helper function to calculate grid layout
static void calculate_grid_layout(TilingManager *tiling, WindowArea *areas, int count) {
    int cols = (int)ceil(sqrt(count));
    int rows = (count + cols - 1) / cols;
    
    int cell_width = (tiling->usable_area.width - (cols - 1) * tiling->gap_size) / cols;
    int cell_height = (tiling->usable_area.height - (rows - 1) * tiling->gap_size) / rows;
    
    for (int i = 0; i < count; i++) {
        int col = i % cols;
        int row = i / cols;
        
        areas[i].x = tiling->usable_area.x + col * (cell_width + tiling->gap_size);
        areas[i].y = tiling->usable_area.y + row * (cell_height + tiling->gap_size);
        areas[i].width = cell_width;
        areas[i].height = cell_height;
    }
}

// Helper function to calculate master-stack layout
static void calculate_master_stack_layout(TilingManager *tiling, WindowArea *areas, int count) {
    int master_count = (tiling->master_count > count) ? count : tiling->master_count;
    
    if (master_count == 0) master_count = 1;
    
    // Master area (left side)
    int master_width = tiling->usable_area.width * 0.6;
    int master_cell_height = (tiling->usable_area.height - (master_count - 1) * tiling->gap_size) / master_count;
    
    for (int i = 0; i < master_count; i++) {
        areas[i].x = tiling->usable_area.x;
        areas[i].y = tiling->usable_area.y + i * (master_cell_height + tiling->gap_size);
        areas[i].width = master_width - tiling->gap_size / 2;
        areas[i].height = master_cell_height;
    }
    
    // Stack area (right side)
    int stack_count = count - master_count;
    if (stack_count > 0) {
        int stack_x = tiling->usable_area.x + master_width + tiling->gap_size / 2;
        int stack_width = tiling->usable_area.width - master_width - tiling->gap_size / 2;
        int stack_cell_height = (tiling->usable_area.height - (stack_count - 1) * tiling->gap_size) / stack_count;
        
        for (int i = 0; i < stack_count; i++) {
            areas[master_count + i].x = stack_x;
            areas[master_count + i].y = tiling->usable_area.y + i * (stack_cell_height + tiling->gap_size);
            areas[master_count + i].width = stack_width;
            areas[master_count + i].height = stack_cell_height;
        }
    }
}

// Helper function to calculate vertical split layout
static void calculate_vertical_split_layout(TilingManager *tiling, WindowArea *areas, int count) {
    int cell_height = (tiling->usable_area.height - (count - 1) * tiling->gap_size) / count;
    
    for (int i = 0; i < count; i++) {
        areas[i].x = tiling->usable_area.x;
        areas[i].y = tiling->usable_area.y + i * (cell_height + tiling->gap_size);
        areas[i].width = tiling->usable_area.width;
        areas[i].height = cell_height;
    }
}

// Helper function to calculate horizontal split layout
static void calculate_horizontal_split_layout(TilingManager *tiling, WindowArea *areas, int count) {
    int cell_width = (tiling->usable_area.width - (count - 1) * tiling->gap_size) / count;
    
    for (int i = 0; i < count; i++) {
        areas[i].x = tiling->usable_area.x + i * (cell_width + tiling->gap_size);
        areas[i].y = tiling->usable_area.y;
        areas[i].width = cell_width;
        areas[i].height = tiling->usable_area.height;
    }
}

bool tiling_init(TilingManager *tiling, Display *display, Window root, int screen_width, int screen_height) {
    if (!tiling || !display) return false;
    
    tiling->display = display;
    tiling->root = root;
    tiling->screen_width = screen_width;
    tiling->screen_height = screen_height;
    
    tiling->current_layout = LAYOUT_FLOATING;
    tiling->master_count = 1;
    tiling->gap_size = 8;
    tiling->border_size = 2;
    
    tiling->windows = malloc(sizeof(TiledWindow) * 64);
    if (!tiling->windows) return false;
    
    tiling->max_windows = 64;
    tiling->num_windows = 0;
    
    // Initialize usable area to full screen
    tiling->usable_area.x = 0;
    tiling->usable_area.y = 0;
    tiling->usable_area.width = screen_width;
    tiling->usable_area.height = screen_height;
    
    return true;
}

void tiling_cleanup(TilingManager *tiling) {
    if (tiling && tiling->windows) {
        free(tiling->windows);
        tiling->windows = NULL;
    }
}

bool tiling_add_window(TilingManager *tiling, Window window) {
    if (!tiling || !window || tiling->num_windows >= tiling->max_windows) {
        return false;
    }
    
    // Check if window already exists
    for (int i = 0; i < tiling->num_windows; i++) {
        if (tiling->windows[i].window == window) {
            return false;
        }
    }
    
    // Add window
    tiling->windows[tiling->num_windows].window = window;
    tiling->windows[tiling->num_windows].is_master = (tiling->num_windows < tiling->master_count);
    tiling->windows[tiling->num_windows].index = tiling->num_windows;
    
    tiling->num_windows++;
    
    // Update layout if not floating
    if (tiling->current_layout != LAYOUT_FLOATING) {
        tiling_update_layout(tiling);
    }
    
    return true;
}

void tiling_remove_window(TilingManager *tiling, Window window) {
    if (!tiling || !window) return;
    
    for (int i = 0; i < tiling->num_windows; i++) {
        if (tiling->windows[i].window == window) {
            // Shift remaining windows
            for (int j = i; j < tiling->num_windows - 1; j++) {
                tiling->windows[j] = tiling->windows[j + 1];
                tiling->windows[j].index = j;
            }
            
            tiling->num_windows--;
            
            // Update layout if not floating
            if (tiling->current_layout != LAYOUT_FLOATING) {
                tiling_update_layout(tiling);
            }
            
            break;
        }
    }
}

void tiling_update_layout(TilingManager *tiling) {
    if (!tiling || tiling->num_windows == 0 || tiling->current_layout == LAYOUT_FLOATING) {
        return;
    }
    
    WindowArea *areas = malloc(sizeof(WindowArea) * tiling->num_windows);
    if (!areas) return;
    
    // Calculate areas based on layout
    switch (tiling->current_layout) {
        case LAYOUT_GRID:
            calculate_grid_layout(tiling, areas, tiling->num_windows);
            break;
        case LAYOUT_MASTER_STACK:
            calculate_master_stack_layout(tiling, areas, tiling->num_windows);
            break;
        case LAYOUT_VERTICAL_SPLIT:
            calculate_vertical_split_layout(tiling, areas, tiling->num_windows);
            break;
        case LAYOUT_HORIZONTAL_SPLIT:
            calculate_horizontal_split_layout(tiling, areas, tiling->num_windows);
            break;
        default:
            free(areas);
            return;
    }
    
    // Apply areas to windows
    for (int i = 0; i < tiling->num_windows; i++) {
        tiling->windows[i].area = areas[i];
        
        // Move and resize window
        XMoveResizeWindow(tiling->display, tiling->windows[i].window,
                         areas[i].x, areas[i].y, areas[i].width, areas[i].height);
    }
    
    free(areas);
}

void tiling_set_layout(TilingManager *tiling, TilingLayout layout) {
    if (!tiling) return;
    
    tiling->current_layout = layout;
    tiling_update_layout(tiling);
}

void tiling_cycle_layout(TilingManager *tiling) {
    if (!tiling) return;
    
    TilingLayout layouts[] = {
        LAYOUT_FLOATING,
        LAYOUT_GRID,
        LAYOUT_MASTER_STACK,
        LAYOUT_VERTICAL_SPLIT,
        LAYOUT_HORIZONTAL_SPLIT
    };
    
    int num_layouts = sizeof(layouts) / sizeof(layouts[0]);
    
    // Find current layout index
    int current_index = 0;
    for (int i = 0; i < num_layouts; i++) {
        if (layouts[i] == tiling->current_layout) {
            current_index = i;
            break;
        }
    }
    
    // Cycle to next layout
    int next_index = (current_index + 1) % num_layouts;
    tiling_set_layout(tiling, layouts[next_index]);
}

bool tiling_is_tiled(TilingManager *tiling, Window window) {
    if (!tiling || !window) return false;
    
    for (int i = 0; i < tiling->num_windows; i++) {
        if (tiling->windows[i].window == window) {
            return tiling->current_layout != LAYOUT_FLOATING;
        }
    }
    
    return false;
}

WindowArea tiling_get_window_area(TilingManager *tiling, Window window) {
    WindowArea empty_area = {0, 0, 0, 0};
    
    if (!tiling || !window) return empty_area;
    
    for (int i = 0; i < tiling->num_windows; i++) {
        if (tiling->windows[i].window == window) {
            return tiling->windows[i].area;
        }
    }
    
    return empty_area;
}

void tiling_set_usable_area(TilingManager *tiling, int x, int y, int width, int height) {
    if (!tiling) return;
    
    tiling->usable_area.x = x;
    tiling->usable_area.y = y;
    tiling->usable_area.width = width;
    tiling->usable_area.height = height;
    
    tiling_update_layout(tiling);
}

void tiling_snap_left(TilingManager *tiling, Window window) {
    if (!tiling || !window) return;
    
    int half_width = tiling->usable_area.width / 2;
    XMoveResizeWindow(tiling->display, window,
                     tiling->usable_area.x, tiling->usable_area.y,
                     half_width - tiling->gap_size, tiling->usable_area.height);
}

void tiling_snap_right(TilingManager *tiling, Window window) {
    if (!tiling || !window) return;
    
    int half_width = tiling->usable_area.width / 2;
    XMoveResizeWindow(tiling->display, window,
                     tiling->usable_area.x + half_width + tiling->gap_size, tiling->usable_area.y,
                     half_width - tiling->gap_size, tiling->usable_area.height);
}

void tiling_snap_top(TilingManager *tiling, Window window) {
    if (!tiling || !window) return;
    
    int half_height = tiling->usable_area.height / 2;
    XMoveResizeWindow(tiling->display, window,
                     tiling->usable_area.x, tiling->usable_area.y,
                     tiling->usable_area.width, half_height - tiling->gap_size);
}

void tiling_snap_bottom(TilingManager *tiling, Window window) {
    if (!tiling || !window) return;
    
    int half_height = tiling->usable_area.height / 2;
    XMoveResizeWindow(tiling->display, window,
                     tiling->usable_area.x, tiling->usable_area.y + half_height + tiling->gap_size,
                     tiling->usable_area.width, half_height - tiling->gap_size);
}

void tiling_inc_master(TilingManager *tiling) {
    if (!tiling) return;
    
    if (tiling->master_count < tiling->num_windows) {
        tiling->master_count++;
        if (tiling->current_layout == LAYOUT_MASTER_STACK) {
            tiling_update_layout(tiling);
        }
    }
}

void tiling_dec_master(TilingManager *tiling) {
    if (!tiling) return;
    
    if (tiling->master_count > 1) {
        tiling->master_count--;
        if (tiling->current_layout == LAYOUT_MASTER_STACK) {
            tiling_update_layout(tiling);
        }
    }
}
