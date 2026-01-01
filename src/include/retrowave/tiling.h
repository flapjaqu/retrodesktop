#ifndef RETROWAVE_TILING_H
#define RETROWAVE_TILING_H

#include <X11/Xlib.h>
#include <stdbool.h>

typedef enum {
    LAYOUT_FLOATING,
    LAYOUT_TILE,
    LAYOUT_GRID,
    LAYOUT_MASTER_STACK
} LayoutType;

typedef struct {
    Display *display;
    Window root;
    LayoutType current_layout;
    int usable_x, usable_y, usable_width, usable_height;
    Window *windows;
    int num_windows;
    int max_windows;
} TilingManager;

// Tiling functions
bool tiling_init(TilingManager *tiling, Display *display, Window root, int screen_width, int screen_height);
void tiling_cleanup(TilingManager *tiling);
void tiling_set_layout(TilingManager *tiling, LayoutType layout);
void tiling_set_usable_area(TilingManager *tiling, int x, int y, int width, int height);
void tiling_add_window(TilingManager *tiling, Window window);
void tiling_remove_window(TilingManager *tiling, Window window);
void tiling_arrange_windows(TilingManager *tiling);

#endif // RETROWAVE_TILING_H
