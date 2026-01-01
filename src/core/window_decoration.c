// src/core/window_decoration.c
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xft/Xft.h>
#include <string.h>
#include "retrowave/wm.h"
#include "retrowave/theme.h"

// Create window decorations (titlebar, borders, buttons)
void create_window_decoration(WindowManager *wm, WindowFrame *frame) {
    if (!wm || !frame) return;
    
    Display *dpy = wm->display;
    Window win = frame->window;
    
    // Get window attributes
    XWindowAttributes attr;
    XGetWindowAttributes(dpy, win, &attr);
    
    // Create the frame window
    frame->frame = XCreateSimpleWindow(dpy, wm->root,
                                     attr.x - BORDER_WIDTH,
                                     attr.y - TITLEBAR_HEIGHT - BORDER_WIDTH,
                                     attr.width + 2 * BORDER_WIDTH,
                                     attr.height + TITLEBAR_HEIGHT + 2 * BORDER_WIDTH,
                                     BORDER_WIDTH,
                                     wm->theme.border_color,
                                     wm->theme.bg_color);
    
    // Create the titlebar
    frame->titlebar = XCreateSimpleWindow(dpy, frame->frame,
                                        0, 0,
                                        attr.width, TITLEBAR_HEIGHT,
                                        0,
                                        wm->theme.titlebar_inactive_bg,
                                        wm->theme.titlebar_inactive_bg);
    
    // Create window control buttons
    create_window_buttons(wm, frame);
    
    // Reparent the window into our frame
    XReparentWindow(dpy, win, frame->frame, 0, TITLEBAR_HEIGHT);
    
    // Select events for the frame and titlebar
    XSelectInput(dpy, frame->frame, SubstructureRedirectMask | SubstructureNotifyMask);
    XSelectInput(dpy, frame->titlebar, ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
    
    // Map the frame and titlebar
    XMapWindow(dpy, frame->frame);
    XMapWindow(dpy, frame->titlebar);
    
    // Set window properties for EWMH compliance
    set_ewmh_properties(wm, frame);
}

// Create window control buttons (minimize, maximize, close)
static void create_window_buttons(WindowManager *wm, WindowFrame *frame) {
    if (!wm || !frame) return;
    
    Display *dpy = wm->display;
    int button_size = TITLEBAR_HEIGHT - 4; // Slightly smaller than titlebar
    int x = frame->width - (button_size + 4) * 3; // Position from right
    
    // Close button (X)
    frame->buttons[2] = XCreateSimpleWindow(dpy, frame->titlebar,
                                          x, 2,
                                          button_size, button_size,
                                          1,
                                          wm->theme.title_button_border,
                                          wm->theme.close_button_bg);
    
    // Maximize button (□)
    frame->buttons[1] = XCreateSimpleWindow(dpy, frame->titlebar,
                                          x + button_size + 4, 2,
                                          button_size, button_size,
                                          1,
                                          wm->theme.title_button_border,
                                          wm->theme.maximize_button_bg);    
    // Minimize button (_)
    frame->buttons[0] = XCreateSimpleWindow(dpy, frame->titlebar,
                                          x + (button_size + 4) * 2, 2,
                                          button_size, button_size,
                                          1,
                                          wm->theme.title_button_border,
                                          wm->theme.minimize_button_bg);
    
    // Select events for buttons
    for (int i = 0; i < 3; i++) {
        XSelectInput(dpy, frame->buttons[i], ButtonPressMask | ButtonReleaseMask | ExposureMask);
        XMapWindow(dpy, frame->buttons[i]);
    }
}

// Set EWMH (Extended Window Manager Hints) properties
static void set_ewmh_properties(WindowManager *wm, WindowFrame *frame) {
    if (!wm || !frame) return;
    
    Atom net_wm_name = XInternAtom(wm->display, "_NET_WM_NAME", False);
    Atom utf8_string = XInternAtom(wm->display, "UTF8_STRING", False);
    
    // Set window title
    if (net_wm_name != None) {
        XChangeProperty(wm->display, frame->window, net_wm_name, utf8_string, 8,
                       PropModeReplace, (unsigned char *)"RetroFusion Window", 17);
    }
    
    // Set window type
    Atom net_wm_window_type = XInternAtom(wm->display, "_NET_WM_WINDOW_TYPE", False);
    Atom net_wm_window_type_normal = XInternAtom(wm->display, "_NET_WM_WINDOW_TYPE_NORMAL", False);
    
    if (net_wm_window_type != None) {
        XChangeProperty(wm->display, frame->window, net_wm_window_type, XA_ATOM, 32,
                       PropModeReplace, (unsigned char *)&net_wm_window_type_normal, 1);
    }
}

// Update window title
void update_window_title(WindowManager *wm, WindowFrame *frame) {
    if (!wm || !frame) return;
    
    // Get window name
    char *name = NULL;
    XFetchName(wm->display, frame->window, &name);
    
    if (name) {
        // Draw title text using Xft for anti-aliased text
        XftDraw *draw = XftDrawCreate(wm->display, frame->titlebar,
                                     DefaultVisual(wm->display, DefaultScreen(wm->display)),
                                     DefaultColormap(wm->display, DefaultScreen(wm->display)));
        
        if (draw) {
            // Clear the titlebar
            XClearWindow(wm->display, frame->titlebar);
            
            // Set up font and color
            XftColor color;
            XftColorAllocName(wm->display, DefaultVisual(wm->display, DefaultScreen(wm->display)),
                            DefaultColormap(wm->display, DefaultScreen(wm->display)),
                            frame->focused ? "#000000" : "#888888",
                            &color);
            
            XftFont *font = XftFontOpenName(wm->display, DefaultScreen(wm->display),
                                          "monospace-10");
            
            if (font) {
                // Draw the title
                XftDrawStringUtf8(draw, &color, font,
                                10, TITLEBAR_HEIGHT / 2 + 4, // Position text in the middle of the titlebar
                                (FcChar8 *)name, strlen(name));
                
                XftFontClose(wm->display, font);
            }
            
            XftColorFree(wm->display, DefaultVisual(wm->display, DefaultScreen(wm->display)),
                        DefaultColormap(wm->display, DefaultScreen(wm->display)), &color);
            XftDrawDestroy(draw);
        }
        
        XFree(name);
    }
}
