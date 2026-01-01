#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <stdbool.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "retrowave/wm.h"

static WindowManager wm;
static bool running = true;

static void handle_signal(int sig) {
    printf("Received signal %d, shutting down...\n", sig);
    running = false;
}

int main(int argc, char *argv[]) {
    printf("RetroFusion Desktop Environment starting...\n");
    
    // Set up signal handlers
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    // Test X11 connection
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Failed to open X display\n");
        fprintf(stderr, "Make sure you're running in an X session or use Xvfb for testing\n");
        return 1;
    }
    
    printf("Successfully connected to X server\n");
    printf("Vendor: %s\n", ServerVendor(dpy));
    printf("Protocol: %d.%d\n", ProtocolVersion(dpy), XProtocolRevision(dpy));
    printf("Screen count: %d\n", ScreenCount(dpy));
    
    // Initialize window manager
    if (!wm_init(&wm)) {
        fprintf(stderr, "Failed to initialize window manager\n");
        XCloseDisplay(dpy);
        return 1;
    }
    
    printf("Window manager initialized successfully\n");
    printf("Press Ctrl+C to exit...\n");
    
    // Run the window manager event loop
    wm_run(&wm);
    
    // Cleanup
    printf("Cleaning up...\n");
    wm_cleanup(&wm);
    XCloseDisplay(dpy);
    printf("RetroFusion DE exited successfully\n");
    
    return 0;
}
