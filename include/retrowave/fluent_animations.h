#ifndef RETROWAVE_FLUENT_ANIMATIONS_H
#define RETROWAVE_FLUENT_ANIMATIONS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Animation types
typedef enum {
    FLUENT_ANIM_NONE = 0,
    FLUENT_ANIM_POSITION,
    FLUENT_ANIM_SIZE,
    FLUENT_ANIM_GEOMETRY,
    FLUENT_ANIM_OPEN,
    FLUENT_ANIM_CLOSE,
    FLUENT_ANIM_MINIMIZE,
    FLUENT_ANIM_RESTORE,
    FLUENT_ANIM_MAXIMIZE,
    FLUENT_ANIM_SNAP
} FluentAnimType;

// Easing functions
typedef enum {
    EASING_LINEAR,
    EASING_IN_QUAD,
    EASING_OUT_QUAD,
    EASING_IN_OUT_QUAD,
    EASING_IN_CUBIC,
    EASING_OUT_CUBIC,
    EASING_IN_OUT_CUBIC,
    EASING_OUT_BACK,
    EASING_OUT_ELASTIC,
    EASING_OUT_BOUNCE,
    EASING_FLUENT       // Fluent Design inspired smooth deceleration
} FluentEasing;

// Animation callback
typedef void (*FluentAnimCallback)(Window win, void *data);

// Initialize animation system
void fluent_init(Display *dpy);

// Cleanup animation system
void fluent_cleanup(void);

// Position animation
void fluent_animate_position(Window win, int from_x, int from_y, 
                             int to_x, int to_y, double duration,
                             FluentEasing easing);

// Size animation
void fluent_animate_size(Window win, unsigned int from_w, unsigned int from_h,
                         unsigned int to_w, unsigned int to_h, double duration,
                         FluentEasing easing);

// Combined geometry animation
void fluent_animate_geometry(Window win, 
                             int from_x, int from_y, unsigned int from_w, unsigned int from_h,
                             int to_x, int to_y, unsigned int to_w, unsigned int to_h,
                             double duration, FluentEasing easing);

// Window lifecycle animations
void fluent_animate_open(Window win, int x, int y, unsigned int w, unsigned int h);
void fluent_animate_close(Window win);
void fluent_animate_minimize(Window win, int taskbar_x, int taskbar_y);
void fluent_animate_restore(Window win, int to_x, int to_y, 
                            unsigned int to_w, unsigned int to_h,
                            int from_taskbar_x, int from_taskbar_y);

// Set completion callback
void fluent_set_callback(Window win, FluentAnimCallback callback, void *data);

// Stop animation
void fluent_stop(Window win);

// Check if window is animating
bool fluent_is_animating(Window win);

// Update all animations (call each frame)
void fluent_update(double delta_time);

// Get animation progress (0.0 - 1.0)
double fluent_get_progress(Window win);

// Check if any animations are running
bool fluent_has_active_animations(void);

#endif // RETROWAVE_FLUENT_ANIMATIONS_H
