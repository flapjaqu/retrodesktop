#ifndef RETROWAVE_EFFECTS_H
#define RETROWAVE_EFFECTS_H

#include <X11/Xlib.h>
#include <stdbool.h>

typedef struct {
    Display *display;
    Window root;
    bool enabled;
} Effects;

// Visual effects functions
bool effects_init(Effects *effects, Display *display, Window root);
void effects_cleanup(Effects *effects);
bool effects_available(Effects *effects);
void effects_set_transparency(Effects *effects, Window window, double opacity);
void effects_set_shadow(Effects *effects, Window window, int x_offset, int y_offset, int radius, unsigned long color);

#endif // RETROWAVE_EFFECTS_H
