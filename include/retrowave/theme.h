#ifndef RETROWAVE_THEME_H
#define RETROWAVE_THEME_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Theme colors
typedef struct {
    unsigned long titlebar_active;
    unsigned long titlebar_inactive;
    unsigned long border;
    unsigned long text;
    unsigned long button_normal;
    unsigned long button_hover;
    unsigned long button_close_hover;
    unsigned long background;
} ThemeColors;

// Theme fonts
typedef struct {
    char *title_font;
    int title_font_size;
    char *button_font;
    int button_font_size;
} ThemeFonts;

// Theme dimensions
typedef struct {
    int titlebar_height;
    int border_width;
    int button_size;
    int button_padding;
    int corner_radius;
} ThemeDimensions;

// Complete theme
typedef struct {
    char *name;
    ThemeColors colors;
    ThemeFonts fonts;
    ThemeDimensions dimensions;
    bool rounded_corners;
    bool shadows;
    bool gradients;
} Theme;

// Predefined themes
extern Theme retro_theme;
extern Theme neon_theme;
extern Theme minimal_theme;
extern Theme classic_theme;

// Theme management
void theme_init_defaults(void);
Theme* theme_get_current(void);
void theme_set_current(Theme *theme);
Theme* theme_load_from_file(const char *filename);
bool theme_save_to_file(Theme *theme, const char *filename);

// Color utilities
unsigned long theme_get_color(Display *dpy, const char *color_name);
void theme_apply_colors(Display *dpy, Theme *theme);

// Drawing utilities
void theme_draw_titlebar(Display *dpy, Window win, Theme *theme, const char *title, bool focused);
void theme_draw_button(Display *dpy, Window win, Theme *theme, int button_type, bool hovered);
void theme_draw_border(Display *dpy, Window win, Theme *theme, bool focused);

#endif // RETROWAVE_THEME_H
