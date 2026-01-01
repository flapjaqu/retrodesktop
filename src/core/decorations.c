#include "retrowave/decorations.h"
#include "retrowave/theme.h"
#include "retrowave/icons.h"
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Initialize theme system
static bool theme_initialized = false;

// Initialize theme if not already done
static void ensure_theme_initialized(void) {
    if (!theme_initialized) {
        theme_init_defaults();
        theme_initialized = true;
    }
}

// Constants for window decorations
#define TITLEBAR_HEIGHT 28
#define BORDER_WIDTH 3
#define BUTTON_SIZE 24
#define BUTTON_PADDING 5

// Retro color palette (RGB)
#define COLOR_TITLE_ACTIVE 0x2A1A4A    // Deep purple
#define COLOR_TITLE_INACTIVE 0x2D2D5E  // Dark blue
#define COLOR_BORDER 0x4B0082          // Indigo
#define COLOR_TITLE_TEXT 0x00FF7F      // Spring green
#define COLOR_BUTTON_NORMAL 0x483D8B   // Dark slate blue
#define COLOR_BUTTON_HOVER 0x6A5ACD    // Slate blue
#define COLOR_BUTTON_ACTIVE 0x9370DB   // Medium purple
#define COLOR_BUTTON_CLOSE 0x8B0000    // Dark red
#define COLOR_BUTTON_CLOSE_HOVER 0xFF0000 // Bright red
#define COLOR_BUTTON_CLOSE_ACTIVE 0x8B0000 // Dark red

// Draw a colored rectangle with a 3D bevel effect
static void draw_rect(Display *dpy, Window win, unsigned long color, int x, int y, 
                     unsigned int width, unsigned int height, bool pressed) {
    GC gc = XCreateGC(dpy, win, 0, NULL);
    
    // Main fill
    XSetForeground(dpy, gc, color);
    XFillRectangle(dpy, win, gc, x, y, width, height);
    
    // 3D bevel effect
    if (pressed) {
        XSetForeground(dpy, gc, 0x000000); // Dark shadow
        XDrawLine(dpy, win, gc, x, y, x + width-1, y); // Top
        XDrawLine(dpy, win, gc, x, y, x, y + height-1); // Left
        
        XSetForeground(dpy, gc, 0xFFFFFF); // Highlight
        XDrawLine(dpy, win, gc, x+1, y + height-1, x + width-1, y + height-1); // Bottom
        XDrawLine(dpy, win, gc, x + width-1, y+1, x + width-1, y + height-1); // Right
    } else {
        XSetForeground(dpy, gc, 0xFFFFFF); // Highlight
        XDrawLine(dpy, win, gc, x, y, x + width-1, y); // Top
        XDrawLine(dpy, win, gc, x, y, x, y + height-1); // Left
        
        XSetForeground(dpy, gc, 0x000000); // Dark shadow
        XDrawLine(dpy, win, gc, x+1, y + height-1, x + width-1, y + height-1); // Bottom
        XDrawLine(dpy, win, gc, x + width-1, y+1, x + width-1, y + height-1); // Right
    }
    
    XFreeGC(dpy, gc);
}

// Draw window title with retro font
static void draw_window_title(Display *dpy, Window win, const char *title, int width, bool active) {
    GC gc = XCreateGC(dpy, win, 0, NULL);
    XFontStruct *font = XLoadQueryFont(dpy, "9x15");
    
    if (font) {
        XSetFont(dpy, gc, font->fid);
        XSetForeground(dpy, gc, active ? COLOR_TITLE_TEXT : 0x888888);
        
        // Center the title
        int x = (width - XTextWidth(font, title, strlen(title))) / 2;
        XDrawString(dpy, win, gc, x > 10 ? x : 10, TITLEBAR_HEIGHT - 8, title, strlen(title));
        XFreeFont(dpy, font);
    }
    
    XFreeGC(dpy, gc);
}

// Draw a window control button with retro style
static void draw_window_button(Display *dpy, Window win, const char *symbol, 
                              int x, int y, int size, bool hover, bool active, 
                              bool is_close) {
    // Button background
    unsigned long bg_color;
    if (is_close) {
        bg_color = hover ? COLOR_BUTTON_CLOSE_HOVER : 
                  (active ? COLOR_BUTTON_CLOSE_ACTIVE : COLOR_BUTTON_CLOSE);
    } else {
        bg_color = hover ? COLOR_BUTTON_HOVER : 
                  (active ? COLOR_BUTTON_ACTIVE : COLOR_BUTTON_NORMAL);
    }
    
    draw_rect(dpy, win, bg_color, x, y, size, size, active);
    
    // Draw button symbol
    GC gc = XCreateGC(dpy, win, 0, NULL);
    XSetForeground(dpy, gc, 0xFFFFFF); // White text
    
    if (strcmp(symbol, "X") == 0) {
        // Close button (X)
        XDrawLine(dpy, win, gc, x+6, y+6, x+size-6, y+size-6);
        XDrawLine(dpy, win, gc, x+size-6, y+6, x+6, y+size-6);
    } else if (strcmp(symbol, "_") == 0) {
        // Minimize button (_)
        XDrawLine(dpy, win, gc, x+6, y+size-8, x+size-6, y+size-8);
    } else if (strcmp(symbol, "□") == 0) {
        // Maximize button (□)
        XDrawRectangle(dpy, win, gc, x+6, y+6, size-12, size-12);
    }
    
    XFreeGC(dpy, gc);
}

// Draw a simple '-' for the minimize button
static void draw_minimize_button(Display *dpy, Window win, int size) {
    GC gc = XCreateGC(dpy, win, 0, NULL);
    XSetForeground(dpy, gc, 0xFFFFFF);
    XDrawLine(dpy, win, gc, 4, size/2, size-4, size/2);
    XFreeGC(dpy, gc);
}

// Draw a simple 'X' for the close button
static void draw_close_button(Display *dpy, Window win, int size) {
    GC gc = XCreateGC(dpy, win, 0, NULL);
    XSetForeground(dpy, gc, 0xFFFFFF);
    XDrawLine(dpy, win, gc, 4, 4, size-4, size-4);
    XDrawLine(dpy, win, gc, 4, size-4, size-4, 4);
    XFreeGC(dpy, gc);
}

// Draw a simple '[]' for the maximize button
static void draw_maximize_button(Display *dpy, Window win, int size) {
    GC gc = XCreateGC(dpy, win, 0, NULL);
    XSetForeground(dpy, gc, 0xFFFFFF);
    XDrawRectangle(dpy, win, gc, 4, 4, size-8, size-8);
    XFreeGC(dpy, gc);
}

// Create window decorations with retro styling
WindowFrame* create_window_frame(Display *dpy, Window client_win, const char *title, DecorStyle style) {
    ensure_theme_initialized();
    
    // Get window attributes to determine size and position
    XWindowAttributes win_attr;
    XGetWindowAttributes(dpy, client_win, &win_attr);
    
    // Calculate frame dimensions with room for borders and titlebar
    unsigned int frame_width = win_attr.width + (BORDER_WIDTH * 2);
    unsigned int frame_height = win_attr.height + TITLEBAR_HEIGHT + BORDER_WIDTH;
    
    // Create the frame window with retro styling
    Window frame = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy),
                                     win_attr.x - BORDER_WIDTH, 
                                     win_attr.y - TITLEBAR_HEIGHT,
                                     frame_width, frame_height,
                                     BORDER_WIDTH,
                                     COLOR_BORDER,  // Border color
                                     COLOR_TITLE_INACTIVE); // Background color
    
    // Create title bar with gradient effect
    Window titlebar = XCreateSimpleWindow(dpy, frame,
                                        0, 0, frame_width, TITLEBAR_HEIGHT,
                                        0, 0, COLOR_TITLE_INACTIVE);
    
    // Create control buttons with retro styling
    Window buttons[3];
    int button_x = frame_width - (BUTTON_SIZE + BUTTON_PADDING) * 3 - 5; // 5px padding from right
    
    // Create icon area for window type
    Window icon_area = XCreateSimpleWindow(dpy, titlebar,
                                         5, (TITLEBAR_HEIGHT - BUTTON_SIZE) / 2,
                                         BUTTON_SIZE, BUTTON_SIZE, 0,
                                         0, COLOR_TITLE_INACTIVE);
    
    // Close button (X)
    buttons[0] = XCreateSimpleWindow(dpy, titlebar,
                                   button_x, (TITLEBAR_HEIGHT - BUTTON_SIZE) / 2,
                                   BUTTON_SIZE, BUTTON_SIZE, 1, // 1px border for 3D effect
                                   0, COLOR_BUTTON_CLOSE);
    
    // Maximize button (□)
    button_x += BUTTON_SIZE + BUTTON_PADDING;
    buttons[1] = XCreateSimpleWindow(dpy, titlebar,
                                   button_x, (TITLEBAR_HEIGHT - BUTTON_SIZE) / 2,
                                   BUTTON_SIZE, BUTTON_SIZE, 1,
                                   0, COLOR_BUTTON_NORMAL);
    
    // Minimize button (_)
    button_x += BUTTON_SIZE + BUTTON_PADDING;
    buttons[2] = XCreateSimpleWindow(dpy, titlebar,
                                   button_x, (TITLEBAR_HEIGHT - BUTTON_SIZE) / 2,
                                   BUTTON_SIZE, BUTTON_SIZE, 1,
                                   0, COLOR_BUTTON_NORMAL);
    
    // Select events for the frame
    XSelectInput(dpy, frame, SubstructureRedirectMask | SubstructureNotifyMask | 
                            ButtonPressMask | ButtonReleaseMask | 
                            PointerMotionMask | EnterWindowMask | 
                            LeaveWindowMask | ExposureMask | FocusChangeMask);
    
    // Select events for the title bar and buttons
    XSelectInput(dpy, titlebar, ButtonPressMask | ButtonReleaseMask | 
                               PointerMotionMask | ExposureMask |
                               Button1MotionMask);
    
    // Set up button events
    for (int i = 0; i < 3; i++) {
        XSelectInput(dpy, buttons[i], ButtonPressMask | ButtonReleaseMask |
                                    EnterWindowMask | LeaveWindowMask |
                                    ExposureMask);
        // Set window background pixel to match button color
        XSetWindowBackground(dpy, buttons[i], 
                           i == 0 ? COLOR_BUTTON_CLOSE : COLOR_BUTTON_NORMAL);
    }
    
    // Create the frame structure
    WindowFrame *frame_data = calloc(1, sizeof(WindowFrame));
    frame_data->frame = frame;
    frame_data->window = client_win;
    frame_data->titlebar = titlebar;
    memcpy(frame_data->buttons, buttons, sizeof(buttons));
    frame_data->x = win_attr.x - BORDER_WIDTH;
    frame_data->y = win_attr.y - TITLEBAR_HEIGHT;
    frame_data->width = frame_width;
    frame_data->height = frame_height;
    frame_data->focused = false;
    
    // Set window class and name for the frame
    XClassHint class_hint = {
        .res_name = "retro_frame",
        .res_class = "RetroFrame"
    };
    XSetClassHint(dpy, frame, &class_hint);
    
    // Set window manager protocols
    Atom wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, frame, &wm_delete, 1);
    
    // Set window title
    XStoreName(dpy, frame, title);
    
    // Set window hints
    XSizeHints size_hints;
    size_hints.flags = PPosition | PSize | PMinSize | PMaxSize;
    size_hints.x = frame_data->x;
    size_hints.y = frame_data->y;
    size_hints.width = frame_data->width;
    size_hints.height = frame_data->height;
    size_hints.min_width = 200;  // Minimum window width
    size_hints.min_height = 150; // Minimum window height
    XSetWMNormalHints(dpy, frame, &size_hints);
    
    // Set window manager hints
    XWMHints wm_hints;
    wm_hints.flags = InputHint | StateHint;
    wm_hints.input = True;
    wm_hints.initial_state = NormalState;
    XSetWMHints(dpy, frame, &wm_hints);
    
    // Map the windows
    XMapWindow(dpy, frame);
    XMapWindow(dpy, titlebar);
    XMapSubwindows(dpy, titlebar);
    
    // Set the frame window as the window group leader
    XSetTransientForHint(dpy, frame, client_win);
    
    // Configure the client window to receive input
    XSetWindowAttributes attr;
    attr.event_mask = StructureNotifyMask | KeyPressMask | KeyReleaseMask |
                     ButtonPressMask | ButtonReleaseMask |
                     PointerMotionMask | EnterWindowMask | LeaveWindowMask |
                     FocusChangeMask | PropertyChangeMask | ExposureMask;
    XChangeWindowAttributes(dpy, client_win, CWEventMask, &attr);
    
    // Reparent the client window
    XReparentWindow(dpy, client_win, frame, BORDER_WIDTH, TITLEBAR_HEIGHT);
    
    // Map the client window if it was mapped before reparenting
    if (win_attr.map_state == IsViewable) {
        XMapWindow(dpy, client_win);
    }
    
    // Initial rendering of the frame
    update_window_frame(frame_data);
    
    // Set input focus to the client window
    XSetInputFocus(dpy, client_win, RevertToPointerRoot, CurrentTime);
    
    return frame_data;
}

// Update window decorations with retro styling
void update_window_frame(WindowFrame *frame) {
    if (!frame) return;
    
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) return;
    
    // Update title bar with gradient effect
    if (frame->titlebar != None) {
        XSetWindowBackground(dpy, frame->titlebar, 
                            frame->focused ? COLOR_TITLE_ACTIVE : COLOR_TITLE_INACTIVE);
        XClearWindow(dpy, frame->titlebar);
    }
    
    // Draw buttons with hover/active states
    for (int i = 0; i < 3; i++) {
        Window win = frame->buttons[i];
        if (win == None) continue;
        
        // Clear button area
        XClearWindow(dpy, win);
        
        // Draw button based on type
        if (i == 0) {
            // Close button (X)
            draw_window_button(dpy, win, "X", 0, 0, BUTTON_SIZE, false, false, true);
        } else if (i == 1) {
            // Maximize button (□)
            draw_window_button(dpy, win, "□", 0, 0, BUTTON_SIZE, false, false, false);
        } else {
            // Minimize button (_)
            draw_window_button(dpy, win, "_", 0, 0, BUTTON_SIZE, false, false, false);
        }
    }
    
    // Draw a subtle 3D border around the window
    GC gc = XCreateGC(dpy, frame->frame, 0, NULL);
    
    // Outer border (dark)
    XSetForeground(dpy, gc, 0x000000);
    XDrawRectangle(dpy, frame->frame, gc, 0, 0, frame->width-1, frame->height-1);
    
    // Inner border (highlight)
    XSetForeground(dpy, gc, 0x666666);
    XDrawRectangle(dpy, frame->frame, gc, 1, 1, frame->width-3, frame->height-3);
    
    // Draw a subtle pattern on the titlebar for retro effect
    if (frame->focused) {
        XSetForeground(dpy, gc, 0x3A2D5A); // Slightly lighter than titlebar
        for (int y = 0; y < 2; y++) {
            for (int x = y % 2; x < frame->width; x += 2) {
                XDrawPoint(dpy, frame->titlebar, gc, x, y);
            }
        }
    }
    
    XFreeGC(dpy, gc);
    
    // Flush the output buffer
    XFlush(dpy);
}

// Destroy window decorations
void destroy_window_frame(Display *dpy, WindowFrame *frame) {
    if (!frame) return;
    
    // Unmap and destroy all windows
    XUnmapWindow(dpy, frame->frame);
    
    // Destroy windows in reverse order
    for (int i = 0; i < 3; i++) {
        if (frame->buttons[i] != None) {
            XDestroyWindow(dpy, frame->buttons[i]);
        }
    }
    
    if (frame->titlebar != None) {
        XDestroyWindow(dpy, frame->titlebar);
    }
    XDestroyWindow(dpy, frame->frame);
    
    free(frame);
}

// Handle events for window decorations
void handle_decoration_event(Display *dpy, XEvent *ev, WindowFrame *frame) {
    if (!frame) return;
    
    ensure_theme_initialized();
    Theme *theme = theme_get_current();
    
    switch (ev->type) {
        case EnterNotify:
            // Handle button hover effects
            for (int i = 0; i < 3; i++) {
                if (ev->xany.window == frame->buttons[i]) {
                    theme_draw_button(dpy, frame->buttons[i], theme, i, true);
                    XFlush(dpy);
                    break;
                }
            }
            break;
            
        case LeaveNotify:
            // Reset button appearance
            for (int i = 0; i < 3; i++) {
                if (ev->xany.window == frame->buttons[i]) {
                    theme_draw_button(dpy, frame->buttons[i], theme, i, false);
                    XFlush(dpy);
                    break;
                }
            }
            break;
            
        case ButtonPress:
            // Handle button clicks
            for (int i = 0; i < 3; i++) {
                if (ev->xbutton.window == frame->buttons[i]) {
                    switch (i) {
                        case 0: // Minimize
                            XIconifyWindow(dpy, frame->frame, DefaultScreen(dpy));
                            break;
                            
                        case 1: // Maximize (toggle)
                            // Simple maximize toggle - for now just send maximize message
                            {
                                XEvent ev;
                                ev.type = ClientMessage;
                                ev.xclient.window = frame->window;
                                ev.xclient.message_type = XInternAtom(dpy, "_NET_WM_STATE", False);
                                ev.xclient.format = 32;
                                ev.xclient.data.l[0] = 2; // toggle
                                ev.xclient.data.l[1] = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
                                ev.xclient.data.l[2] = XInternAtom(dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
                                ev.xclient.data.l[3] = 0;
                                ev.xclient.data.l[4] = 0;
                                XSendEvent(dpy, RootWindow(dpy, DefaultScreen(dpy)), 
                                           False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
                            }
                            break;
                            
                        case 2: // Close
                            XEvent ev;
                            ev.xclient.type = ClientMessage;
                            ev.xclient.window = frame->window;
                            ev.xclient.message_type = XInternAtom(dpy, "WM_PROTOCOLS", True);
                            ev.xclient.format = 32;
                            ev.xclient.data.l[0] = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
                            ev.xclient.data.l[1] = CurrentTime;
                            
                            XSendEvent(dpy, frame->window, False, NoEventMask, &ev);
                            break;
                    }
                    break;
                }
            }
            break;
    }
}
