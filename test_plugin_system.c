#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include "include/retrowave/plugin.h"

int main(int argc, char* argv[]) {
    printf("Testing RetroDesktop Plugin System...\n");
    
    // Initialize X11 display
    Display* display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Failed to open X display\n");
        return 1;
    }
    
    Window root = DefaultRootWindow(display);
    int screen = DefaultScreen(display);
    
    // Initialize plugin manager
    PluginManager pm;
    if (!plugin_manager_init(&pm, display, root, screen, "./plugins")) {
        fprintf(stderr, "Failed to initialize plugin manager\n");
        XCloseDisplay(display);
        return 1;
    }
    
    printf("Plugin manager initialized successfully\n");
    
    // Discover plugins
    int found = plugin_manager_discover(&pm);
    printf("Found %d plugins in directory\n", found);
    
    // List loaded plugins
    plugin_manager_list_loaded(&pm);
    
    // Test loading the example plugin
    printf("\nTesting plugin loading...\n");
    if (plugin_manager_load(&pm, "example_plugin.so")) {
        printf("Example plugin loaded successfully\n");
        
        // Test plugin events
        PluginEvent event = {
            .type = EVENT_WINDOW_CREATE,
            .window = (Window)12345,
            .data = NULL,
            .data_size = 0
        };
        
        plugin_manager_broadcast_event(&pm, &event);
        
        // Test plugin update
        plugin_manager_update(&pm, 0.016); // 60 FPS timing
        
        // Test plugin render
        plugin_manager_render(&pm);
        
        // Test unloading
        if (plugin_manager_unload(&pm, "example_plugin.so")) {
            printf("Example plugin unloaded successfully\n");
        }
    } else {
        printf("Failed to load example plugin\n");
    }
    
    printf("Plugin system tests completed. Cleaning up...\n");
    
    // Cleanup
    plugin_manager_cleanup(&pm);
    XCloseDisplay(display);
    
    printf("Test completed successfully\n");
    return 0;
}
