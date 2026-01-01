#ifndef RETROWAVE_RESIZE_H
#define RETROWAVE_RESIZE_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Resize directions
typedef enum {
    RESIZE_NONE = 0,
    RESIZE_TOP = 1,
    RESIZE_RIGHT = 2,
    RESIZE_BOTTOM = 4,
    RESIZE_LEFT = 8,
    RESIZE_TOP_LEFT = RESIZE_TOP | RESIZE_LEFT,
    RESIZE_TOP_RIGHT = RESIZE_TOP | RESIZE_RIGHT,
    RESIZE_BOTTOM_LEFT = RESIZE_BOTTOM | RESIZE_LEFT,
    RESIZE_BOTTOM_RIGHT = RESIZE_BOTTOM | RESIZE_RIGHT
} ResizeDirection;

// Resize context
typedef struct {
    Window window;
    ResizeDirection direction;
    int start_x, start_y;
    int start_width, start_height;
    bool active;
} ResizeContext;

// Initialize resize context
void resize_init(ResizeContext *ctx);

// Start resizing a window
bool resize_start(ResizeContext *ctx, Display *dpy, Window win, int x, int y, ResizeDirection dir);

// Handle resize motion
void resize_motion(ResizeContext *ctx, Display *dpy, int x, int y);

// End resizing
void resize_end(ResizeContext *ctx, Display *dpy);

// Get resize direction based on cursor position
ResizeDirection resize_get_direction(Window win, int x, int y, int width, int height, int border_width);

// Update cursor based on resize direction
void resize_update_cursor(Display *dpy, Window win, ResizeDirection dir);

#endif // RETROWAVE_RESIZE_H
