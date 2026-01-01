// Win3.1 Window Decorations - Complete window frame with 3-mode maximize
#include "retrowave/win31_decorations.h"
#include "retrowave/win31_theme.h"
#include "retrowave/fluent_animations.h"
#include "retrowave/snap.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Frame constants
#define TITLEBAR_HEIGHT 20
#define BORDER_WIDTH 4
#define BUTTON_SIZE 16
#define BUTTON_PADDING 2
#define RESIZE_BORDER 5

// Double-click timing (milliseconds)
#define DOUBLE_CLICK_TIME 400

// Frame tracking
#define MAX_FRAMES 128

typedef struct {
    Window frame;
    Window client;
    Window titlebar;
    Window btn_close;
    Window btn_maximize;
    Window btn_minimize;
    Window btn_menu;  // System menu button
    
    char *title;
    bool focused;
    bool maximized;
    
    // Original geometry (before any resize)
    int orig_x, orig_y;
    unsigned int orig_width, orig_height;
    
    // Custom geometry (user-set size)
    int custom_x, custom_y;
    unsigned int custom_width, custom_height;
    bool has_custom;
    
    // Current state
    WindowStateMode state_mode;
    
    // Drag state
    bool dragging;
    int drag_start_x, drag_start_y;
    int drag_win_x, drag_win_y;
    
    // Resize state
    bool resizing;
    int resize_edge;  // 1=left, 2=right, 4=top, 8=bottom (can combine)
    int resize_start_x, resize_start_y;
    int resize_win_x, resize_win_y;
    unsigned int resize_win_w, resize_win_h;
    
    // Double-click detection
    Time last_click_time;
    int click_count;
    
    // Button hover states
    int hover_button;  // 0=none, 1=menu, 2=min, 3=max, 4=close
} Win31Frame;

static Win31Frame frames[MAX_FRAMES];
static int num_frames = 0;
static Display *frame_display = NULL;
static int frame_screen = 0;
static Window frame_root = None;
static int screen_width = 0;
static int screen_height = 0;

// Cursors
static Cursor cursor_normal;
static Cursor cursor_move;
static Cursor cursor_resize_h;
static Cursor cursor_resize_v;
static Cursor cursor_resize_tl;
static Cursor cursor_resize_tr;

// Find frame by any window
static Win31Frame* find_frame_by_window(Window win) {
    for (int i = 0; i < num_frames; i++) {
        if (frames[i].frame == win || 
            frames[i].client == win ||
            frames[i].titlebar == win ||
            frames[i].btn_close == win ||
            frames[i].btn_maximize == win ||
            frames[i].btn_minimize == win ||
            frames[i].btn_menu == win) {
            return &frames[i];
        }
    }
    return NULL;
}

// Find frame by client window
static Win31Frame* find_frame_by_client(Window client) {
    for (int i = 0; i < num_frames; i++) {
        if (frames[i].client == client) {
            return &frames[i];
        }
    }
    return NULL;
}

// Get window title
static char* get_window_title(Window win) {
    XTextProperty text_prop;
    char *title = NULL;
    
    Atom net_wm_name = XInternAtom(frame_display, "_NET_WM_NAME", False);
    
    if (XGetTextProperty(frame_display, win, &text_prop, net_wm_name) && text_prop.value) {
        title = strdup((char *)text_prop.value);
        XFree(text_prop.value);
        return title;
    }
    
    if (XGetWMName(frame_display, win, &text_prop) && text_prop.value) {
        title = strdup((char *)text_prop.value);
        XFree(text_prop.value);
        return title;
    }
    
    return strdup("Untitled");
}

// Draw a single button
static void draw_button(Win31Frame *frame, Window btn, Win31ButtonType type, bool pressed, bool hovered) {
    GC gc = XCreateGC(frame_display, btn, 0, NULL);
    
    // Button face
    unsigned long bg_color = WIN31_LIGHT_GRAY;
    if (hovered) bg_color = 0xD0D0D0;
    if (type == WIN31_BTN_CLOSE && hovered) bg_color = 0xE08080;
    
    XSetForeground(frame_display, gc, bg_color);
    XFillRectangle(frame_display, btn, gc, 0, 0, BUTTON_SIZE, BUTTON_SIZE);
    
    // 3D bevel
    unsigned long light = pressed ? WIN31_DARK_GRAY : WIN31_WHITE;
    unsigned long dark = pressed ? WIN31_WHITE : WIN31_DARK_GRAY;
    
    XSetForeground(frame_display, gc, light);
    XDrawLine(frame_display, btn, gc, 0, 0, BUTTON_SIZE - 1, 0);
    XDrawLine(frame_display, btn, gc, 0, 0, 0, BUTTON_SIZE - 1);
    
    XSetForeground(frame_display, gc, dark);
    XDrawLine(frame_display, btn, gc, 1, BUTTON_SIZE - 1, BUTTON_SIZE - 1, BUTTON_SIZE - 1);
    XDrawLine(frame_display, btn, gc, BUTTON_SIZE - 1, 1, BUTTON_SIZE - 1, BUTTON_SIZE - 1);
    
    // Icon
    XSetForeground(frame_display, gc, WIN31_BLACK);
    int offset = pressed ? 1 : 0;
    int cx = BUTTON_SIZE / 2 + offset;
    int cy = BUTTON_SIZE / 2 + offset;
    
    switch (type) {
        case WIN31_BTN_CLOSE:
            XDrawLine(frame_display, btn, gc, cx - 3, cy - 3, cx + 3, cy + 3);
            XDrawLine(frame_display, btn, gc, cx + 3, cy - 3, cx - 3, cy + 3);
            break;
            
        case WIN31_BTN_MAXIMIZE:
            if (frame && frame->maximized) {
                // Restore icon (overlapping windows)
                XDrawRectangle(frame_display, btn, gc, cx - 1, cy - 4, 5, 5);
                XSetForeground(frame_display, gc, bg_color);
                XFillRectangle(frame_display, btn, gc, cx - 4, cy - 1, 5, 5);
                XSetForeground(frame_display, gc, WIN31_BLACK);
                XDrawRectangle(frame_display, btn, gc, cx - 4, cy - 1, 5, 5);
            } else {
                // Maximize icon (single window)
                XDrawRectangle(frame_display, btn, gc, cx - 4, cy - 3, 8, 6);
                XDrawLine(frame_display, btn, gc, cx - 4, cy - 2, cx + 4, cy - 2);
            }
            break;
            
        case WIN31_BTN_MINIMIZE:
            XDrawLine(frame_display, btn, gc, cx - 3, cy + 2, cx + 3, cy + 2);
            break;
            
        case WIN31_BTN_HELP:
            // System menu - small icon
            XDrawRectangle(frame_display, btn, gc, cx - 3, cy - 3, 6, 6);
            XDrawLine(frame_display, btn, gc, cx - 3, cy - 2, cx + 3, cy - 2);
            break;
            
        default:
            break;
    }
    
    XFreeGC(frame_display, gc);
}

// Draw titlebar
static void draw_titlebar(Win31Frame *frame) {
    if (!frame || frame->titlebar == None) return;
    
    GC gc = XCreateGC(frame_display, frame->titlebar, 0, NULL);
    
    // Get titlebar width
    XWindowAttributes attr;
    XGetWindowAttributes(frame_display, frame->titlebar, &attr);
    int width = attr.width;
    
    // Draw gradient background
    unsigned long start_color = frame->focused ? WIN31_NAVY_BLUE : WIN31_DARK_GRAY;
    unsigned long end_color = frame->focused ? 0x1084D0 : WIN31_LIGHT_GRAY;
    
    for (int x = 0; x < width; x++) {
        float t = (float)x / (float)width;
        
        int r1 = (start_color >> 16) & 0xFF;
        int g1 = (start_color >> 8) & 0xFF;
        int b1 = start_color & 0xFF;
        int r2 = (end_color >> 16) & 0xFF;
        int g2 = (end_color >> 8) & 0xFF;
        int b2 = end_color & 0xFF;
        
        int r = r1 + (int)((r2 - r1) * t);
        int g = g1 + (int)((g2 - g1) * t);
        int b = b1 + (int)((b2 - b1) * t);
        
        XSetForeground(frame_display, gc, (r << 16) | (g << 8) | b);
        XDrawLine(frame_display, frame->titlebar, gc, x, 0, x, TITLEBAR_HEIGHT - 1);
    }
    
    // Draw title text
    if (frame->title) {
        XFontStruct *font = XLoadQueryFont(frame_display, "-*-helvetica-bold-r-*-*-12-*-*-*-*-*-*-*");
        if (!font) font = XLoadQueryFont(frame_display, "fixed");
        
        if (font) {
            XSetFont(frame_display, gc, font->fid);
            
            int text_width = XTextWidth(font, frame->title, strlen(frame->title));
            int text_x = (width - text_width) / 2;
            int text_y = TITLEBAR_HEIGHT / 2 + font->ascent / 2 - 1;
            
            // Ensure text doesn't overlap buttons
            int min_x = BUTTON_SIZE + BUTTON_PADDING * 2 + 5;
            int max_x = width - (BUTTON_SIZE + BUTTON_PADDING) * 3 - 5;
            if (text_x < min_x) text_x = min_x;
            
            // Shadow
            XSetForeground(frame_display, gc, WIN31_BLACK);
            XDrawString(frame_display, frame->titlebar, gc, text_x + 1, text_y + 1, 
                       frame->title, strlen(frame->title));
            
            // Text
            XSetForeground(frame_display, gc, WIN31_WHITE);
            XDrawString(frame_display, frame->titlebar, gc, text_x, text_y,
                       frame->title, strlen(frame->title));
            
            XFreeFont(frame_display, font);
        }
    }
    
    XFreeGC(frame_display, gc);
}

// Draw complete frame
static void draw_frame(Win31Frame *frame) {
    if (!frame) return;
    
    GC gc = XCreateGC(frame_display, frame->frame, 0, NULL);
    
    XWindowAttributes attr;
    XGetWindowAttributes(frame_display, frame->frame, &attr);
    
    // Frame background
    XSetForeground(frame_display, gc, WIN31_LIGHT_GRAY);
    XFillRectangle(frame_display, frame->frame, gc, 0, 0, attr.width, attr.height);
    
    // Outer 3D bevel (raised)
    XSetForeground(frame_display, gc, WIN31_WHITE);
    XDrawLine(frame_display, frame->frame, gc, 0, 0, attr.width - 1, 0);
    XDrawLine(frame_display, frame->frame, gc, 0, 0, 0, attr.height - 1);
    
    XSetForeground(frame_display, gc, WIN31_BLACK);
    XDrawLine(frame_display, frame->frame, gc, 0, attr.height - 1, attr.width - 1, attr.height - 1);
    XDrawLine(frame_display, frame->frame, gc, attr.width - 1, 0, attr.width - 1, attr.height - 1);
    
    XSetForeground(frame_display, gc, WIN31_DARK_GRAY);
    XDrawLine(frame_display, frame->frame, gc, 1, attr.height - 2, attr.width - 2, attr.height - 2);
    XDrawLine(frame_display, frame->frame, gc, attr.width - 2, 1, attr.width - 2, attr.height - 2);
    
    // Inner border around client area (sunken)
    int client_x = BORDER_WIDTH;
    int client_y = BORDER_WIDTH + TITLEBAR_HEIGHT;
    int client_w = attr.width - BORDER_WIDTH * 2;
    int client_h = attr.height - BORDER_WIDTH - TITLEBAR_HEIGHT - BORDER_WIDTH;
    
    XSetForeground(frame_display, gc, WIN31_DARK_GRAY);
    XDrawLine(frame_display, frame->frame, gc, client_x - 1, client_y - 1, 
             client_x + client_w, client_y - 1);
    XDrawLine(frame_display, frame->frame, gc, client_x - 1, client_y - 1,
             client_x - 1, client_y + client_h);
    
    XSetForeground(frame_display, gc, WIN31_WHITE);
    XDrawLine(frame_display, frame->frame, gc, client_x - 1, client_y + client_h,
             client_x + client_w, client_y + client_h);
    XDrawLine(frame_display, frame->frame, gc, client_x + client_w, client_y - 1,
             client_x + client_w, client_y + client_h);
    
    XFreeGC(frame_display, gc);
    
    // Draw titlebar
    draw_titlebar(frame);
    
    // Draw buttons
    draw_button(frame, frame->btn_menu, WIN31_BTN_HELP, false, frame->hover_button == 1);
    draw_button(frame, frame->btn_minimize, WIN31_BTN_MINIMIZE, false, frame->hover_button == 2);
    draw_button(frame, frame->btn_maximize, WIN31_BTN_MAXIMIZE, false, frame->hover_button == 3);
    draw_button(frame, frame->btn_close, WIN31_BTN_CLOSE, false, frame->hover_button == 4);
    
    XFlush(frame_display);
}

// Initialize decoration system
void win31_decorations_init(Display *dpy, Window root, int screen, int scr_w, int scr_h) {
    frame_display = dpy;
    frame_root = root;
    frame_screen = screen;
    screen_width = scr_w;
    screen_height = scr_h;
    num_frames = 0;
    
    // Create cursors
    cursor_normal = XCreateFontCursor(dpy, XC_left_ptr);
    cursor_move = XCreateFontCursor(dpy, XC_fleur);
    cursor_resize_h = XCreateFontCursor(dpy, XC_sb_h_double_arrow);
    cursor_resize_v = XCreateFontCursor(dpy, XC_sb_v_double_arrow);
    cursor_resize_tl = XCreateFontCursor(dpy, XC_top_left_corner);
    cursor_resize_tr = XCreateFontCursor(dpy, XC_top_right_corner);
    
    printf("Win3.1 decorations initialized\n");
}

// Cleanup decoration system
void win31_decorations_cleanup(void) {
    for (int i = 0; i < num_frames; i++) {
        if (frames[i].title) {
            free(frames[i].title);
        }
        if (frames[i].frame != None) {
            XDestroyWindow(frame_display, frames[i].frame);
        }
    }
    num_frames = 0;
}

// Create frame for window
Window win31_create_frame(Window client) {
    if (!frame_display || num_frames >= MAX_FRAMES) return None;
    
    // Get client window attributes
    XWindowAttributes client_attr;
    if (!XGetWindowAttributes(frame_display, client, &client_attr)) return None;
    
    Win31Frame *frame = &frames[num_frames];
    memset(frame, 0, sizeof(Win31Frame));
    
    // Calculate frame size
    int frame_width = client_attr.width + BORDER_WIDTH * 2;
    int frame_height = client_attr.height + TITLEBAR_HEIGHT + BORDER_WIDTH * 2;
    int frame_x = client_attr.x - BORDER_WIDTH;
    int frame_y = client_attr.y - TITLEBAR_HEIGHT - BORDER_WIDTH;
    
    // Ensure frame is on screen
    if (frame_x < 0) frame_x = 0;
    if (frame_y < 0) frame_y = 0;
    if (frame_x + frame_width > screen_width) frame_x = screen_width - frame_width;
    if (frame_y + frame_height > screen_height) frame_y = screen_height - frame_height;
    
    // Create frame window
    XSetWindowAttributes attrs;
    attrs.background_pixel = WIN31_LIGHT_GRAY;
    attrs.border_pixel = WIN31_BLACK;
    attrs.event_mask = SubstructureRedirectMask | SubstructureNotifyMask |
                       ButtonPressMask | ButtonReleaseMask | Button1MotionMask |
                       EnterWindowMask | LeaveWindowMask | ExposureMask |
                       FocusChangeMask | PointerMotionMask;
    
    frame->frame = XCreateWindow(frame_display, frame_root,
                                 frame_x, frame_y, frame_width, frame_height,
                                 0, CopyFromParent, InputOutput, CopyFromParent,
                                 CWBackPixel | CWBorderPixel | CWEventMask, &attrs);
    
    // Create titlebar
    frame->titlebar = XCreateSimpleWindow(frame_display, frame->frame,
                                          BORDER_WIDTH, BORDER_WIDTH,
                                          frame_width - BORDER_WIDTH * 2, TITLEBAR_HEIGHT,
                                          0, 0, WIN31_NAVY_BLUE);
    
    XSelectInput(frame_display, frame->titlebar,
                ButtonPressMask | ButtonReleaseMask | Button1MotionMask |
                EnterWindowMask | LeaveWindowMask | ExposureMask);
    
    // Create buttons
    int btn_y = (TITLEBAR_HEIGHT - BUTTON_SIZE) / 2;
    
    // System menu button (left)
    frame->btn_menu = XCreateSimpleWindow(frame_display, frame->titlebar,
                                          BUTTON_PADDING, btn_y,
                                          BUTTON_SIZE, BUTTON_SIZE,
                                          0, 0, WIN31_LIGHT_GRAY);
    
    // Control buttons (right)
    int btn_x = frame_width - BORDER_WIDTH * 2 - BUTTON_PADDING - BUTTON_SIZE;
    
    frame->btn_close = XCreateSimpleWindow(frame_display, frame->titlebar,
                                           btn_x, btn_y,
                                           BUTTON_SIZE, BUTTON_SIZE,
                                           0, 0, WIN31_LIGHT_GRAY);
    btn_x -= BUTTON_SIZE + BUTTON_PADDING;
    
    frame->btn_maximize = XCreateSimpleWindow(frame_display, frame->titlebar,
                                              btn_x, btn_y,
                                              BUTTON_SIZE, BUTTON_SIZE,
                                              0, 0, WIN31_LIGHT_GRAY);
    btn_x -= BUTTON_SIZE + BUTTON_PADDING;
    
    frame->btn_minimize = XCreateSimpleWindow(frame_display, frame->titlebar,
                                              btn_x, btn_y,
                                              BUTTON_SIZE, BUTTON_SIZE,
                                              0, 0, WIN31_LIGHT_GRAY);
    
    // Set button events
    unsigned long btn_mask = ButtonPressMask | ButtonReleaseMask |
                             EnterWindowMask | LeaveWindowMask | ExposureMask;
    XSelectInput(frame_display, frame->btn_menu, btn_mask);
    XSelectInput(frame_display, frame->btn_minimize, btn_mask);
    XSelectInput(frame_display, frame->btn_maximize, btn_mask);
    XSelectInput(frame_display, frame->btn_close, btn_mask);
    
    // Store frame data
    frame->client = client;
    frame->title = get_window_title(client);
    frame->focused = false;
    frame->maximized = false;
    frame->state_mode = WINDOW_STATE_ORIGINAL;
    
    // Save original geometry
    frame->orig_x = frame_x;
    frame->orig_y = frame_y;
    frame->orig_width = frame_width;
    frame->orig_height = frame_height;
    frame->has_custom = false;
    
    // Reparent client window
    XReparentWindow(frame_display, client, frame->frame,
                   BORDER_WIDTH, BORDER_WIDTH + TITLEBAR_HEIGHT);
    
    // Map everything
    XMapWindow(frame_display, frame->btn_menu);
    XMapWindow(frame_display, frame->btn_minimize);
    XMapWindow(frame_display, frame->btn_maximize);
    XMapWindow(frame_display, frame->btn_close);
    XMapWindow(frame_display, frame->titlebar);
    XMapWindow(frame_display, frame->frame);
    XMapWindow(frame_display, client);
    
    num_frames++;
    
    // Initial draw
    draw_frame(frame);
    
    return frame->frame;
}

// Destroy frame
void win31_destroy_frame(Window client) {
    Win31Frame *frame = find_frame_by_client(client);
    if (!frame) return;
    
    // Reparent client back to root
    XReparentWindow(frame_display, client, frame_root, frame->orig_x, frame->orig_y);
    
    // Destroy frame window (destroys children too)
    XDestroyWindow(frame_display, frame->frame);
    
    if (frame->title) free(frame->title);
    
    // Remove from array
    int index = frame - frames;
    memmove(&frames[index], &frames[index + 1], (num_frames - index - 1) * sizeof(Win31Frame));
    num_frames--;
}

// Handle 3-mode maximize cycle
static void cycle_maximize_state(Win31Frame *frame) {
    if (!frame) return;
    
    XWindowAttributes attr;
    XGetWindowAttributes(frame_display, frame->frame, &attr);
    
    int new_x, new_y;
    unsigned int new_w, new_h;
    
    switch (frame->state_mode) {
        case WINDOW_STATE_ORIGINAL:
            if (frame->has_custom) {
                // Go to custom size
                frame->state_mode = WINDOW_STATE_CUSTOM;
                new_x = frame->custom_x;
                new_y = frame->custom_y;
                new_w = frame->custom_width;
                new_h = frame->custom_height;
            } else {
                // Go to maximized
                frame->state_mode = WINDOW_STATE_MAXIMIZED;
                frame->maximized = true;
                new_x = 0;
                new_y = 0;
                new_w = screen_width;
                new_h = screen_height - 28;  // Leave room for panel
            }
            break;
            
        case WINDOW_STATE_CUSTOM:
            // Go to maximized
            frame->state_mode = WINDOW_STATE_MAXIMIZED;
            frame->maximized = true;
            new_x = 0;
            new_y = 0;
            new_w = screen_width;
            new_h = screen_height - 28;
            break;
            
        case WINDOW_STATE_MAXIMIZED:
        default:
            // Go back to original
            frame->state_mode = WINDOW_STATE_ORIGINAL;
            frame->maximized = false;
            new_x = frame->orig_x;
            new_y = frame->orig_y;
            new_w = frame->orig_width;
            new_h = frame->orig_height;
            break;
    }
    
    // Animate the transition
    fluent_animate_geometry(frame->frame,
                           attr.x, attr.y, attr.width, attr.height,
                           new_x, new_y, new_w, new_h,
                           0.2, EASING_OUT_CUBIC);
    
    // Resize client window
    XResizeWindow(frame_display, frame->client,
                 new_w - BORDER_WIDTH * 2,
                 new_h - TITLEBAR_HEIGHT - BORDER_WIDTH * 2);
    
    draw_frame(frame);
}

// Handle button press
static void handle_button_press(Win31Frame *frame, XButtonEvent *ev) {
    if (!frame) return;
    
    // Check for double-click on titlebar
    if (ev->window == frame->titlebar) {
        Time click_time = ev->time;
        
        if (click_time - frame->last_click_time < DOUBLE_CLICK_TIME) {
            // Double-click - cycle maximize state
            cycle_maximize_state(frame);
            frame->click_count = 0;
        } else {
            frame->click_count = 1;
            
            // Start drag
            frame->dragging = true;
            frame->drag_start_x = ev->x_root;
            frame->drag_start_y = ev->y_root;
            
            XWindowAttributes attr;
            XGetWindowAttributes(frame_display, frame->frame, &attr);
            frame->drag_win_x = attr.x;
            frame->drag_win_y = attr.y;
            
            XDefineCursor(frame_display, frame->titlebar, cursor_move);
        }
        
        frame->last_click_time = click_time;
    }
    // Button clicks
    else if (ev->window == frame->btn_close) {
        // Send close request
        Atom wm_delete = XInternAtom(frame_display, "WM_DELETE_WINDOW", False);
        Atom wm_protocols = XInternAtom(frame_display, "WM_PROTOCOLS", False);
        
        XEvent close_ev;
        close_ev.xclient.type = ClientMessage;
        close_ev.xclient.window = frame->client;
        close_ev.xclient.message_type = wm_protocols;
        close_ev.xclient.format = 32;
        close_ev.xclient.data.l[0] = wm_delete;
        close_ev.xclient.data.l[1] = CurrentTime;
        
        XSendEvent(frame_display, frame->client, False, NoEventMask, &close_ev);
    }
    else if (ev->window == frame->btn_maximize) {
        cycle_maximize_state(frame);
    }
    else if (ev->window == frame->btn_minimize) {
        // Minimize (iconify)
        XIconifyWindow(frame_display, frame->frame, frame_screen);
    }
    else if (ev->window == frame->btn_menu) {
        // TODO: Show system menu
    }
    // Check for resize on frame edges
    else if (ev->window == frame->frame && !frame->maximized) {
        XWindowAttributes attr;
        XGetWindowAttributes(frame_display, frame->frame, &attr);
        
        int edge = 0;
        if (ev->x < RESIZE_BORDER) edge |= 1;  // Left
        if (ev->x > attr.width - RESIZE_BORDER) edge |= 2;  // Right
        if (ev->y < RESIZE_BORDER) edge |= 4;  // Top
        if (ev->y > attr.height - RESIZE_BORDER) edge |= 8;  // Bottom
        
        if (edge) {
            frame->resizing = true;
            frame->resize_edge = edge;
            frame->resize_start_x = ev->x_root;
            frame->resize_start_y = ev->y_root;
            frame->resize_win_x = attr.x;
            frame->resize_win_y = attr.y;
            frame->resize_win_w = attr.width;
            frame->resize_win_h = attr.height;
        }
    }
}

// Handle button release
static void handle_button_release(Win31Frame *frame, XButtonEvent *ev) {
    if (!frame) return;
    
    if (frame->dragging) {
        frame->dragging = false;
        XDefineCursor(frame_display, frame->titlebar, cursor_normal);
        
        // Check for snap
        snap_end_drag(frame->frame, ev->x_root, ev->y_root);
    }
    
    if (frame->resizing) {
        frame->resizing = false;
        
        // Save as custom size
        XWindowAttributes attr;
        XGetWindowAttributes(frame_display, frame->frame, &attr);
        frame->custom_x = attr.x;
        frame->custom_y = attr.y;
        frame->custom_width = attr.width;
        frame->custom_height = attr.height;
        frame->has_custom = true;
        frame->state_mode = WINDOW_STATE_CUSTOM;
    }
}

// Handle motion
static void handle_motion(Win31Frame *frame, XMotionEvent *ev) {
    if (!frame) return;
    
    if (frame->dragging) {
        int dx = ev->x_root - frame->drag_start_x;
        int dy = ev->y_root - frame->drag_start_y;
        
        XMoveWindow(frame_display, frame->frame,
                   frame->drag_win_x + dx, frame->drag_win_y + dy);
        
        // Update snap preview
        snap_update_drag(frame->frame, ev->x_root, ev->y_root);
    }
    else if (frame->resizing) {
        int dx = ev->x_root - frame->resize_start_x;
        int dy = ev->y_root - frame->resize_start_y;
        
        int new_x = frame->resize_win_x;
        int new_y = frame->resize_win_y;
        int new_w = frame->resize_win_w;
        int new_h = frame->resize_win_h;
        
        if (frame->resize_edge & 1) {  // Left
            new_x += dx;
            new_w -= dx;
        }
        if (frame->resize_edge & 2) {  // Right
            new_w += dx;
        }
        if (frame->resize_edge & 4) {  // Top
            new_y += dy;
            new_h -= dy;
        }
        if (frame->resize_edge & 8) {  // Bottom
            new_h += dy;
        }
        
        // Minimum size
        if (new_w < 200) new_w = 200;
        if (new_h < 100) new_h = 100;
        
        XMoveResizeWindow(frame_display, frame->frame, new_x, new_y, new_w, new_h);
        
        // Resize client
        XResizeWindow(frame_display, frame->client,
                     new_w - BORDER_WIDTH * 2,
                     new_h - TITLEBAR_HEIGHT - BORDER_WIDTH * 2);
        
        // Update titlebar width
        XResizeWindow(frame_display, frame->titlebar,
                     new_w - BORDER_WIDTH * 2, TITLEBAR_HEIGHT);
        
        // Reposition buttons
        int btn_x = new_w - BORDER_WIDTH * 2 - BUTTON_PADDING - BUTTON_SIZE;
        int btn_y = (TITLEBAR_HEIGHT - BUTTON_SIZE) / 2;
        
        XMoveWindow(frame_display, frame->btn_close, btn_x, btn_y);
        btn_x -= BUTTON_SIZE + BUTTON_PADDING;
        XMoveWindow(frame_display, frame->btn_maximize, btn_x, btn_y);
        btn_x -= BUTTON_SIZE + BUTTON_PADDING;
        XMoveWindow(frame_display, frame->btn_minimize, btn_x, btn_y);
        
        draw_frame(frame);
    }
    else if (ev->window == frame->frame && !frame->maximized) {
        // Update cursor for resize zones
        XWindowAttributes attr;
        XGetWindowAttributes(frame_display, frame->frame, &attr);
        
        int edge = 0;
        if (ev->x < RESIZE_BORDER) edge |= 1;
        if (ev->x > attr.width - RESIZE_BORDER) edge |= 2;
        if (ev->y < RESIZE_BORDER) edge |= 4;
        if (ev->y > attr.height - RESIZE_BORDER) edge |= 8;
        
        Cursor cursor = cursor_normal;
        if (edge == 1 || edge == 2) cursor = cursor_resize_h;
        else if (edge == 4 || edge == 8) cursor = cursor_resize_v;
        else if (edge == 5 || edge == 10) cursor = cursor_resize_tl;
        else if (edge == 6 || edge == 9) cursor = cursor_resize_tr;
        
        XDefineCursor(frame_display, frame->frame, cursor);
    }
}

// Handle enter/leave for button hover
static void handle_enter_leave(Win31Frame *frame, XCrossingEvent *ev) {
    if (!frame) return;
    
    int old_hover = frame->hover_button;
    
    if (ev->type == EnterNotify) {
        if (ev->window == frame->btn_menu) frame->hover_button = 1;
        else if (ev->window == frame->btn_minimize) frame->hover_button = 2;
        else if (ev->window == frame->btn_maximize) frame->hover_button = 3;
        else if (ev->window == frame->btn_close) frame->hover_button = 4;
    } else {
        frame->hover_button = 0;
    }
    
    if (old_hover != frame->hover_button) {
        // Redraw affected buttons
        if (old_hover == 1 || frame->hover_button == 1)
            draw_button(frame, frame->btn_menu, WIN31_BTN_HELP, false, frame->hover_button == 1);
        if (old_hover == 2 || frame->hover_button == 2)
            draw_button(frame, frame->btn_minimize, WIN31_BTN_MINIMIZE, false, frame->hover_button == 2);
        if (old_hover == 3 || frame->hover_button == 3)
            draw_button(frame, frame->btn_maximize, WIN31_BTN_MAXIMIZE, false, frame->hover_button == 3);
        if (old_hover == 4 || frame->hover_button == 4)
            draw_button(frame, frame->btn_close, WIN31_BTN_CLOSE, false, frame->hover_button == 4);
        
        XFlush(frame_display);
    }
}

// Handle events
bool win31_decorations_handle_event(XEvent *ev) {
    Win31Frame *frame = find_frame_by_window(ev->xany.window);
    if (!frame) return false;
    
    switch (ev->type) {
        case Expose:
            if (ev->xexpose.count == 0) {
                draw_frame(frame);
            }
            return true;
            
        case ButtonPress:
            handle_button_press(frame, &ev->xbutton);
            return true;
            
        case ButtonRelease:
            handle_button_release(frame, &ev->xbutton);
            return true;
            
        case MotionNotify:
            handle_motion(frame, &ev->xmotion);
            return true;
            
        case EnterNotify:
        case LeaveNotify:
            handle_enter_leave(frame, &ev->xcrossing);
            return true;
            
        case FocusIn:
            frame->focused = true;
            draw_frame(frame);
            return true;
            
        case FocusOut:
            frame->focused = false;
            draw_frame(frame);
            return true;
    }
    
    return false;
}

// Set focus
void win31_set_focus(Window client) {
    Win31Frame *frame = find_frame_by_client(client);
    if (!frame) return;
    
    // Unfocus all others
    for (int i = 0; i < num_frames; i++) {
        if (frames[i].focused && &frames[i] != frame) {
            frames[i].focused = false;
            draw_frame(&frames[i]);
        }
    }
    
    frame->focused = true;
    XRaiseWindow(frame_display, frame->frame);
    XSetInputFocus(frame_display, frame->client, RevertToPointerRoot, CurrentTime);
    draw_frame(frame);
}

// Update title
void win31_update_title(Window client) {
    Win31Frame *frame = find_frame_by_client(client);
    if (!frame) return;
    
    if (frame->title) free(frame->title);
    frame->title = get_window_title(client);
    draw_titlebar(frame);
}

// Get frame for client
Window win31_get_frame(Window client) {
    Win31Frame *frame = find_frame_by_client(client);
    return frame ? frame->frame : None;
}

// Get client for frame
Window win31_get_client(Window frame_win) {
    Win31Frame *frame = find_frame_by_window(frame_win);
    return frame ? frame->client : None;
}
