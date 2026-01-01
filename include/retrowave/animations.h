#ifndef RETROWAVE_ANIMATIONS_H
#define RETROWAVE_ANIMATIONS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Animation types
typedef enum {
    ANIMATION_NONE,
    ANIMATION_FADE,
    ANIMATION_SLIDE,
    ANIMATION_SCALE,
    ANIMATION_ROTATE
} AnimationType;

typedef enum {
    WINDOW_ACTION_NONE,
    WINDOW_ACTION_MINIMIZE,
    WINDOW_ACTION_MAXIMIZE,
    WINDOW_ACTION_RESTORE,
    WINDOW_ACTION_CLOSE
} WindowAction;

// Animation state structure
typedef struct {
    Window window;
    AnimationType type;
    WindowAction action;
    
    // Timing
    double start_time;
    double duration;
    bool active;
    
    // Source and target values
    struct {
        int x, y;
        unsigned int width, height;
        float opacity;
        float scale_x, scale_y;
        float rotation;
    } from, to;
    
    // Current values
    struct {
        int x, y;
        unsigned int width, height;
        float opacity;
        float scale_x, scale_y;
        float rotation;
    } current;
    
    // Callback for completion
    void (*on_complete)(Window window, WindowAction action);
} WindowAnimation;

// Animation system functions
void animations_init(Display *dpy);
void animations_cleanup(void);
void animations_update(double current_time);

// Window animation control
void animate_window(Window window, WindowAction action, AnimationType type, double duration);
void stop_animation(Window window);
bool is_animating(Window window);

// Easing functions
typedef float (*EasingFunction)(float);
float ease_linear(float t);
float ease_in_quad(float t);
float ease_out_quad(float t);
float ease_in_out_quad(float t);
float ease_in_cubic(float t);
float ease_out_cubic(float t);
float ease_in_out_cubic(float t);

#endif // RETROWAVE_ANIMATIONS_H
