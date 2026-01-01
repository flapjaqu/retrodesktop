#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include "include/retrowave/monitor.h"

void monitor_change_callback(MonitorManager* mm, int monitor_id, bool added) {
    if (added) {
        printf("Monitor %d added\n", monitor_id);
    } else {
        printf("Monitor removed\n");
    }
    monitor_manager_print_info(mm);
}

int main(int argc, char* argv[]) {
    printf("Testing RetroDesktop Multi-Monitor System...\n");
    
    // Initialize X11 display
    Display* display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Failed to open X display\n");
        return 1;
    }
    
    Window root = DefaultRootWindow(display);
    int screen = DefaultScreen(display);
    
    // Initialize monitor manager
    MonitorManager mm;
    if (!monitor_manager_init(&mm, display, root, screen)) {
        fprintf(stderr, "Failed to initialize monitor manager\n");
        XCloseDisplay(display);
        return 1;
    }
    
    printf("Monitor manager initialized successfully\n");
    
    // Set up change callback
    monitor_manager_set_change_callback(&mm, monitor_change_callback);
    
    // Print initial monitor information
    monitor_manager_print_info(&mm);
    
    // Test monitor queries
    printf("\nTesting monitor queries...\n");
    
    Monitor* primary = monitor_manager_get_primary(&mm);
    if (primary) {
        printf("Primary monitor: %s (%dx%d at %d,%d)\n",
               primary->name ? primary->name : "Unknown",
               primary->width, primary->height,
               primary->x, primary->y);
    }
    
    printf("Total monitor count: %d\n", monitor_manager_get_count(&mm));
    printf("Is multi-monitor: %s\n", 
           monitor_manager_is_multi_monitor(&mm) ? "yes" : "no");
    printf("Virtual screen size: %dx%d\n",
           monitor_manager_get_virtual_width(&mm),
           monitor_manager_get_virtual_height(&mm));
    
    // Test position-based lookup
    Monitor* at_center = monitor_manager_get_at_position(&mm, 100, 100);
    if (at_center) {
        printf("Monitor at position (100,100): %s\n",
               at_center->name ? at_center->name : "Unknown");
    }
    
    // Test monitor bounds
    if (primary) {
        int x, y, width, height;
        if (monitor_manager_get_monitor_bounds(&mm, primary->id, &x, &y, &width, &height)) {
            printf("Primary monitor bounds: %d,%d %dx%d\n", x, y, width, height);
        }
        
        if (monitor_manager_get_work_area(&mm, primary->id, &x, &y, &width, &height)) {
            printf("Primary monitor work area: %d,%d %dx%d\n", x, y, width, height);
        }
    }
    
    printf("\nMonitor system tests completed successfully\n");
    
    // Cleanup
    monitor_manager_cleanup(&mm);
    XCloseDisplay(display);
    
    return 0;
}
