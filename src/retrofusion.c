// src/retrofusion.c
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main() {
    Display* display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Cannot open display\n");
        return 1;
    }

    int screen = DefaultScreen(display);
    Window root = RootWindow(display, screen);
    
    // Get screen dimensions
    int screen_width = DisplayWidth(display, screen);
    int screen_height = DisplayHeight(display, screen);
    
    // Create a simple window
    Window window = XCreateSimpleWindow(display, root, 
                                      0, 0, 
                                      screen_width, screen_height, 
                                      0, 
                                      BlackPixel(display, screen), 
                                      WhitePixel(display, screen));

    // Set window properties
    XSetWindowAttributes attrs;
    attrs.override_redirect = True;  // Bypass window manager
    XChangeWindowAttributes(display, window, CWOverrideRedirect, &attrs);
    
    // Set fullscreen hint
    Atom wm_state = XInternAtom(display, "_NET_WM_STATE", False);
    Atom fullscreen = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
    
    XEvent xev;
    memset(&xev, 0, sizeof(xev));
    xev.type = ClientMessage;
    xev.xclient.window = window;
    xev.xclient.message_type = wm_state;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = 1;  // _NET_WM_STATE_ADD
    xev.xclient.data.l[1] = fullscreen;
    xev.xclient.data.l[2] = 0;

    // Map the window
    XMapWindow(display, window);
    XFlush(display);
    
    // Send the fullscreen event
    XSendEvent(display, root, False,
              SubstructureRedirectMask | SubstructureNotifyMask,
              &xev);
    XFlush(display);

    // Start the window manager in a child process
    pid_t pid = fork();
    if (pid == 0) {
        // Child process - start the window manager
        char *wm_command = "./retrowave_wm";  // Update this path if needed
        char *args[] = {wm_command, NULL};
        execvp(wm_command, args);
        perror("Failed to start window manager");
        exit(1);
    } else if (pid < 0) {
        perror("Failed to fork");
        return 1;
    }

    // Main event loop
    XEvent event;
    while (1) {
        XNextEvent(display, &event);
        // Basic event handling
        switch (event.type) {
            case KeyPress:
                if (event.xkey.keycode == 9) {  // Escape key
                    XCloseDisplay(display);
                    return 0;
                }
                break;
        }
    }

    XCloseDisplay(display);
    return 0;
}

