#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include "include/retrowave/tiling.h"
#include "include/retrowave/wm.h"

int main() {
    Display *display;
    Window root;
    int screen;
    
    // Open connection to X server
    display = XOpenDisplay(":100");
    if (!display) {
        fprintf(stderr, "Cannot open display :100\n");
        return 1;
    }
    
    screen = DefaultScreen(display);
    root = RootWindow(display, screen);
    
    // Get screen dimensions
    int screen_width = DisplayWidth(display, screen);
    int screen_height = DisplayHeight(display, screen);
    
    printf("Screen dimensions: %dx%d\n", screen_width, screen_height);
    
    // Initialize tiling manager
    TilingManager tiling;
    if (!tiling_init(&tiling, display, root, screen_width, screen_height)) {
        fprintf(stderr, "Failed to initialize tiling manager\n");
        XCloseDisplay(display);
        return 1;
    }
    
    // Set usable area (account for panel)
    tiling_set_usable_area(&tiling, 0, 0, screen_width, screen_height - 48);
    
    // Find existing windows and add them to tiling
    Window root_return, parent_return, *children;
    unsigned int nchildren;
    
    if (XQueryTree(display, root, &root_return, &parent_return, &children, &nchildren)) {
        printf("Found %u windows\n", nchildren);
        
        for (unsigned int i = 0; i < nchildren; i++) {
            // Check if window is viewable (mapped)
            XWindowAttributes attrs;
            if (XGetWindowAttributes(display, children[i], &attrs)) {
                if (attrs.map_state == IsViewable && 
                    children[i] != root && 
                    attrs.class == InputOutput) {
                    
                    // Check window name to avoid system windows
                    char *window_name = NULL;
                    if (XFetchName(display, children[i], &window_name)) {
                        if (window_name && strlen(window_name) > 0) {
                            printf("Adding window: %s (0x%lx)\n", window_name, children[i]);
                            tiling_add_window(&tiling, children[i]);
                        }
                        XFree(window_name);
                    }
                }
            }
        }
        
        if (children) {
            XFree(children);
        }
    }
    
    printf("Tiling manager has %d windows\n", tiling.num_windows);
    
    if (tiling.num_windows > 0) {
        // Test different layouts
        printf("\nTesting grid layout...\n");
        tiling_set_layout(&tiling, LAYOUT_GRID);
        sleep(2);
        
        printf("Testing master-stack layout...\n");
        tiling_set_layout(&tiling, LAYOUT_MASTER_STACK);
        sleep(2);
        
        printf("Testing vertical split layout...\n");
        tiling_set_layout(&tiling, LAYOUT_VERTICAL_SPLIT);
        sleep(2);
        
        printf("Testing horizontal split layout...\n");
        tiling_set_layout(&tiling, LAYOUT_HORIZONTAL_SPLIT);
        sleep(2);
        
        printf("Testing floating layout...\n");
        tiling_set_layout(&tiling, LAYOUT_FLOATING);
        sleep(2);
    }
    
    // Cleanup
    tiling_cleanup(&tiling);
    XCloseDisplay(display);
    
    printf("Tiling test complete!\n");
    return 0;
}
