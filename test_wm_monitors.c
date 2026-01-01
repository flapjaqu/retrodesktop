#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include "include/retrowave/monitor.h"

// Simplified window manager structure for testing
typedef struct {
    Display* display;
    int screen;
    Window root;
    MonitorManager monitor_manager;
} TestWindowManager;

// Monitor management functions (simplified versions)
void wm_init_monitors(TestWindowManager* wm) {
    if (!wm) return;
    
    if (!monitor_manager_init(&wm->monitor_manager, wm->display, wm->root, wm->screen)) {
        fprintf(stderr, "Failed to initialize monitor manager\n");
        return;
    }
    
    printf("Monitor system initialized: %d monitor(s)\n", 
           monitor_manager_get_count(&wm->monitor_manager));
}

void wm_cleanup_monitors(TestWindowManager* wm) {
    if (!wm) return;
    
    monitor_manager_cleanup(&wm->monitor_manager);
}

int main(int argc, char* argv[]) {
    printf("Testing RetroDesktop Window Manager Monitor Integration...\n");
    
    // Initialize X11 display
    Display* display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Failed to open X display\n");
        return 1;
    }
    
    Window root = DefaultRootWindow(display);
    int screen = DefaultScreen(display);
    
    // Initialize test window manager
    TestWindowManager wm;
    wm.display = display;
    wm.screen = screen;
    wm.root = root;
    
    // Initialize monitor system
    wm_init_monitors(&wm);
    
    // Test monitor functions
    printf("\nTesting monitor integration...\n");
    
    Monitor* primary = monitor_manager_get_primary(&wm.monitor_manager);
    if (primary) {
        printf("Primary monitor: %s (%dx%d at %d,%d)\n",
               primary->name ? primary->name : "Unknown",
               primary->width, primary->height,
               primary->x, primary->y);
    }
    
    printf("Total monitors: %d\n", monitor_manager_get_count(&wm.monitor_manager));
    printf("Is multi-monitor: %s\n", 
           monitor_manager_is_multi_monitor(&wm.monitor_manager) ? "yes" : "no");
    
    // Test position-based lookup
    Monitor* at_center = monitor_manager_get_at_position(&wm.monitor_manager, 100, 100);
    if (at_center) {
        printf("Monitor at position (100,100): %s\n",
               at_center->name ? at_center->name : "Unknown");
    }
    
    printf("\nMonitor integration test completed successfully\n");
    
    // Cleanup
    wm_cleanup_monitors(&wm);
    XCloseDisplay(display);
    
    return 0;
}
