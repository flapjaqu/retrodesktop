#ifndef RETROWAVE_EFFECTS_H
#define RETROWAVE_EFFECTS_H

#include <X11/Xlib.h>
#include <X11/extensions/Xcomposite.h>
#include <X11/extensions/Xrender.h>
#include <stdbool.h>

// Visual effect types
typedef enum {
    EFFECT_NONE,
    EFFECT_TRANSPARENCY,
    EFFECT_BLUR,
    EFFECT_SHADOW,
    EFFECT_GLOW
} EffectType;

// Window effect state
typedef struct {
    Window window;
    EffectType type;
    
    // Transparency
    double opacity;
    double target_opacity;
    
    // Shadow properties
    int shadow_offset_x;
    int shadow_offset_y;
    int shadow_radius;
    unsigned long shadow_color;
    
    // Blur properties
    int blur_radius;
    
    // Glow properties
    int glow_radius;
    unsigned long glow_color;
    
    // Animation
    bool animating;
    double animation_progress;
    double animation_duration;
    
} WindowEffect;

// Effect system state
typedef struct {
    Display *display;
    Window root;
    
    // Composite extension
    bool composite_available;
    int composite_event_base;
    int composite_error_base;
    
    // Render extension
    bool render_available;
    
    // Window effects
    WindowEffect *effects;
    int max_effects;
    int num_effects;
    
} EffectSystem;

// Initialize effect system
bool effects_init(EffectSystem *sys, Display *display, Window root);

// Cleanup effect system
void effects_cleanup(EffectSystem *sys);

// Update all effects (call each frame)
void effects_update(EffectSystem *sys, double dt);

// Set window transparency
void effects_set_transparency(EffectSystem *sys, Window window, double opacity);

// Set window shadow
void effects_set_shadow(EffectSystem *sys, Window window, int offset_x, int offset_y, 
                       int radius, unsigned long color);

// Set window blur
void effects_set_blur(EffectSystem *sys, Window window, int radius);

// Set window glow
void effects_set_glow(EffectSystem *sys, Window window, int radius, unsigned long color);

// Remove all effects from window
void effects_remove_window(EffectSystem *sys, Window window);

// Apply effects to window
void effects_apply_to_window(EffectSystem *sys, Window window);

// Check if effects are available
bool effects_available(EffectSystem *sys);

#endif // RETROWAVE_EFFECTS_H
