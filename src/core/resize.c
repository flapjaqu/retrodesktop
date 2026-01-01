#include "retrowave/resize.h"
#include <X11/cursorfont.h>
#include <stdio.h>

// Resize handle size
#define RESIZE_HANDLE_SIZE 8

// Initialize resize context
void resize_init(ResizeContext *ctx) {
    if (!ctx) return;
    
    ctx->window = None;
    ctx->direction = RESIZE_NONE;
    ctx->start_x = 0;
    ctx->start_y = 0;
    ctx->start_width = 0;
    ctx->start_height = 0;
    ctx->active = false;
}

// Start resizing a window
bool resize_start(ResizeContext *ctx, Display *dpy, Window win, int x, int y, ResizeDirection dir) {
    if (!ctx || !dpy || win == None || dir == RESIZE_NONE) return false;
    
    // Get window attributes
    XWindowAttributes wa;
    if (!XGetWindowAttributes(dpy, win, &wa)) return false;
    
    ctx->window = win;
    ctx->direction = dir;
    ctx->start_x = x;
    ctx->start_y = y;
    ctx->start_width = wa.width;
    ctx->start_height = wa.height;
    ctx->active = true;
    
    // Grab the pointer for resizing
    unsigned int mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
    if (XGrabPointer(dpy, win, False, mask, GrabModeAsync, GrabModeAsync, None, None, CurrentTime) != GrabSuccess) {
        ctx->active = false;
        return false;
    }
    
    return true;
}

// Handle resize motion
void resize_motion(ResizeContext *ctx, Display *dpy, int x, int y) {
    if (!ctx || !dpy || !ctx->active) return;
    
    int dx = x - ctx->start_x;
    int dy = y - ctx->start_y;
    
    int new_width = ctx->start_width;
    int new_height = ctx->start_height;
    int new_x = 0;
    int new_y = 0;
    
    // Calculate new dimensions based on resize direction
    if (ctx->direction & RESIZE_RIGHT) {
        new_width = ctx->start_width + dx;
    }
    if (ctx->direction & RESIZE_LEFT) {
        new_width = ctx->start_width - dx;
        new_x = ctx->start_x + dx;
    }
    if (ctx->direction & RESIZE_BOTTOM) {
        new_height = ctx->start_height + dy;
    }
    if (ctx->direction & RESIZE_TOP) {
        new_height = ctx->start_height - dy;
        new_y = ctx->start_y + dy;
    }
    
    // Minimum size constraints
    if (new_width < 100) new_width = 100;
    if (new_height < 50) new_height = 50;
    
    // Resize the window
    if (ctx->direction & (RESIZE_LEFT | RESIZE_TOP)) {
        XMoveResizeWindow(dpy, ctx->window, new_x, new_y, new_width, new_height);
    } else {
        XResizeWindow(dpy, ctx->window, new_width, new_height);
    }
}

// End resizing
void resize_end(ResizeContext *ctx, Display *dpy) {
    if (!ctx || !dpy) return;
    
    if (ctx->active) {
        XUngrabPointer(dpy, CurrentTime);
        ctx->active = false;
    }
    
    ctx->window = None;
    ctx->direction = RESIZE_NONE;
}

// Get resize direction based on cursor position
ResizeDirection resize_get_direction(Window win, int x, int y, int width, int height, int border_width) {
    ResizeDirection dir = RESIZE_NONE;
    
    // Check if we're near the edges
    bool near_left = x <= RESIZE_HANDLE_SIZE;
    bool near_right = x >= width - RESIZE_HANDLE_SIZE;
    bool near_top = y <= RESIZE_HANDLE_SIZE;
    bool near_bottom = y >= height - RESIZE_HANDLE_SIZE;
    
    if (near_left) dir |= RESIZE_LEFT;
    if (near_right) dir |= RESIZE_RIGHT;
    if (near_top) dir |= RESIZE_TOP;
    if (near_bottom) dir |= RESIZE_BOTTOM;
    
    return dir;
}

// Update cursor based on resize direction
void resize_update_cursor(Display *dpy, Window win, ResizeDirection dir) {
    if (!dpy || win == None) return;
    
    unsigned int cursor_shape;
    
    switch (dir) {
        case RESIZE_LEFT:
        case RESIZE_RIGHT:
            cursor_shape = XC_sb_h_double_arrow;
            break;
            
        case RESIZE_TOP:
        case RESIZE_BOTTOM:
            cursor_shape = XC_sb_v_double_arrow;
            break;
            
        case RESIZE_TOP_LEFT:
        case RESIZE_BOTTOM_RIGHT:
            cursor_shape = XC_fleur;
            break;
            
        case RESIZE_TOP_RIGHT:
        case RESIZE_BOTTOM_LEFT:
            cursor_shape = XC_fleur;
            break;
            
        default:
            cursor_shape = XC_left_ptr;
            break;
    }
    
    Cursor cursor = XCreateFontCursor(dpy, cursor_shape);
    XDefineCursor(dpy, win, cursor);
    XFreeCursor(dpy, cursor);
}
