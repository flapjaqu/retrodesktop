// Win3.1 Theme - Authentic Windows 3.1 styling with modern features
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Title bar gradient colors (active)
#define WIN31_TITLE_ACTIVE_START   0x000080
#define WIN31_TITLE_ACTIVE_END     0x1084D0

// Title bar gradient colors (inactive)
#define WIN31_TITLE_INACTIVE_START 0x808080
#define WIN31_TITLE_INACTIVE_END   0xC0C0C0

// Button colors
#define WIN31_BUTTON_FACE    0xC0C0C0
#define WIN31_BUTTON_LIGHT   0xFFFFFF
#define WIN31_BUTTON_SHADOW  0x808080
#define WIN31_BUTTON_DARK    0x000000

// Window state tracking
typedef struct {
    Window window;
    WindowStateMode current_mode;
    
    // Original geometry (when window first opened)
    int orig_x, orig_y;
    unsigned int orig_width, orig_height;
    
    // Custom geometry (user-defined size)
    int custom_x, custom_y;
    unsigned int custom_width, custom_height;
    bool has_custom_size;
    
    // Animation state
    bool animating;
    double anim_progress;
    int anim_start_x, anim_start_y;
    unsigned int anim_start_w, anim_start_h;
    int anim_end_x, anim_end_y;
    unsigned int anim_end_w, anim_end_h;
} Win31WindowState;

#define MAX_TRACKED_WINDOWS 256
static Win31WindowState tracked_windows[MAX_TRACKED_WINDOWS];
static int num_tracked_windows = 0;

// Win3.1 Theme definition
Theme win31_theme = {
    .name = "Windows 3.1",
    .colors = {
        .titlebar_active = WIN31_NAVY_BLUE,
        .titlebar_inactive = WIN31_DARK_GRAY,
        .border = WIN31_BLACK,
        .text = WIN31_WHITE,
        .button_normal = WIN31_BUTTON_FACE,
        .button_hover = WIN31_LIGHT_GRAY,
        .button_close_hover = 0xC08080,
        .background = WIN31_DESKTOP_TEAL
    },
    .fonts = {
        .title_font = "System",
        .title_font_size = 12,
        .button_font = "System",
        .button_font_size = 10
    },
    .dimensions = {
        .titlebar_height = 20,
        .border_width = 3,
        .button_size = 16,
        .button_padding = 2,
        .corner_radius = 0  // Win3.1 has no rounded corners
    },
    .rounded_corners = false,
    .shadows = false,
    .gradients = true
};

// Find or create window state
static Win31WindowState* get_window_state(Window win) {
    for (int i = 0; i < num_tracked_windows; i++) {
        if (tracked_windows[i].window == win) {
            return &tracked_windows[i];
        }
    }
    
    if (num_tracked_windows < MAX_TRACKED_WINDOWS) {
        Win31WindowState* state = &tracked_windows[num_tracked_windows++];
        memset(state, 0, sizeof(Win31WindowState));
        state->window = win;
        state->current_mode = WINDOW_STATE_ORIGINAL;
        state->has_custom_size = false;
        return state;
    }
    
    return NULL;
}

// Remove window state
void win31_remove_window_state(Window win) {
    for (int i = 0; i < num_tracked_windows; i++) {
        if (tracked_windows[i].window == win) {
            memmove(&tracked_windows[i], &tracked_windows[i + 1], 
                    (num_tracked_windows - i - 1) * sizeof(Win31WindowState));
            num_tracked_windows--;
            break;
        }
    }
}

// Draw Win3.1 style 3D bevel
void win31_draw_bevel(Display *dpy, Window win, GC gc, 
                      int x, int y, int width, int height, 
                      bool raised, int thickness) {
    unsigned long light = raised ? WIN31_BUTTON_LIGHT : WIN31_BUTTON_SHADOW;
    unsigned long dark = raised ? WIN31_BUTTON_SHADOW : WIN31_BUTTON_LIGHT;
    unsigned long darker = raised ? WIN31_BUTTON_DARK : WIN31_BUTTON_LIGHT;
    
    for (int i = 0; i < thickness; i++) {
        // Top edge (light)
        XSetForeground(dpy, gc, light);
        XDrawLine(dpy, win, gc, x + i, y + i, x + width - 1 - i, y + i);
        
        // Left edge (light)
        XDrawLine(dpy, win, gc, x + i, y + i, x + i, y + height - 1 - i);
        
        // Bottom edge (dark)
        XSetForeground(dpy, gc, (i == thickness - 1) ? darker : dark);
        XDrawLine(dpy, win, gc, x + i, y + height - 1 - i, x + width - 1 - i, y + height - 1 - i);
        
        // Right edge (dark)
        XDrawLine(dpy, win, gc, x + width - 1 - i, y + i, x + width - 1 - i, y + height - 1 - i);
    }
}

// Draw Win3.1 style button
void win31_draw_button(Display *dpy, Window win, GC gc,
                       int x, int y, int size, 
                       Win31ButtonType type, bool pressed, bool hovered) {
    // Button face
    XSetForeground(dpy, gc, hovered ? WIN31_LIGHT_GRAY : WIN31_BUTTON_FACE);
    XFillRectangle(dpy, win, gc, x, y, size, size);
    
    // 3D bevel
    win31_draw_bevel(dpy, win, gc, x, y, size, size, !pressed, 2);
    
    // Draw button icon
    XSetForeground(dpy, gc, WIN31_BLACK);
    int cx = x + size / 2;
    int cy = y + size / 2;
    int offset = pressed ? 1 : 0;
    
    switch (type) {
        case WIN31_BTN_MINIMIZE:
            // Down arrow / underscore
            XDrawLine(dpy, win, gc, cx - 4 + offset, cy + 2 + offset, 
                     cx + 4 + offset, cy + 2 + offset);
            break;
            
        case WIN31_BTN_MAXIMIZE:
            // Up arrow / box
            XDrawRectangle(dpy, win, gc, cx - 4 + offset, cy - 4 + offset, 8, 8);
            XDrawLine(dpy, win, gc, cx - 4 + offset, cy - 3 + offset, 
                     cx + 4 + offset, cy - 3 + offset);
            break;
            
        case WIN31_BTN_RESTORE:
            // Overlapping boxes
            XDrawRectangle(dpy, win, gc, cx - 2 + offset, cy - 4 + offset, 6, 6);
            XDrawRectangle(dpy, win, gc, cx - 5 + offset, cy - 1 + offset, 6, 6);
            XSetForeground(dpy, gc, WIN31_BUTTON_FACE);
            XFillRectangle(dpy, win, gc, cx - 4 + offset, cy + offset, 5, 5);
            XSetForeground(dpy, gc, WIN31_BLACK);
            XDrawRectangle(dpy, win, gc, cx - 5 + offset, cy - 1 + offset, 6, 6);
            break;
            
        case WIN31_BTN_CLOSE:
            // X mark
            XDrawLine(dpy, win, gc, cx - 3 + offset, cy - 3 + offset, 
                     cx + 3 + offset, cy + 3 + offset);
            XDrawLine(dpy, win, gc, cx + 3 + offset, cy - 3 + offset, 
                     cx - 3 + offset, cy + 3 + offset);
            // Make X thicker
            XDrawLine(dpy, win, gc, cx - 3 + offset, cy - 2 + offset, 
                     cx + 2 + offset, cy + 3 + offset);
            XDrawLine(dpy, win, gc, cx + 3 + offset, cy - 2 + offset, 
                     cx - 2 + offset, cy + 3 + offset);
            break;
            
        case WIN31_BTN_HELP:
            // Question mark
            XDrawArc(dpy, win, gc, cx - 3 + offset, cy - 5 + offset, 6, 6, 0, 360 * 64);
            XDrawLine(dpy, win, gc, cx + offset, cy + offset, cx + offset, cy + 2 + offset);
            XFillRectangle(dpy, win, gc, cx - 1 + offset, cy + 4 + offset, 2, 2);
            break;
    }
}

// Draw Win3.1 title bar with gradient
void win31_draw_titlebar(Display *dpy, Window win, GC gc,
                         int x, int y, int width, int height,
                         const char *title, bool active) {
    // Draw gradient background
    unsigned long start_color = active ? WIN31_TITLE_ACTIVE_START : WIN31_TITLE_INACTIVE_START;
    unsigned long end_color = active ? WIN31_TITLE_ACTIVE_END : WIN31_TITLE_INACTIVE_END;
    
    // Simple gradient simulation (horizontal bands)
    for (int i = 0; i < width; i++) {
        float t = (float)i / (float)width;
        
        // Interpolate colors
        int r1 = (start_color >> 16) & 0xFF;
        int g1 = (start_color >> 8) & 0xFF;
        int b1 = start_color & 0xFF;
        int r2 = (end_color >> 16) & 0xFF;
        int g2 = (end_color >> 8) & 0xFF;
        int b2 = end_color & 0xFF;
        
        int r = r1 + (int)((r2 - r1) * t);
        int g = g1 + (int)((g2 - g1) * t);
        int b = b1 + (int)((b2 - b1) * t);
        
        unsigned long color = (r << 16) | (g << 8) | b;
        XSetForeground(dpy, gc, color);
        XDrawLine(dpy, win, gc, x + i, y, x + i, y + height - 1);
    }
    
    // Draw title text
    if (title) {
        XSetForeground(dpy, gc, WIN31_WHITE);
        
        // Load Win3.1 style font
        XFontStruct *font = XLoadQueryFont(dpy, "-*-helvetica-bold-r-*-*-12-*-*-*-*-*-*-*");
        if (!font) {
            font = XLoadQueryFont(dpy, "fixed");
        }
        
        if (font) {
            XSetFont(dpy, gc, font->fid);
            int text_width = XTextWidth(font, title, strlen(title));
            int text_x = x + (width - text_width) / 2;
            int text_y = y + height / 2 + font->ascent / 2 - 1;
            
            // Draw shadow for depth
            XSetForeground(dpy, gc, WIN31_BLACK);
            XDrawString(dpy, win, gc, text_x + 1, text_y + 1, title, strlen(title));
            
            // Draw main text
            XSetForeground(dpy, gc, WIN31_WHITE);
            XDrawString(dpy, win, gc, text_x, text_y, title, strlen(title));
            
            XFreeFont(dpy, font);
        }
    }
}

// Draw complete Win3.1 window frame
void win31_draw_window_frame(Display *dpy, Window frame, Window client,
                             const char *title, bool active,
                             int width, int height) {
    GC gc = XCreateGC(dpy, frame, 0, NULL);
    
    int titlebar_height = win31_theme.dimensions.titlebar_height;
    int border_width = win31_theme.dimensions.border_width;
    int button_size = win31_theme.dimensions.button_size;
    int button_padding = win31_theme.dimensions.button_padding;
    
    // Fill background
    XSetForeground(dpy, gc, WIN31_BUTTON_FACE);
    XFillRectangle(dpy, frame, gc, 0, 0, width, height);
    
    // Outer bevel (raised)
    win31_draw_bevel(dpy, frame, gc, 0, 0, width, height, true, 2);
    
    // Title bar area
    int title_x = border_width;
    int title_y = border_width;
    int title_width = width - border_width * 2;
    int title_height = titlebar_height;
    
    // Draw title bar
    win31_draw_titlebar(dpy, frame, gc, title_x, title_y, 
                        title_width, title_height, title, active);
    
    // System menu button (left)
    win31_draw_button(dpy, frame, gc, 
                      title_x + button_padding, 
                      title_y + (title_height - button_size) / 2,
                      button_size, WIN31_BTN_CLOSE, false, false);
    
    // Window control buttons (right)
    int btn_x = title_x + title_width - button_padding - button_size;
    
    // Close/Maximize button
    win31_draw_button(dpy, frame, gc, btn_x,
                      title_y + (title_height - button_size) / 2,
                      button_size, WIN31_BTN_MAXIMIZE, false, false);
    
    btn_x -= button_size + button_padding;
    
    // Minimize button
    win31_draw_button(dpy, frame, gc, btn_x,
                      title_y + (title_height - button_size) / 2,
                      button_size, WIN31_BTN_MINIMIZE, false, false);
    
    // Inner border around client area
    int client_x = border_width;
    int client_y = border_width + titlebar_height;
    int client_width = width - border_width * 2;
    int client_height = height - border_width - titlebar_height - border_width;
    
    // Sunken bevel for client area
    win31_draw_bevel(dpy, frame, gc, client_x - 2, client_y - 2, 
                     client_width + 4, client_height + 4, false, 2);
    
    XFreeGC(dpy, gc);
}

// Initialize window state when first mapped
void win31_init_window_state(Display *dpy, Window win) {
    Win31WindowState *state = get_window_state(win);
    if (!state) return;
    
    XWindowAttributes attr;
    if (XGetWindowAttributes(dpy, win, &attr)) {
        state->orig_x = attr.x;
        state->orig_y = attr.y;
        state->orig_width = attr.width;
        state->orig_height = attr.height;
        state->current_mode = WINDOW_STATE_ORIGINAL;
        state->has_custom_size = false;
    }
}

// Save custom size when user resizes
void win31_save_custom_size(Display *dpy, Window win) {
    Win31WindowState *state = get_window_state(win);
    if (!state) return;
    
    XWindowAttributes attr;
    if (XGetWindowAttributes(dpy, win, &attr)) {
        state->custom_x = attr.x;
        state->custom_y = attr.y;
        state->custom_width = attr.width;
        state->custom_height = attr.height;
        state->has_custom_size = true;
        state->current_mode = WINDOW_STATE_CUSTOM;
    }
}

// Cycle through window states on double-click
WindowStateMode win31_cycle_window_state(Display *dpy, Window win, int screen_width, int screen_height) {
    Win31WindowState *state = get_window_state(win);
    if (!state) return WINDOW_STATE_ORIGINAL;
    
    // Get current geometry before changing
    XWindowAttributes attr;
    XGetWindowAttributes(dpy, win, &attr);
    
    WindowStateMode new_mode;
    int new_x, new_y;
    unsigned int new_width, new_height;
    
    // Cycle: Original -> Custom (if exists) -> Maximized -> Original
    switch (state->current_mode) {
        case WINDOW_STATE_ORIGINAL:
            if (state->has_custom_size) {
                new_mode = WINDOW_STATE_CUSTOM;
                new_x = state->custom_x;
                new_y = state->custom_y;
                new_width = state->custom_width;
                new_height = state->custom_height;
            } else {
                new_mode = WINDOW_STATE_MAXIMIZED;
                new_x = 0;
                new_y = 0;
                new_width = screen_width;
                new_height = screen_height;
            }
            break;
            
        case WINDOW_STATE_CUSTOM:
            new_mode = WINDOW_STATE_MAXIMIZED;
            new_x = 0;
            new_y = 0;
            new_width = screen_width;
            new_height = screen_height;
            break;
            
        case WINDOW_STATE_MAXIMIZED:
        default:
            new_mode = WINDOW_STATE_ORIGINAL;
            new_x = state->orig_x;
            new_y = state->orig_y;
            new_width = state->orig_width;
            new_height = state->orig_height;
            break;
    }
    
    // Set up animation
    state->animating = true;
    state->anim_progress = 0.0;
    state->anim_start_x = attr.x;
    state->anim_start_y = attr.y;
    state->anim_start_w = attr.width;
    state->anim_start_h = attr.height;
    state->anim_end_x = new_x;
    state->anim_end_y = new_y;
    state->anim_end_w = new_width;
    state->anim_end_h = new_height;
    
    state->current_mode = new_mode;
    return new_mode;
}

// Smooth easing function for animations
static double ease_out_cubic(double t) {
    return 1.0 - pow(1.0 - t, 3);
}

// Update window animation
bool win31_update_animation(Display *dpy, Window win, double delta_time) {
    Win31WindowState *state = get_window_state(win);
    if (!state || !state->animating) return false;
    
    // Animation duration in seconds
    const double ANIM_DURATION = 0.25;
    
    state->anim_progress += delta_time / ANIM_DURATION;
    
    if (state->anim_progress >= 1.0) {
        state->anim_progress = 1.0;
        state->animating = false;
    }
    
    double t = ease_out_cubic(state->anim_progress);
    
    // Interpolate position and size
    int x = state->anim_start_x + (int)((state->anim_end_x - state->anim_start_x) * t);
    int y = state->anim_start_y + (int)((state->anim_end_y - state->anim_start_y) * t);
    unsigned int w = state->anim_start_w + (unsigned int)((state->anim_end_w - state->anim_start_w) * t);
    unsigned int h = state->anim_start_h + (unsigned int)((state->anim_end_h - state->anim_start_h) * t);
    
    // Apply new geometry
    XMoveResizeWindow(dpy, win, x, y, w, h);
    
    return state->animating;
}

// Get current window state mode
WindowStateMode win31_get_window_state(Window win) {
    Win31WindowState *state = get_window_state(win);
    return state ? state->current_mode : WINDOW_STATE_ORIGINAL;
}

// Check if window is animating
bool win31_is_animating(Window win) {
    Win31WindowState *state = get_window_state(win);
    return state ? state->animating : false;
}

// Initialize Win3.1 theme system
void win31_theme_init(void) {
    // Set as current theme (inline since we're standalone)
    num_tracked_windows = 0;
    printf("Windows 3.1 theme initialized\n");
}

// Cleanup Win3.1 theme system
void win31_theme_cleanup(void) {
    num_tracked_windows = 0;
}
