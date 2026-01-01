#include "retrowave/effects.h"
#include "retrowave/theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <X11/Xatom.h>

// Initialize effect system
bool effects_init(EffectSystem *sys, Display *display, Window root) {
    if (!sys || !display) {
        return false;
    }
    
    memset(sys, 0, sizeof(EffectSystem));
    sys->display = display;
    sys->root = root;
    
    // Check for composite extension
    int event_base, error_base;
    if (!XCompositeQueryExtension(display, &event_base, &error_base)) {
        printf("Composite extension not available - using basic effects only\n");
        sys->composite_available = false;
    } else {
        sys->composite_available = true;
        sys->composite_event_base = event_base;
        sys->composite_error_base = error_base;
        
        // Skip composite redirection to avoid conflicts
        printf("Composite extension available but skipping redirection to avoid conflicts\n");
    }
    
    // Check for render extension
    int major_version, minor_version;
    if (!XRenderQueryVersion(display, &major_version, &minor_version)) {
        printf("Render extension not available\n");
        sys->render_available = false;
    } else {
        sys->render_available = true;
    }
    
    // Initialize effects array
    sys->max_effects = 256;
    sys->effects = calloc(sys->max_effects, sizeof(WindowEffect));
    if (!sys->effects) {
        return false;
    }
    
    printf("Effects system initialized (composite: %s, render: %s)\n",
           sys->composite_available ? "yes" : "no",
           sys->render_available ? "yes" : "no");
    
    return true;
}

// Cleanup effect system
void effects_cleanup(EffectSystem *sys) {
    if (!sys) return;
    
    if (sys->effects) {
        free(sys->effects);
        sys->effects = NULL;
    }
    
    if (sys->composite_available && sys->display) {
        XCompositeUnredirectSubwindows(sys->display, sys->root, CompositeRedirectManual);
    }
    
    memset(sys, 0, sizeof(EffectSystem));
}

// Find effect for window
static WindowEffect* effects_find_window(EffectSystem *sys, Window window) {
    for (int i = 0; i < sys->num_effects; i++) {
        if (sys->effects[i].window == window) {
            return &sys->effects[i];
        }
    }
    return NULL;
}

// Add effect for window
static WindowEffect* effects_add_window(EffectSystem *sys, Window window) {
    if (sys->num_effects >= sys->max_effects) {
        return NULL;
    }
    
    WindowEffect *effect = &sys->effects[sys->num_effects++];
    memset(effect, 0, sizeof(WindowEffect));
    effect->window = window;
    effect->opacity = 1.0;
    effect->target_opacity = 1.0;
    
    return effect;
}

// Update all effects
void effects_update(EffectSystem *sys, double dt) {
    if (!sys || !sys->effects) return;
    
    for (int i = 0; i < sys->num_effects; i++) {
        WindowEffect *effect = &sys->effects[i];
        
        if (effect->animating) {
            effect->animation_progress += dt;
            
            if (effect->animation_progress >= effect->animation_duration) {
                effect->animation_progress = effect->animation_duration;
                effect->animating = false;
            }
            
            // Animate opacity
            if (effect->opacity != effect->target_opacity) {
                double t = effect->animation_progress / effect->animation_duration;
                // Smooth easing
                t = t * t * (3.0 - 2.0 * t);
                effect->opacity = effect->opacity + (effect->target_opacity - effect->opacity) * t;
                
                // Apply opacity to window
                effects_apply_to_window(sys, effect->window);
            }
        }
    }
}

// Set window transparency
void effects_set_transparency(EffectSystem *sys, Window window, double opacity) {
    if (!sys || !sys->composite_available) return;
    
    WindowEffect *effect = effects_find_window(sys, window);
    if (!effect) {
        effect = effects_add_window(sys, window);
        if (!effect) return;
    }
    
    effect->type = EFFECT_TRANSPARENCY;
    effect->target_opacity = opacity;
    effect->animating = true;
    effect->animation_progress = 0.0;
    effect->animation_duration = 0.3; // 300ms transition
    
    effects_apply_to_window(sys, window);
}

// Set window shadow
void effects_set_shadow(EffectSystem *sys, Window window, int offset_x, int offset_y, 
                       int radius, unsigned long color) {
    if (!sys || !sys->render_available) return;
    
    WindowEffect *effect = effects_find_window(sys, window);
    if (!effect) {
        effect = effects_add_window(sys, window);
        if (!effect) return;
    }
    
    effect->type = EFFECT_SHADOW;
    effect->shadow_offset_x = offset_x;
    effect->shadow_offset_y = offset_y;
    effect->shadow_radius = radius;
    effect->shadow_color = color;
    
    effects_apply_to_window(sys, window);
}

// Set window blur
void effects_set_blur(EffectSystem *sys, Window window, int radius) {
    if (!sys || !sys->composite_available) return;
    
    WindowEffect *effect = effects_find_window(sys, window);
    if (!effect) {
        effect = effects_add_window(sys, window);
        if (!effect) return;
    }
    
    effect->type = EFFECT_BLUR;
    effect->blur_radius = radius;
    
    effects_apply_to_window(sys, window);
}

// Set window glow
void effects_set_glow(EffectSystem *sys, Window window, int radius, unsigned long color) {
    if (!sys || !sys->render_available) return;
    
    WindowEffect *effect = effects_find_window(sys, window);
    if (!effect) {
        effect = effects_add_window(sys, window);
        if (!effect) return;
    }
    
    effect->type = EFFECT_GLOW;
    effect->glow_radius = radius;
    effect->glow_color = color;
    
    effects_apply_to_window(sys, window);
}

// Remove all effects from window
void effects_remove_window(EffectSystem *sys, Window window) {
    if (!sys) return;
    
    for (int i = 0; i < sys->num_effects; i++) {
        if (sys->effects[i].window == window) {
            // Shift remaining effects
            for (int j = i; j < sys->num_effects - 1; j++) {
                sys->effects[j] = sys->effects[j + 1];
            }
            sys->num_effects--;
            break;
        }
    }
}

// Apply effects to window
void effects_apply_to_window(EffectSystem *sys, Window window) {
    if (!sys || !sys->display) return;
    
    WindowEffect *effect = effects_find_window(sys, window);
    if (!effect) return;
    
    // Apply transparency
    if (effect->type == EFFECT_TRANSPARENCY && sys->composite_available) {
        unsigned long opacity = (unsigned long)(effect->opacity * 0xffffffff);
        XChangeProperty(sys->display, window, 
                       XInternAtom(sys->display, "_NET_WM_WINDOW_OPACITY", False),
                       XA_CARDINAL, 32, PropModeReplace, 
                       (unsigned char*)&opacity, 1);
    }
    
    // Apply shadow (simplified - would need XRender for full implementation)
    if (effect->type == EFFECT_SHADOW && sys->render_available) {
        // This is a simplified implementation
        // Full shadow rendering would require XRender picture composition
    }
}

// Check if effects are available
bool effects_available(EffectSystem *sys) {
    return sys && (sys->composite_available || sys->render_available);
}
