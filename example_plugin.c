#include <stdio.h>
#include <X11/Xlib.h>
#include "retrowave/plugin.h"

// Plugin information
PLUGIN_INFO("Example Plugin", "1.0.0", "A simple example plugin for RetroDesktop", "RetroDesktop Team")

// Plugin initialization
static bool plugin_initialized = false;
static PluginContext* plugin_ctx = NULL;

bool init_impl(PluginContext* ctx) {
    if (!ctx) return false;
    
    plugin_ctx = ctx;
    plugin_initialized = true;
    
    plugin_log(ctx, "Example plugin initialized successfully");
    
    return true;
}

void cleanup_impl(void) {
    if (plugin_initialized && plugin_ctx) {
        plugin_log(plugin_ctx, "Example plugin cleaning up");
    }
    
    plugin_initialized = false;
    plugin_ctx = NULL;
}

bool handle_event_impl(PluginEvent* event) {
    if (!plugin_initialized || !event) return false;
    
    switch (event->type) {
        case EVENT_WINDOW_CREATE:
            plugin_log(plugin_ctx, "Window created: %lu", event->window);
            break;
            
        case EVENT_WINDOW_DESTROY:
            plugin_log(plugin_ctx, "Window destroyed: %lu", event->window);
            break;
            
        case EVENT_WINDOW_FOCUS:
            plugin_log(plugin_ctx, "Window focused: %lu", event->window);
            break;
            
        case EVENT_KEY_PRESS:
            plugin_log(plugin_ctx, "Key press event on window: %lu", event->window);
            break;
            
        default:
            plugin_log(plugin_ctx, "Unhandled event type: %d for window: %lu", event->type, event->window);
            break;
    }
    
    return true; // Event handled
}

void update_impl(double delta_time) {
    if (!plugin_initialized) return;
    
    // This would be called every frame
    // For this example, we'll just log occasionally
    static double log_timer = 0.0;
    log_timer += delta_time;
    
    if (log_timer > 5.0) { // Log every 5 seconds
        plugin_log(plugin_ctx, "Example plugin update: %.2f", delta_time);
        log_timer = 0.0;
    }
}

void render_impl(void) {
    if (!plugin_initialized) return;
    
    // This would be called during rendering
    // For this example, we don't do any rendering
}

// Export the plugin functions
PLUGIN_INIT(init_impl)
PLUGIN_CLEANUP(cleanup_impl)
PLUGIN_HANDLE_EVENT(handle_event_impl)
PLUGIN_UPDATE(update_impl)
PLUGIN_RENDER(render_impl)
