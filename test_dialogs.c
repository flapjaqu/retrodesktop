#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include "retrowave/wm.h"

int main(int argc, char* argv[]) {
    printf("Testing RetroDesktop Dialog System...\n");
    
    // Initialize window manager
    WindowManager wm;
    if (!wm_init(&wm)) {
        fprintf(stderr, "Failed to initialize window manager\n");
        return 1;
    }
    
    printf("Window manager initialized successfully\n");
    
    // Test message dialog
    printf("Testing message dialog...\n");
    DialogResult result = wm_show_message_dialog(&wm, MESSAGE_INFO, "Test Info", "This is a test message dialog!");
    printf("Message dialog result: accepted=%d, button=%d\n", result.accepted, result.button_pressed);
    
    // Test file dialog
    printf("Testing file dialog...\n");
    result = wm_show_file_dialog(&wm, "Select File", "/home");
    printf("File dialog result: accepted=%d, button=%d\n", result.accepted, result.button_pressed);
    
    // Test color dialog
    printf("Testing color dialog...\n");
    result = wm_show_color_dialog(&wm, "Select Color", 0xFF0000); // Red
    printf("Color dialog result: accepted=%d, button=%d, color=0x%06lX\n", 
           result.accepted, result.button_pressed, result.color);
    
    // Test input dialog
    printf("Testing input dialog...\n");
    result = wm_show_input_dialog(&wm, "Input", "Enter your name:", "Test User");
    printf("Input dialog result: accepted=%d, button=%d, text=%s\n", 
           result.accepted, result.button_pressed, result.text_input ? result.text_input : "(null)");
    
    printf("Dialog tests completed. Cleaning up...\n");
    
    // Cleanup
    wm_cleanup(&wm);
    
    printf("Test completed successfully\n");
    return 0;
}
