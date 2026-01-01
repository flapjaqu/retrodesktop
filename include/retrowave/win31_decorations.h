#ifndef RETROWAVE_WIN31_DECORATIONS_H
#define RETROWAVE_WIN31_DECORATIONS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Initialize decoration system
void win31_decorations_init(Display *dpy, Window root, int screen, 
                            int screen_width, int screen_height);

// Cleanup decoration system
void win31_decorations_cleanup(void);

// Create/destroy frames
Window win31_create_frame(Window client);
void win31_destroy_frame(Window client);

// Event handling
bool win31_decorations_handle_event(XEvent *ev);

// Focus management
void win31_set_focus(Window client);

// Title updates
void win31_update_title(Window client);

// Frame/client lookups
Window win31_get_frame(Window client);
Window win31_get_client(Window frame);

#endif // RETROWAVE_WIN31_DECORATIONS_H
