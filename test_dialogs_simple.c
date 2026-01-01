#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include "src/include/retrowave/dialogs.h"

int main(int argc, char* argv[]) {
    printf("Testing RetroDesktop Dialog System...\n");
    
    // Initialize X11 display
    Display* display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Failed to open X display\n");
        return 1;
    }
    
    Window root = DefaultRootWindow(display);
    
    // Initialize dialog manager
    DialogManager dm;
    if (!dialog_init(&dm, display, root)) {
        fprintf(stderr, "Failed to initialize dialog manager\n");
        XCloseDisplay(display);
        return 1;
    }
    
    printf("Dialog manager initialized successfully\n");
    
    // Test message dialog
    printf("Testing message dialog...\n");
    DialogResult result = dialog_show_message(&dm, MESSAGE_INFO, "Test Info", "This is a test message dialog!");
    printf("Message dialog result: accepted=%d, button=%d\n", result.accepted, result.button_pressed);
    
    printf("Dialog tests completed. Cleaning up...\n");
    
    // Cleanup
    dialog_cleanup(&dm);
    XCloseDisplay(display);
    
    printf("Test completed successfully\n");
    return 0;
}
