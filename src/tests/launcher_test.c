/**
 * Launcher Test Program
 * 
 * Tests the application launcher functionality
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "retrowave/launcher.h"

// Test configuration
#define TEST_WIDTH 600
#define TEST_HEIGHT 400

// Global variables
static Display *display = NULL;
static Window root = 0;
static int screen = 0;
static Launcher launcher;
static bool running = true;

// Forward declarations
static void handle_events(void);
static void on_app_launch(DesktopEntry *app, void *userdata);
static void on_launcher_close(void *userdata);

int main(int argc, char *argv[]) {
    printf("RetroFusion Launcher Test\n");
    printf("========================\n\n");
    
    // Initialize X11
    display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Failed to open X display\n");
        return 1;
    }
    
    screen = DefaultScreen(display);
    root = RootWindow(display, screen);
    
    // Initialize launcher
    if (!launcher_init(&launcher, display, screen, root)) {
        fprintf(stderr, "Failed to initialize launcher\n");
        XCloseDisplay(display);
        return 1;
    }
    
    // Set callbacks
    launcher_set_callbacks(&launcher, on_app_launch, on_launcher_close, NULL);
    
    printf("Launcher initialized successfully\n");
    printf("Commands:\n");
    printf("  Alt+F1: Toggle launcher\n");
    printf("  Esc: Hide launcher\n");
    printf("  Arrow keys: Navigate\n");
    printf("  Enter: Launch selected app\n");
    printf("  Type: Search applications\n");
    printf("  q: Quit test\n");
    printf("\n");
    
    // Show launcher initially
    launcher_show(&launcher);
    
    // Main event loop
    while (running) {
        handle_events();
        launcher_update(&launcher);
        usleep(10000); // 10ms delay
    }
    
    // Cleanup
    launcher_cleanup(&launcher);
    XCloseDisplay(display);
    
    printf("\nTest complete\n");
    return 0;
}

static void handle_events(void) {
    while (XPending(display)) {
        XEvent ev;
        XNextEvent(display, &ev);
        
        // Handle launcher events
        launcher_handle_event(&launcher, &ev);
        
        // Handle global events
        switch (ev.type) {
            case KeyPress: {
                KeySym keysym = XKeycodeToKeysym(display, ev.xkey.keycode, 0);
                
                if (keysym == XK_F1 && ev.xkey.state & Mod1Mask) {
                    // Alt+F1 - Toggle launcher
                    launcher_toggle(&launcher);
                } else if (keysym == XK_q) {
                    running = false;
                }
                break;
            }
        }
    }
}

static void on_app_launch(DesktopEntry *app, void *userdata) {
    (void)userdata;
    printf("Launched: %s\n", app->name);
}

static void on_launcher_close(void *userdata) {
    (void)userdata;
    printf("Launcher closed\n");
}
