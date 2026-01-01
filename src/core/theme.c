#include "retrowave/theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xutil.h>

// Global current theme
static Theme *current_theme = NULL;

// Retro theme - dark with neon accents
Theme retro_theme = {
    .name = "Retro",
    .colors = {
        [0] = 0x2D2D2D, // titlebar_active
        [1] = 0x4A4A4A, // titlebar_inactive
        [2] = 0x1A1A1A, // border
        [3] = 0xFFFFFF, // text
        [4] = 0x3A3A3A, // button_normal
        [5] = 0x4A4A4A, // button_hover
        [6] = 0xCC3333, // button_close_hover
        [7] = 0x1A1A1A  // background
    },
    .color_names = {
        [0] = "titlebar_active",
        [1] = "titlebar_inactive", 
        [2] = "border",
        [3] = "text",
        [4] = "button_normal",
        [5] = "button_hover",
        [6] = "button_close_hover",
        [7] = "background"
    },
    .num_colors = 8
};

// Neon theme - bright colors with gradients
Theme neon_theme = {
    .name = "Neon",
    .colors = {
        [0] = 0xFF00FF, // titlebar_active
        [1] = 0x800080, // titlebar_inactive
        [2] = 0x00FFFF, // border
        [3] = 0xFFFFFF, // text
        [4] = 0xFF0080, // button_normal
        [5] = 0xFF80FF, // button_hover
        [6] = 0xFF0000, // button_close_hover
        [7] = 0x000000  // background
    },
    .color_names = {
        [0] = "titlebar_active",
        [1] = "titlebar_inactive",
        [2] = "border", 
        [3] = "text",
        [4] = "button_normal",
        [5] = "button_hover",
        [6] = "button_close_hover",
        [7] = "background"
    },
    .num_colors = 8
};

// Minimal theme - clean and simple
Theme minimal_theme = {
    .name = "Minimal",
    .colors = {
        [0] = 0xF0F0F0, // titlebar_active
        [1] = 0xE0E0E0, // titlebar_inactive
        [2] = 0xD0D0D0, // border
        [3] = 0x333333, // text
        [4] = 0xE0E0E0, // button_normal
        [5] = 0xD0D0D0, // button_hover
        [6] = 0xFF6B6B, // button_close_hover
        [7] = 0xFFFFFF  // background
    },
    .color_names = {
        [0] = "titlebar_active",
        [1] = "titlebar_inactive",
        [2] = "border",
        [3] = "text", 
        [4] = "button_normal",
        [5] = "button_hover",
        [6] = "button_close_hover",
        [7] = "background"
    },
    .num_colors = 8
};

// Classic theme - traditional desktop look
Theme classic_theme = {
    .name = "Classic",
    .colors = {
        [0] = 0x000080, // titlebar_active
        [1] = 0x808080, // titlebar_inactive
        [2] = 0x000000, // border
        [3] = 0xFFFFFF, // text
        [4] = 0xC0C0C0, // button_normal
        [5] = 0xE0E0E0, // button_hover
        [6] = 0xFF0000, // button_close_hover
        [7] = 0x800080  // background
    },
    .color_names = {
        [0] = "titlebar_active",
        [1] = "titlebar_inactive",
        [2] = "border",
        [3] = "text",
        [4] = "button_normal", 
        [5] = "button_hover",
        [6] = "button_close_hover",
        [7] = "background"
    },
    .num_colors = 8
};

// Initialize default theme
void theme_init_defaults(void) {
    if (!current_theme) {
        current_theme = &retro_theme;
    }
}

// Get current theme
Theme* theme_get_current(void) {
    if (!current_theme) {
        theme_init_defaults();
    }
    return current_theme;
}

// Set current theme
void theme_set_current(Theme *theme) {
    if (theme) {
        current_theme = theme;
        printf("Theme changed to: %s\n", theme->name);
    }
}

// Get color from name
unsigned long theme_get_color(Display *dpy, const char *color_name) {
    if (!dpy || !color_name) return 0;
    
    XColor color;
    Colormap colormap = DefaultColormap(dpy, DefaultScreen(dpy));
    
    if (XParseColor(dpy, colormap, color_name, &color)) {
        XAllocColor(dpy, colormap, &color);
        return color.pixel;
    }
    
    return 0;
}

// Apply theme colors to display
void theme_apply_colors(Display *dpy, Theme *theme) {
    if (!dpy || !theme) return;
    
    // Colors are already stored as pixel values
    // This function could be used to update system colors if needed
}

// Draw titlebar with theme
void theme_draw_titlebar(Display *dpy, Window win, Theme *theme, const char *title, bool focused) {
    if (!dpy || !win || !theme) return;
    
    GC gc = XCreateGC(dpy, win, 0, NULL);
    
    // Get window dimensions
    XWindowAttributes attrs;
    XGetWindowAttributes(dpy, win, &attrs);
    
    // Draw titlebar background
    unsigned long bg_color = focused ? theme->colors[0] : theme->colors[1]; // titlebar_active : titlebar_inactive
    XSetForeground(dpy, gc, bg_color);
    XFillRectangle(dpy, win, gc, 0, 0, attrs.width, 24); // fixed titlebar height
    
    // Draw border
    XSetForeground(dpy, gc, theme->colors[2]); // border
    XDrawRectangle(dpy, win, gc, 0, 0, attrs.width, 24); // fixed titlebar height
    
    // Draw title text
    if (title) {
        XSetForeground(dpy, gc, theme->colors[3]); // text
        int text_x = 16 + 4 * 2; // button_size + button_padding * 2
        int text_y = 24 / 2 + 12 / 2; // titlebar_height/2 + font_size/2
        XDrawString(dpy, win, gc, text_x, text_y, title, strlen(title));
    }
    
    XFreeGC(dpy, gc);
}

// Draw window button with theme
void theme_draw_button(Display *dpy, Window win, Theme *theme, int button_type, bool hovered) {
    if (!dpy || !win || !theme) return;
    
    GC gc = XCreateGC(dpy, win, 0, NULL);
    
    // Get window dimensions
    XWindowAttributes attrs;
    XGetWindowAttributes(dpy, win, &attrs);
    
    // Draw button background
    unsigned long button_color = theme->colors[4]; // button_normal
    if (button_type == 0 && hovered) { // Close button
        button_color = theme->colors[6]; // button_close_hover
    } else if (hovered) {
        button_color = theme->colors[5]; // button_hover
    }
    
    XSetForeground(dpy, gc, button_color);
    XFillRectangle(dpy, win, gc, 0, 0, attrs.width, attrs.height);
    
    // Draw button icon based on type
    XSetForeground(dpy, gc, theme->colors[3]); // text
    int center_x = attrs.width / 2;
    int center_y = attrs.height / 2;
    int size = 16 / 3; // button_size / 3
    
    switch (button_type) {
        case 0: // Close button - X
            XDrawLine(dpy, win, gc, center_x - size, center_y - size, center_x + size, center_y + size);
            XDrawLine(dpy, win, gc, center_x - size, center_y + size, center_x + size, center_y - size);
            break;
            
        case 1: // Maximize button - square
            XDrawRectangle(dpy, win, gc, center_x - size/2, center_y - size/2, size, size);
            break;
            
        case 2: // Minimize button - line
            XDrawLine(dpy, win, gc, center_x - size, center_y, center_x + size, center_y);
            break;
    }
    
    XFreeGC(dpy, gc);
}

// Draw window border with theme
void theme_draw_border(Display *dpy, Window win, Theme *theme, bool focused) {
    if (!dpy || !win || !theme) return;
    
    GC gc = XCreateGC(dpy, win, 0, NULL);
    
    // Get window dimensions
    XWindowAttributes attrs;
    XGetWindowAttributes(dpy, win, &attrs);
    
    // Draw border
    XSetForeground(dpy, gc, theme->colors[2]); // border
    XDrawRectangle(dpy, win, gc, 0, 0, attrs.width, attrs.height);
    
    // Draw inner border for focused windows
    if (focused && 2 > 1) { // fixed border_width
        XDrawRectangle(dpy, win, gc, 1, 1, attrs.width - 2, attrs.height - 2);
    }
    
    XFreeGC(dpy, gc);
}
