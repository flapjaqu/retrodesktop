#ifndef RETROWAVE_DECORATIONS_H
#define RETROWAVE_DECORATIONS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Window decoration styles
typedef enum {
    DECOR_NONE = 0,
    DECOR_TITLEBAR = 1 << 0,
    DECOR_BORDER = 1 << 1,
    DECOR_MINIMIZE = 1 << 2,
    DECOR_MAXIMIZE = 1 << 3,
    DECOR_CLOSE = 1 << 4,
    DECOR_ALL = DECOR_TITLEBAR | DECOR_BORDER | DECOR_MINIMIZE | DECOR_MAXIMIZE | DECOR_CLOSE
} DecorStyle;

// Window decoration structure
typedef struct {
    Display *display;       // X11 display connection
    Window frame;           // The actual frame window
    Window window;          // The client window
    Window titlebar;        // Titlebar window
    Window buttons[3];      // Minimize, Maximize, Close
    
    int x, y;               // Position
    unsigned int width;     // Width
    unsigned int height;    // Height
    
    char *title;            // Window title
    bool focused;           // Has focus
    DecorStyle style;       // Decoration style
    
    // Button state tracking
    int hover_button;        // Currently hovered button (0=none, 1=minimize, 2=maximize, 3=close)
    int active_button;       // Currently active button
    bool is_moving;         // Window is being moved
    
    // Maximize state tracking
    bool is_maximized;      // Window is maximized
    XWindowAttributes orig_attrs;  // Original window geometry
} WindowFrame;

// Create window decorations
WindowFrame* create_window_frame(Display *dpy, Window win, const char *title, DecorStyle style);

// Update window decorations
void update_window_frame(WindowFrame *frame);

// Destroy window decorations
void destroy_window_frame(Display *dpy, WindowFrame *frame);

// Handle events for window decorations
void handle_decoration_event(Display *dpy, XEvent *ev, WindowFrame *frame);

#endif // RETROWAVE_DECORATIONS_H
