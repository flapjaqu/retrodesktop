#include "retrowave/animations.h"
#include <X11/Xlib.h>
#include <X11/extensions/Xrender.h>
#include <GL/glx.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Maximum number of concurrent animations
#define MAX_ANIMATIONS 32

static Display *anim_display = NULL;
static WindowAnimation animations[MAX_ANIMATIONS];
static int active_animations = 0;

// Internal functions
static WindowAnimation* find_animation(Window window) {
    for (int i = 0; i < MAX_ANIMATIONS; i++) {
        if (animations[i].active && animations[i].window == window) {
            return &animations[i];
        }
    }
    return NULL;
}

static WindowAnimation* find_free_slot(void) {
    for (int i = 0; i < MAX_ANIMATIONS; i++) {
        if (!animations[i].active) {
            return &animations[i];
        }
    }
    return NULL;
}

// Easing functions
float ease_linear(float t) { return t; }
float ease_in_quad(float t) { return t * t; }
float ease_out_quad(float t) { return t * (2 - t); }
float ease_in_out_quad(float t) { return t < 0.5f ? 2 * t * t : -1 + (4 - 2 * t) * t; }
float ease_in_cubic(float t) { return t * t * t; }
float ease_out_cubic(float t) { float f = t - 1.0f; return f * f * f + 1.0f; }
float ease_in_out_cubic(float t) { 
    return t < 0.5f ? 4 * t * t * t : (t - 1.0f) * (2.0f * t - 2.0f) * (2.0f * t - 2.0f) + 1.0f; 
}

// Animation system functions
void animations_init(Display *dpy) {
    anim_display = dpy;
    memset(animations, 0, sizeof(animations));
    active_animations = 0;
}

void animations_cleanup(void) {
    for (int i = 0; i < MAX_ANIMATIONS; i++) {
        if (animations[i].active) {
            // Force complete any running animations
            if (animations[i].on_complete) {
                animations[i].on_complete(animations[i].window, animations[i].action);
            }
            animations[i].active = false;
        }
    }
    active_animations = 0;
    anim_display = NULL;
}

void animations_update(double current_time) {
    for (int i = 0; i < MAX_ANIMATIONS; i++) {
        WindowAnimation *anim = &animations[i];
        if (!anim->active) continue;
        
        float t = (current_time - anim->start_time) / anim->duration;
        if (t >= 1.0f) {
            t = 1.0f;
            anim->active = false;
            active_animations--;
            
            // Call completion callback
            if (anim->on_complete) {
                anim->on_complete(anim->window, anim->action);
            }
        }
        
        // Apply easing
        float (*ease_func)(float) = ease_in_out_quad;  // Default easing
        float eased_t = ease_func(t);
        
        // Update current values based on animation type
        switch (anim->type) {
            case ANIMATION_FADE:
                anim->current.opacity = anim->from.opacity + 
                                      (anim->to.opacity - anim->from.opacity) * eased_t;
                break;
                
            case ANIMATION_SLIDE:
                anim->current.x = anim->from.x + (int)((anim->to.x - anim->from.x) * eased_t);
                anim->current.y = anim->from.y + (int)((anim->to.y - anim->from.y) * eased_t);
                break;
                
            case ANIMATION_SCALE:
                anim->current.scale_x = anim->from.scale_x + 
                                      (anim->to.scale_x - anim->from.scale_x) * eased_t;
                anim->current.scale_y = anim->from.scale_y + 
                                      (anim->to.scale_y - anim->from.scale_y) * eased_t;
                break;
                
            case ANIMATION_ROTATE:
                anim->current.rotation = anim->from.rotation + 
                                       (anim->to.rotation - anim->from.rotation) * eased_t;
                break;
                
            default:
                break;
        }
        
        // Apply the current transformation to the window
        XWindowChanges wc;
        unsigned int wc_mask = 0;
        
        if (anim->type == ANIMATION_SLIDE || anim->type == ANIMATION_SCALE) {
            wc.x = anim->current.x;
            wc.y = anim->current.y;
            wc.width = (unsigned int)(anim->from.width * anim->current.scale_x);
            wc.height = (unsigned int)(anim->from.height * anim->current.scale_y);
            wc_mask = CWX | CWY | CWWidth | CWHeight;
        }
        
        if (wc_mask != 0) {
            XConfigureWindow(anim_display, anim->window, wc_mask, &wc);
        }
        
        // Update window opacity if supported
        if (anim->type == ANIMATION_FADE) {
            // This requires a compositor that supports _NET_WM_WINDOW_OPACITY
            // Implementation depends on your window manager's capabilities
        }
    }
}

void animate_window(Window window, WindowAction action, AnimationType type, double duration) {
    // Stop any existing animation for this window
    stop_animation(window);
    
    // Find a free slot for the new animation
    WindowAnimation *anim = find_free_slot();
    if (!anim) return;  // No free slots
    
    // Initialize animation
    memset(anim, 0, sizeof(WindowAnimation));
    anim->window = window;
    anim->type = type;
    anim->action = action;
    anim->start_time = (double)clock() / CLOCKS_PER_SEC;
    anim->duration = duration;
    anim->active = true;
    
    // Get current window attributes
    XWindowAttributes attr;
    XGetWindowAttributes(anim_display, window, &attr);
    
    // Set up initial and target values based on animation type and action
    switch (action) {
        case WINDOW_ACTION_MINIMIZE:
            // Slide down and fade out
            anim->from.x = attr.x;
            anim->from.y = attr.y;
            anim->to.x = attr.x;
            anim->to.y = attr.screen->height;
            anim->from.opacity = 1.0f;
            anim->to.opacity = 0.0f;
            anim->type = ANIMATION_SLIDE;
            break;
            
        case WINDOW_ACTION_MAXIMIZE:
            // Scale up to fullscreen
            anim->from.x = attr.x;
            anim->from.y = attr.y;
            anim->from.width = attr.width;
            anim->from.height = attr.height;
            anim->to.x = 0;
            anim->to.y = 0;
            anim->to.width = attr.screen->width;
            anim->to.height = attr.screen->height;
            anim->type = ANIMATION_SCALE;
            break;
            
        case WINDOW_ACTION_RESTORE:
            // Scale down from fullscreen
            anim->from.x = 0;
            anim->from.y = 0;
            anim->from.width = attr.width;
            anim->from.height = attr.height;
            anim->to.x = attr.x;
            anim->to.y = attr.y;
            anim->to.width = attr.width;
            anim->to.height = attr.height;
            anim->type = ANIMATION_SCALE;
            break;
            
        case WINDOW_ACTION_CLOSE:
            // Fade out and scale down
            anim->from.opacity = 1.0f;
            anim->to.opacity = 0.0f;
            anim->from.scale_x = 1.0f;
            anim->from.scale_y = 1.0f;
            anim->to.scale_x = 0.5f;
            anim->to.scale_y = 0.5f;
            anim->type = ANIMATION_SCALE;
            break;
            
        default:
            break;
    }
    
    active_animations++;
}

void stop_animation(Window window) {
    WindowAnimation *anim = find_animation(window);
    if (anim) {
        if (anim->on_complete) {
            anim->on_complete(anim->window, anim->action);
        }
        anim->active = false;
        active_animations--;
    }
}

bool is_animating(Window window) {
    return find_animation(window) != NULL;
}

// Set a callback to be called when the animation completes
void set_animation_callback(Window window, void (*callback)(Window, WindowAction)) {
    WindowAnimation *anim = find_animation(window);
    if (anim) {
        anim->on_complete = callback;
    }
}
