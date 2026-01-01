// Sample Plugin - Demonstrates the Win3.1 WM plugin API
// Build: gcc -shared -fPIC -o sample_plugin.so sample_plugin.c -lX11
// Install: cp sample_plugin.so ~/.config/win31wm/plugins/

#include <X11/Xlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// Plugin info structure (must match win31_plugin.h)
typedef struct {
    char name[64];
    char version[16];
    char author[64];
    char description[256];
} PluginInfo;

// Plugin context (must match win31_plugin.h)
typedef struct {
    Display *display;
    Window root;
    int screen;
    void *user_data;
} PluginContext;

// Plugin-specific data
typedef struct {
    int click_count;
    Window indicator;
} SamplePluginData;

// Required: Get plugin info
void plugin_get_info(PluginInfo *info) {
    strncpy(info->name, "Sample Plugin", 63);
    strncpy(info->version, "1.0.0", 15);
    strncpy(info->author, "RetroDesktop", 63);
    strncpy(info->description, "A sample plugin demonstrating the plugin API", 255);
}

// Required: Initialize plugin
bool plugin_init(PluginContext *ctx) {
    printf("[Sample Plugin] Initializing...\n");
    
    // Allocate plugin data
    SamplePluginData *data = malloc(sizeof(SamplePluginData));
    if (!data) return false;
    
    data->click_count = 0;
    data->indicator = None;
    
    // Create a small indicator window in the corner
    XSetWindowAttributes attrs;
    attrs.background_pixel = 0x00FF00;  // Green
    attrs.override_redirect = True;
    
    data->indicator = XCreateWindow(
        ctx->display, ctx->root,
        10, 10, 20, 20,
        1, CopyFromParent, InputOutput, CopyFromParent,
        CWBackPixel | CWOverrideRedirect, &attrs);
    
    XMapWindow(ctx->display, data->indicator);
    XFlush(ctx->display);
    
    ctx->user_data = data;
    
    printf("[Sample Plugin] Initialized! Green indicator in top-left corner.\n");
    return true;
}

// Required: Cleanup plugin
void plugin_cleanup(PluginContext *ctx) {
    printf("[Sample Plugin] Cleaning up...\n");
    
    SamplePluginData *data = (SamplePluginData *)ctx->user_data;
    if (data) {
        if (data->indicator != None) {
            XDestroyWindow(ctx->display, data->indicator);
        }
        free(data);
    }
    
    printf("[Sample Plugin] Cleanup complete.\n");
}

// Optional: Handle X events
void plugin_on_event(PluginContext *ctx, XEvent *ev) {
    SamplePluginData *data = (SamplePluginData *)ctx->user_data;
    if (!data) return;
    
    // Count button clicks
    if (ev->type == ButtonPress) {
        data->click_count++;
        
        // Change indicator color based on click count
        unsigned long color;
        switch (data->click_count % 3) {
            case 0: color = 0x00FF00; break;  // Green
            case 1: color = 0xFFFF00; break;  // Yellow
            case 2: color = 0xFF0000; break;  // Red
        }
        
        XSetWindowBackground(ctx->display, data->indicator, color);
        XClearWindow(ctx->display, data->indicator);
        XFlush(ctx->display);
    }
}

// Optional: Render callback (called each frame)
void plugin_on_render(PluginContext *ctx) {
    // Could do custom rendering here
    (void)ctx;
}

// Optional: Configuration callback
void plugin_on_config(PluginContext *ctx, const char *key, const char *value) {
    printf("[Sample Plugin] Config: %s = %s\n", key, value);
    (void)ctx;
}
