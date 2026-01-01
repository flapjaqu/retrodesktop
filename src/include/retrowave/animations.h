#ifndef RETROWAVE_ANIMATIONS_H
#define RETROWAVE_ANIMATIONS_H

#include <X11/Xlib.h>
#include <stdbool.h>

typedef enum {
    WINDOW_ACTION_OPEN,
    WINDOW_ACTION_CLOSE,
    WINDOW_ACTION_MINIMIZE,
    WINDOW_ACTION_MAXIMIZE
} WindowAction;

typedef enum {
    ANIMATION_FADE,
    ANIMATION_SCALE,
    ANIMATION_SLIDE,
    ANIMATION_ROTATE
} AnimationType;

// Animation functions
void animations_init(Display *display);
void animate_window(Window window, WindowAction action, AnimationType type, double duration);
void animations_cleanup(void);

#endif // RETROWAVE_ANIMATIONS_H
