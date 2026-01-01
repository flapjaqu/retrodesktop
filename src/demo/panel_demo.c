/**
 * Panel Demo Application
 * 
 * A simple demonstration of the panel system functionality.
 * This creates a minimal X11 application with a panel to test
 * various features without the full window manager.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "retrowave/panel.h"

// Demo configuration
#define DEMO_WIDTH 1024
#define DEMO_HEIGHT 768
#define DEMO_TITLE "Panel Demo"

// Global variables
Display *display;
Window root;
int screen;
Panel panel;
bool running = true;

// Demo windows
typedef struct {
    Window window;
    char *title;
    bool active;
    bool minimized;
} DemoWindow;

DemoWindow demo_windows[5];
int num_demo_windows = 0;

// Forward declarations
static void create_demo_window(const char *title, int x, int y, int w, int h);
static void handle_events(void);
static void cleanup(void);
static void on_task_click(Window window, void *userdata);
static void on_task_middle_click(Window window, void *userdata);
static void on_task_right_click(Window window, void *userdata);

int main(int argc, char *argv[]) {
    printf("RetroFusion Panel Demo\n");
    printf("=====================\n\n");
    
    // Initialize X11
    display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Failed to open X display\n");
        return 1;
    }
    
    screen = DefaultScreen(display);
    root = RootWindow(display, screen);
    
    // Create a simple window for the demo
    Window demo_win = XCreateSimpleWindow(display, root,
                                         0, 0, DEMO_WIDTH, DEMO_HEIGHT, 0,
                                         BlackPixel(display, screen),
                                         WhitePixel(display, screen));
    
    XStoreName(display, demo_win, DEMO_TITLE);
    XSelectInput(display, demo_win, StructureNotifyMask);
    XMapWindow(display, demo_win);
    
    // Wait for window to be mapped
    XEvent ev;
    do {
        XNextEvent(display, &ev);
    } while (ev.type != MapNotify);
    
    // Initialize panel
    if (!panel_init(&panel, display, screen, root, DEMO_WIDTH, DEMO_HEIGHT)) {
        fprintf(stderr, "Failed to initialize panel\n");
        XCloseDisplay(display);
        return 1;
    }
    
    // Configure panel
    panel.config.auto_hide = false;
    panel.config.show_clock = true;
    panel.config.show_window_icons = true;
    panel.config.height = 32;
    panel_update_geometry(&panel, DEMO_WIDTH, DEMO_HEIGHT);
    
    // Set callbacks
    panel.on_task_click = on_task_click;
    panel.on_task_middle_click = on_task_middle_click;
    panel.on_task_right_click = on_task_right_click;
    panel.userdata = NULL;
    
    printf("Panel initialized successfully\n");
    printf("Commands:\n");
    printf("  1-5: Create demo windows\n");
    printf("  q: Quit\n");
    printf("  h: Toggle panel auto-hide\n");
    printf("  t: Move panel to top\n");
    printf("  b: Move panel to bottom\n");
    printf("  l: Move panel to left\n");
    printf("  r: Move panel to right\n");
    printf("  c: Clear all windows\n");
    printf("\n");
    
    // Create some initial demo windows
    create_demo_window("Terminal", 100, 100, 600, 400);
    create_demo_window("File Manager", 150, 150, 500, 350);
    create_demo_window("Text Editor", 200, 200, 550, 450);
    
    // Main event loop
    while (running) {
        handle_events();
        
        // Update panel
        panel_update(&panel);
        
        // Small delay to prevent CPU spinning
        usleep(10000); // 10ms
    }
    
    cleanup();
    return 0;
}

static void create_demo_window(const char *title, int x, int y, int w, int h) {
    if (num_demo_windows >= 5) {
        printf("Maximum demo windows reached\n");
        return;
    }
    
    DemoWindow *dw = &demo_windows[num_demo_windows];
    
    // Create window
    dw->window = XCreateSimpleWindow(display, root, x, y, w, h, 2,
                                    BlackPixel(display, screen),
                                    WhitePixel(display, screen));
    
    dw->title = strdup(title);
    dw->active = false;
    dw->minimized = false;
    
    // Set window name
    XStoreName(display, dw->window, title);
    
    // Map window
    XMapWindow(display, dw->window);
    
    // Add to panel
    panel_add_task(&panel, dw->window, title);
    
    printf("Created window: %s\n", title);
    num_demo_windows++;
}

static void handle_events(void) {
    while (XPending(display)) {
        XEvent ev;
        XNextEvent(display, &ev);
        
        // Handle panel events
        if (panel.running && ev.xany.window == panel.window) {
            panel_handle_event(&panel, &ev);
            continue;
        }
        
        switch (ev.type) {
            case KeyPress: {
                KeySym keysym = XKeycodeToKeysym(display, ev.xkey.keycode, 0);
                char buffer[10];
                XLookupString(&ev.xkey, buffer, sizeof(buffer), &keysym, NULL);
                
                switch (buffer[0]) {
                    case '1':
                        create_demo_window("Web Browser", 50, 50, 700, 500);
                        break;
                    case '2':
                        create_demo_window("Music Player", 250, 250, 400, 300);
                        break;
                    case '3':
                        create_demo_window("Image Viewer", 300, 300, 450, 350);
                        break;
                    case '4':
                        create_demo_window("Calculator", 400, 400, 300, 200);
                        break;
                    case '5':
                        create_demo_window("Settings", 350, 350, 500, 400);
                        break;
                    case 'q':
                        running = false;
                        break;
                    case 'h':
                        panel.config.auto_hide = !panel.config.auto_hide;
                        printf("Auto-hide %s\n", panel.config.auto_hide ? "enabled" : "disabled");
                        break;
                    case 't':
                        panel_set_position(&panel, PANEL_POSITION_TOP);
                        printf("Panel moved to top\n");
                        break;
                    case 'b':
                        panel_set_position(&panel, PANEL_POSITION_BOTTOM);
                        printf("Panel moved to bottom\n");
                        break;
                    case 'l':
                        panel_set_position(&panel, PANEL_POSITION_LEFT);
                        printf("Panel moved to left\n");
                        break;
                    case 'r':
                        panel_set_position(&panel, PANEL_POSITION_RIGHT);
                        printf("Panel moved to right\n");
                        break;
                    case 'c':
                        // Clear all windows
                        for (int i = 0; i < num_demo_windows; i++) {
                            panel_remove_task(&panel, demo_windows[i].window);
                            XDestroyWindow(display, demo_windows[i].window);
                            free(demo_windows[i].title);
                        }
                        num_demo_windows = 0;
                        printf("Cleared all windows\n");
                        break;
                }
                break;
            }
            
            case ButtonPress:
                // Find which demo window was clicked
                for (int i = 0; i < num_demo_windows; i++) {
                    if (demo_windows[i].window == ev.xbutton.window) {
                        // Update active state
                        for (int j = 0; j < num_demo_windows; j++) {
                            demo_windows[j].active = false;
                            panel_set_task_active(&panel, demo_windows[j].window, false);
                        }
                        demo_windows[i].active = true;
                        panel_set_task_active(&panel, demo_windows[i].window, true);
                        
                        // Raise window
                        XRaiseWindow(display, demo_windows[i].window);
                        printf("Activated window: %s\n", demo_windows[i].title);
                        break;
                    }
                }
                break;
        }
    }
}

static void cleanup(void) {
    printf("\nCleaning up...\n");
    
    // Remove all tasks
    for (int i = 0; i < num_demo_windows; i++) {
        panel_remove_task(&panel, demo_windows[i].window);
        XDestroyWindow(display, demo_windows[i].window);
        free(demo_windows[i].title);
    }
    
    // Clean up panel
    panel_cleanup(&panel);
    
    // Close display
    XCloseDisplay(display);
    
    printf("Cleanup complete\n");
}

// Callback implementations

static void on_task_click(Window window, void *userdata) {
    // Find the window and activate it
    for (int i = 0; i < num_demo_windows; i++) {
        if (demo_windows[i].window == window) {
            // Clear all active states
            for (int j = 0; j < num_demo_windows; j++) {
                demo_windows[j].active = false;
                panel_set_task_active(&panel, demo_windows[j].window, false);
            }
            
            // Set new active window
            demo_windows[i].active = true;
            panel_set_task_active(&panel, window, true);
            
            // If minimized, restore it
            if (demo_windows[i].minimized) {
                demo_windows[i].minimized = false;
                panel_set_task_minimized(&panel, window, false);
                XMapWindow(display, window);
            }
            
            // Raise and focus the window
            XRaiseWindow(display, window);
            XSetInputFocus(display, window, RevertToParent, CurrentTime);
            
            printf("Activated window: %s\n", demo_windows[i].title);
            break;
        }
    }
}

static void on_task_middle_click(Window window, void *userdata) {
    // Close the window
    for (int i = 0; i < num_demo_windows; i++) {
        if (demo_windows[i].window == window) {
            printf("Closed window: %s\n", demo_windows[i].title);
            
            panel_remove_task(&panel, window);
            XDestroyWindow(display, window);
            free(demo_windows[i].title);
            
            // Shift remaining windows
            for (int j = i; j < num_demo_windows - 1; j++) {
                demo_windows[j] = demo_windows[j + 1];
            }
            num_demo_windows--;
            break;
        }
    }
}

static void on_task_right_click(Window window, void *userdata) {
    // Minimize/restore the window
    for (int i = 0; i < num_demo_windows; i++) {
        if (demo_windows[i].window == window) {
            demo_windows[i].minimized = !demo_windows[i].minimized;
            panel_set_task_minimized(&panel, window, demo_windows[i].minimized);
            
            if (demo_windows[i].minimized) {
                XUnmapWindow(display, window);
                printf("Minimized window: %s\n", demo_windows[i].title);
            } else {
                XMapWindow(display, window);
                printf("Restored window: %s\n", demo_windows[i].title);
            }
            break;
        }
    }
}
