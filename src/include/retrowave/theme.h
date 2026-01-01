#ifndef RETROWAVE_THEME_H
#define RETROWAVE_THEME_H

#include <X11/Xlib.h>
#include <stdbool.h>

typedef struct {
    char *name;
    unsigned long colors[16];
    char *color_names[16];
    int num_colors;
} Theme;

// Theme management functions
void theme_init_defaults(void);
void theme_set_current(Theme *theme);
Theme *theme_get_current(void);
unsigned long theme_get_color(Display *display, const char *color_name);
void theme_cleanup(void);

#endif // RETROWAVE_THEME_H
