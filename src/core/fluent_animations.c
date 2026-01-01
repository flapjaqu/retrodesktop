// Fluent Animations System - Modern smooth animations with Win3.1 aesthetics
#include "retrowave/fluent_animations.h"
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

// Animation constants
#define MAX_FLUENT_ANIMATIONS 64
#define DEFAULT_DURATION 0.25
#define SPRING_STIFFNESS 300.0
#define SPRING_DAMPING 20.0

// Animation state
typedef struct {
    Window window;
    FluentAnimType type;
    bool active;
    
    // Timing
    double start_time;
    double duration;
    double progress;
    
    // Position animation
    double start_x, start_y;
    double end_x, end_y;
    double current_x, current_y;
    
    // Size animation
    double start_w, start_h;
    double end_w, end_h;
    double current_w, current_h;
    
    // Opacity animation
    double start_opacity;
    double end_opacity;
    double current_opacity;
    
    // Spring physics (for bounce effects)
    double velocity_x, velocity_y;
    double velocity_w, velocity_h;
    
    // Easing function
    FluentEasing easing;
    
    // Callback
    FluentAnimCallback callback;
    void *callback_data;
} FluentAnimation;

static FluentAnimation animations[MAX_FLUENT_ANIMATIONS];
static int num_active_animations = 0;
static Display *anim_display = NULL;

// Get current time in seconds
static double get_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1000000000.0;
}

// Easing functions
static double ease_linear(double t) {
    return t;
}

static double ease_in_quad(double t) {
    return t * t;
}

static double ease_out_quad(double t) {
    return t * (2.0 - t);
}

static double ease_in_out_quad(double t) {
    return t < 0.5 ? 2.0 * t * t : -1.0 + (4.0 - 2.0 * t) * t;
}

static double ease_in_cubic(double t) {
    return t * t * t;
}

static double ease_out_cubic(double t) {
    double f = t - 1.0;
    return f * f * f + 1.0;
}

static double ease_in_out_cubic(double t) {
    return t < 0.5 ? 4.0 * t * t * t : (t - 1.0) * (2.0 * t - 2.0) * (2.0 * t - 2.0) + 1.0;
}

static double ease_out_back(double t) {
    double c1 = 1.70158;
    double c3 = c1 + 1.0;
    return 1.0 + c3 * pow(t - 1.0, 3) + c1 * pow(t - 1.0, 2);
}

static double ease_out_elastic(double t) {
    if (t == 0.0 || t == 1.0) return t;
    double c4 = (2.0 * M_PI) / 3.0;
    return pow(2.0, -10.0 * t) * sin((t * 10.0 - 0.75) * c4) + 1.0;
}

static double ease_out_bounce(double t) {
    double n1 = 7.5625;
    double d1 = 2.75;
    
    if (t < 1.0 / d1) {
        return n1 * t * t;
    } else if (t < 2.0 / d1) {
        t -= 1.5 / d1;
        return n1 * t * t + 0.75;
    } else if (t < 2.5 / d1) {
        t -= 2.25 / d1;
        return n1 * t * t + 0.9375;
    } else {
        t -= 2.625 / d1;
        return n1 * t * t + 0.984375;
    }
}

// Fluent Design inspired easing (smooth deceleration)
static double ease_fluent(double t) {
    // Combination of cubic and slight overshoot for "fluent" feel
    return 1.0 - pow(1.0 - t, 3) * (1.0 - 0.15 * sin(t * M_PI));
}

// Get easing function
static double (*get_easing_func(FluentEasing easing))(double) {
    switch (easing) {
        case EASING_LINEAR: return ease_linear;
        case EASING_IN_QUAD: return ease_in_quad;
        case EASING_OUT_QUAD: return ease_out_quad;
        case EASING_IN_OUT_QUAD: return ease_in_out_quad;
        case EASING_IN_CUBIC: return ease_in_cubic;
        case EASING_OUT_CUBIC: return ease_out_cubic;
        case EASING_IN_OUT_CUBIC: return ease_in_out_cubic;
        case EASING_OUT_BACK: return ease_out_back;
        case EASING_OUT_ELASTIC: return ease_out_elastic;
        case EASING_OUT_BOUNCE: return ease_out_bounce;
        case EASING_FLUENT: return ease_fluent;
        default: return ease_fluent;
    }
}

// Find animation slot
static FluentAnimation* find_animation(Window win) {
    for (int i = 0; i < MAX_FLUENT_ANIMATIONS; i++) {
        if (animations[i].active && animations[i].window == win) {
            return &animations[i];
        }
    }
    return NULL;
}

static FluentAnimation* find_free_slot(void) {
    for (int i = 0; i < MAX_FLUENT_ANIMATIONS; i++) {
        if (!animations[i].active) {
            return &animations[i];
        }
    }
    return NULL;
}

// Initialize animation system
void fluent_init(Display *dpy) {
    anim_display = dpy;
    memset(animations, 0, sizeof(animations));
    num_active_animations = 0;
    printf("Fluent animation system initialized\n");
}

// Cleanup animation system
void fluent_cleanup(void) {
    for (int i = 0; i < MAX_FLUENT_ANIMATIONS; i++) {
        if (animations[i].active && animations[i].callback) {
            animations[i].callback(animations[i].window, animations[i].callback_data);
        }
        animations[i].active = false;
    }
    num_active_animations = 0;
    anim_display = NULL;
}

// Start a position animation
void fluent_animate_position(Window win, int from_x, int from_y, 
                             int to_x, int to_y, double duration,
                             FluentEasing easing) {
    FluentAnimation *anim = find_animation(win);
    if (!anim) {
        anim = find_free_slot();
        if (!anim) return;
        num_active_animations++;
    }
    
    anim->window = win;
    anim->type = FLUENT_ANIM_POSITION;
    anim->active = true;
    anim->start_time = get_time();
    anim->duration = duration > 0 ? duration : DEFAULT_DURATION;
    anim->progress = 0.0;
    anim->easing = easing;
    
    anim->start_x = from_x;
    anim->start_y = from_y;
    anim->end_x = to_x;
    anim->end_y = to_y;
    anim->current_x = from_x;
    anim->current_y = from_y;
}

// Start a size animation
void fluent_animate_size(Window win, unsigned int from_w, unsigned int from_h,
                         unsigned int to_w, unsigned int to_h, double duration,
                         FluentEasing easing) {
    FluentAnimation *anim = find_animation(win);
    if (!anim) {
        anim = find_free_slot();
        if (!anim) return;
        num_active_animations++;
    }
    
    anim->window = win;
    anim->type = FLUENT_ANIM_SIZE;
    anim->active = true;
    anim->start_time = get_time();
    anim->duration = duration > 0 ? duration : DEFAULT_DURATION;
    anim->progress = 0.0;
    anim->easing = easing;
    
    anim->start_w = from_w;
    anim->start_h = from_h;
    anim->end_w = to_w;
    anim->end_h = to_h;
    anim->current_w = from_w;
    anim->current_h = from_h;
}

// Start a combined position and size animation
void fluent_animate_geometry(Window win, 
                             int from_x, int from_y, unsigned int from_w, unsigned int from_h,
                             int to_x, int to_y, unsigned int to_w, unsigned int to_h,
                             double duration, FluentEasing easing) {
    FluentAnimation *anim = find_animation(win);
    if (!anim) {
        anim = find_free_slot();
        if (!anim) return;
        num_active_animations++;
    }
    
    anim->window = win;
    anim->type = FLUENT_ANIM_GEOMETRY;
    anim->active = true;
    anim->start_time = get_time();
    anim->duration = duration > 0 ? duration : DEFAULT_DURATION;
    anim->progress = 0.0;
    anim->easing = easing;
    
    anim->start_x = from_x;
    anim->start_y = from_y;
    anim->end_x = to_x;
    anim->end_y = to_y;
    anim->current_x = from_x;
    anim->current_y = from_y;
    
    anim->start_w = from_w;
    anim->start_h = from_h;
    anim->end_w = to_w;
    anim->end_h = to_h;
    anim->current_w = from_w;
    anim->current_h = from_h;
}

// Window open animation (scale from center + fade in)
void fluent_animate_open(Window win, int x, int y, unsigned int w, unsigned int h) {
    FluentAnimation *anim = find_free_slot();
    if (!anim) return;
    
    num_active_animations++;
    
    anim->window = win;
    anim->type = FLUENT_ANIM_OPEN;
    anim->active = true;
    anim->start_time = get_time();
    anim->duration = 0.2;
    anim->progress = 0.0;
    anim->easing = EASING_OUT_CUBIC;
    
    // Start from center, scaled down
    int center_x = x + w / 2;
    int center_y = y + h / 2;
    int start_w = w * 0.8;
    int start_h = h * 0.8;
    
    anim->start_x = center_x - start_w / 2;
    anim->start_y = center_y - start_h / 2;
    anim->end_x = x;
    anim->end_y = y;
    anim->start_w = start_w;
    anim->start_h = start_h;
    anim->end_w = w;
    anim->end_h = h;
    anim->start_opacity = 0.0;
    anim->end_opacity = 1.0;
}

// Window close animation (scale to center + fade out)
void fluent_animate_close(Window win) {
    if (!anim_display) return;
    
    XWindowAttributes attr;
    if (!XGetWindowAttributes(anim_display, win, &attr)) return;
    
    FluentAnimation *anim = find_animation(win);
    if (!anim) {
        anim = find_free_slot();
        if (!anim) return;
        num_active_animations++;
    }
    
    anim->window = win;
    anim->type = FLUENT_ANIM_CLOSE;
    anim->active = true;
    anim->start_time = get_time();
    anim->duration = 0.15;
    anim->progress = 0.0;
    anim->easing = EASING_IN_CUBIC;
    
    // End at center, scaled down
    int center_x = attr.x + attr.width / 2;
    int center_y = attr.y + attr.height / 2;
    int end_w = attr.width * 0.8;
    int end_h = attr.height * 0.8;
    
    anim->start_x = attr.x;
    anim->start_y = attr.y;
    anim->end_x = center_x - end_w / 2;
    anim->end_y = center_y - end_h / 2;
    anim->start_w = attr.width;
    anim->start_h = attr.height;
    anim->end_w = end_w;
    anim->end_h = end_h;
    anim->start_opacity = 1.0;
    anim->end_opacity = 0.0;
}

// Window minimize animation (slide to taskbar)
void fluent_animate_minimize(Window win, int taskbar_x, int taskbar_y) {
    if (!anim_display) return;
    
    XWindowAttributes attr;
    if (!XGetWindowAttributes(anim_display, win, &attr)) return;
    
    FluentAnimation *anim = find_animation(win);
    if (!anim) {
        anim = find_free_slot();
        if (!anim) return;
        num_active_animations++;
    }
    
    anim->window = win;
    anim->type = FLUENT_ANIM_MINIMIZE;
    anim->active = true;
    anim->start_time = get_time();
    anim->duration = 0.25;
    anim->progress = 0.0;
    anim->easing = EASING_IN_OUT_CUBIC;
    
    anim->start_x = attr.x;
    anim->start_y = attr.y;
    anim->end_x = taskbar_x;
    anim->end_y = taskbar_y;
    anim->start_w = attr.width;
    anim->start_h = attr.height;
    anim->end_w = 48;  // Icon size
    anim->end_h = 48;
    anim->start_opacity = 1.0;
    anim->end_opacity = 0.0;
}

// Window restore animation (from taskbar)
void fluent_animate_restore(Window win, int to_x, int to_y, 
                            unsigned int to_w, unsigned int to_h,
                            int from_taskbar_x, int from_taskbar_y) {
    FluentAnimation *anim = find_animation(win);
    if (!anim) {
        anim = find_free_slot();
        if (!anim) return;
        num_active_animations++;
    }
    
    anim->window = win;
    anim->type = FLUENT_ANIM_RESTORE;
    anim->active = true;
    anim->start_time = get_time();
    anim->duration = 0.25;
    anim->progress = 0.0;
    anim->easing = EASING_OUT_CUBIC;
    
    anim->start_x = from_taskbar_x;
    anim->start_y = from_taskbar_y;
    anim->end_x = to_x;
    anim->end_y = to_y;
    anim->start_w = 48;
    anim->start_h = 48;
    anim->end_w = to_w;
    anim->end_h = to_h;
    anim->start_opacity = 0.0;
    anim->end_opacity = 1.0;
}

// Set animation callback
void fluent_set_callback(Window win, FluentAnimCallback callback, void *data) {
    FluentAnimation *anim = find_animation(win);
    if (anim) {
        anim->callback = callback;
        anim->callback_data = data;
    }
}

// Stop animation
void fluent_stop(Window win) {
    FluentAnimation *anim = find_animation(win);
    if (anim) {
        if (anim->callback) {
            anim->callback(anim->window, anim->callback_data);
        }
        anim->active = false;
        num_active_animations--;
    }
}

// Check if animating
bool fluent_is_animating(Window win) {
    FluentAnimation *anim = find_animation(win);
    return anim && anim->active;
}

// Update all animations
void fluent_update(double delta_time) {
    if (!anim_display) return;
    
    double current_time = get_time();
    
    for (int i = 0; i < MAX_FLUENT_ANIMATIONS; i++) {
        FluentAnimation *anim = &animations[i];
        if (!anim->active) continue;
        
        // Calculate progress
        double elapsed = current_time - anim->start_time;
        anim->progress = elapsed / anim->duration;
        
        if (anim->progress >= 1.0) {
            anim->progress = 1.0;
        }
        
        // Apply easing
        double (*ease_func)(double) = get_easing_func(anim->easing);
        double t = ease_func(anim->progress);
        
        // Interpolate values
        anim->current_x = anim->start_x + (anim->end_x - anim->start_x) * t;
        anim->current_y = anim->start_y + (anim->end_y - anim->start_y) * t;
        anim->current_w = anim->start_w + (anim->end_w - anim->start_w) * t;
        anim->current_h = anim->start_h + (anim->end_h - anim->start_h) * t;
        anim->current_opacity = anim->start_opacity + (anim->end_opacity - anim->start_opacity) * t;
        
        // Apply to window
        switch (anim->type) {
            case FLUENT_ANIM_POSITION:
                XMoveWindow(anim_display, anim->window, 
                           (int)anim->current_x, (int)anim->current_y);
                break;
                
            case FLUENT_ANIM_SIZE:
                XResizeWindow(anim_display, anim->window,
                             (unsigned int)anim->current_w, (unsigned int)anim->current_h);
                break;
                
            case FLUENT_ANIM_GEOMETRY:
            case FLUENT_ANIM_OPEN:
            case FLUENT_ANIM_CLOSE:
            case FLUENT_ANIM_MINIMIZE:
            case FLUENT_ANIM_RESTORE:
            case FLUENT_ANIM_MAXIMIZE:
                XMoveResizeWindow(anim_display, anim->window,
                                 (int)anim->current_x, (int)anim->current_y,
                                 (unsigned int)anim->current_w, (unsigned int)anim->current_h);
                break;
                
            default:
                break;
        }
        
        // Check if complete
        if (anim->progress >= 1.0) {
            anim->active = false;
            num_active_animations--;
            
            // Handle close animation completion
            if (anim->type == FLUENT_ANIM_CLOSE) {
                XUnmapWindow(anim_display, anim->window);
            }
            
            // Call callback
            if (anim->callback) {
                anim->callback(anim->window, anim->callback_data);
            }
        }
    }
    
    if (num_active_animations > 0) {
        XFlush(anim_display);
    }
}

// Get animation progress
double fluent_get_progress(Window win) {
    FluentAnimation *anim = find_animation(win);
    return anim ? anim->progress : 1.0;
}

// Check if any animations are running
bool fluent_has_active_animations(void) {
    return num_active_animations > 0;
}
