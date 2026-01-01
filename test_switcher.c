#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include "include/retrowave/switcher.h"
#include "include/retrowave/window_stack.h"

int main(int argc, char* argv[]) {
    printf("Testing RetroDesktop Application Switcher...\n");
    
    // Initialize X11 display
    Display* display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Failed to open X display\n");
        return 1;
    }
    
    Window root = DefaultRootWindow(display);
    int screen = DefaultScreen(display);
    
    // Initialize window stack
    WindowStack window_stack;
    window_stack_init(&window_stack, 64);
    
    // Initialize switcher manager
    SwitcherManager sm;
    if (!switcher_init(&sm, display, root, screen, &window_stack)) {
        fprintf(stderr, "Failed to initialize switcher manager\n");
        window_stack_cleanup(&window_stack);
        XCloseDisplay(display);
        return 1;
    }
    
    printf("Switcher manager initialized successfully\n");
    
    // Test switcher state
    printf("Switcher active: %s\n", switcher_is_active(&sm) ? "yes" : "no");
    
    // Add some test windows to the stack
    for (int i = 0; i < 5; i++) {
        Window test_win = (Window)(i + 1000); // Fake window IDs
        window_stack_add(&window_stack, test_win);
    }
    
    printf("Added 5 test windows to stack\n");
    
    // Test switcher show/hide (without actually displaying)
    printf("Testing switcher functions...\n");
    
    // Update window list
    switcher_update_window_list(&sm);
    printf("Window list updated: %zu windows\n", sm.switcher.window_count);
    
    // Test navigation
    if (sm.switcher.window_count > 0) {
        printf("Testing navigation...\n");
        switcher_next(&sm);
        printf("Current index: %d\n", sm.switcher.current_index);
        switcher_prev(&sm);
        printf("Current index: %d\n", sm.switcher.current_index);
    }
    
    printf("Switcher tests completed. Cleaning up...\n");
    
    // Cleanup
    switcher_cleanup(&sm);
    window_stack_cleanup(&window_stack);
    XCloseDisplay(display);
    
    printf("Test completed successfully\n");
    return 0;
}
