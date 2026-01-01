// Win3.1 System Dialogs - Message boxes, file dialogs, and input dialogs
#include "retrowave/win31_dialogs.h"
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Dialog constants
#define DIALOG_PADDING 15
#define BUTTON_WIDTH 80
#define BUTTON_HEIGHT 25
#define BUTTON_SPACING 10
#define ICON_SIZE 32
#define MIN_DIALOG_WIDTH 300
#define MIN_DIALOG_HEIGHT 120

// Dialog state
typedef struct {
    Display *display;
    Window root;
    int screen;
    
    Window dialog_window;
    Window *buttons;
    int num_buttons;
    int selected_button;
    int hover_button;
    
    DialogType type;
    char title[128];
    char message[512];
    char input_text[256];
    int input_cursor;
    
    bool visible;
    bool has_input;
    int result;
    
    int x, y, width, height;
    
    GC gc;
    XFontStruct *font;
    XFontStruct *title_font;
    
    DialogCallback callback;
    void *callback_data;
} DialogState;

static DialogState dialog = {0};

// Draw 3D button
static void draw_button(Window btn, const char *label, bool pressed, bool hovered, bool focused) {
    GC gc = dialog.gc;
    
    XWindowAttributes attr;
    XGetWindowAttributes(dialog.display, btn, &attr);
    int w = attr.width;
    int h = attr.height;
    
    // Background
    unsigned long bg = WIN31_LIGHT_GRAY;
    if (hovered) bg = 0xD0D0D0;
    
    XSetForeground(dialog.display, gc, bg);
    XFillRectangle(dialog.display, btn, gc, 0, 0, w, h);
    
    // 3D border
    unsigned long light = pressed ? WIN31_DARK_GRAY : WIN31_WHITE;
    unsigned long dark = pressed ? WIN31_WHITE : WIN31_DARK_GRAY;
    
    XSetForeground(dialog.display, gc, light);
    XDrawLine(dialog.display, btn, gc, 0, 0, w - 1, 0);
    XDrawLine(dialog.display, btn, gc, 0, 0, 0, h - 1);
    
    XSetForeground(dialog.display, gc, dark);
    XDrawLine(dialog.display, btn, gc, 0, h - 1, w - 1, h - 1);
    XDrawLine(dialog.display, btn, gc, w - 1, 0, w - 1, h - 1);
    
    XSetForeground(dialog.display, gc, WIN31_BLACK);
    XDrawLine(dialog.display, btn, gc, 1, h - 2, w - 2, h - 2);
    XDrawLine(dialog.display, btn, gc, w - 2, 1, w - 2, h - 2);
    
    // Focus rectangle
    if (focused) {
        XSetForeground(dialog.display, gc, WIN31_BLACK);
        XDrawRectangle(dialog.display, btn, gc, 3, 3, w - 7, h - 7);
    }
    
    // Label
    if (dialog.font) {
        XSetFont(dialog.display, gc, dialog.font->fid);
        XSetForeground(dialog.display, gc, WIN31_BLACK);
        
        int text_width = XTextWidth(dialog.font, label, strlen(label));
        int text_x = (w - text_width) / 2 + (pressed ? 1 : 0);
        int text_y = h / 2 + dialog.font->ascent / 2 - 1 + (pressed ? 1 : 0);
        
        XDrawString(dialog.display, btn, gc, text_x, text_y, label, strlen(label));
    }
}

// Draw dialog icon
static void draw_icon(int x, int y, DialogType type) {
    GC gc = dialog.gc;
    
    switch (type) {
        case DIALOG_INFO:
            // Blue circle with 'i'
            XSetForeground(dialog.display, gc, WIN31_NAVY_BLUE);
            XFillArc(dialog.display, dialog.dialog_window, gc, x, y, ICON_SIZE, ICON_SIZE, 0, 360 * 64);
            XSetForeground(dialog.display, gc, WIN31_WHITE);
            XDrawString(dialog.display, dialog.dialog_window, gc, x + 13, y + 22, "i", 1);
            break;
            
        case DIALOG_WARNING:
            // Yellow triangle with '!'
            XSetForeground(dialog.display, gc, 0xFFFF00);
            {
                XPoint points[3] = {
                    {x + ICON_SIZE / 2, y},
                    {x, y + ICON_SIZE},
                    {x + ICON_SIZE, y + ICON_SIZE}
                };
                XFillPolygon(dialog.display, dialog.dialog_window, gc, points, 3, Convex, CoordModeOrigin);
            }
            XSetForeground(dialog.display, gc, WIN31_BLACK);
            XDrawString(dialog.display, dialog.dialog_window, gc, x + 13, y + 26, "!", 1);
            break;
            
        case DIALOG_ERROR:
            // Red circle with 'X'
            XSetForeground(dialog.display, gc, 0xFF0000);
            XFillArc(dialog.display, dialog.dialog_window, gc, x, y, ICON_SIZE, ICON_SIZE, 0, 360 * 64);
            XSetForeground(dialog.display, gc, WIN31_WHITE);
            XDrawLine(dialog.display, dialog.dialog_window, gc, x + 10, y + 10, x + 22, y + 22);
            XDrawLine(dialog.display, dialog.dialog_window, gc, x + 22, y + 10, x + 10, y + 22);
            break;
            
        case DIALOG_QUESTION:
            // Blue circle with '?'
            XSetForeground(dialog.display, gc, WIN31_NAVY_BLUE);
            XFillArc(dialog.display, dialog.dialog_window, gc, x, y, ICON_SIZE, ICON_SIZE, 0, 360 * 64);
            XSetForeground(dialog.display, gc, WIN31_WHITE);
            XDrawString(dialog.display, dialog.dialog_window, gc, x + 11, y + 22, "?", 1);
            break;
            
        default:
            break;
    }
}

// Draw input field
static void draw_input_field(int x, int y, int width, int height) {
    GC gc = dialog.gc;
    Window win = dialog.dialog_window;
    
    // Sunken border
    XSetForeground(dialog.display, gc, WIN31_DARK_GRAY);
    XDrawLine(dialog.display, win, gc, x, y, x + width, y);
    XDrawLine(dialog.display, win, gc, x, y, x, y + height);
    
    XSetForeground(dialog.display, gc, WIN31_WHITE);
    XDrawLine(dialog.display, win, gc, x, y + height, x + width, y + height);
    XDrawLine(dialog.display, win, gc, x + width, y, x + width, y + height);
    
    // Background
    XSetForeground(dialog.display, gc, WIN31_WHITE);
    XFillRectangle(dialog.display, win, gc, x + 1, y + 1, width - 2, height - 2);
    
    // Text
    if (dialog.font) {
        XSetFont(dialog.display, gc, dialog.font->fid);
        XSetForeground(dialog.display, gc, WIN31_BLACK);
        
        int text_y = y + height / 2 + dialog.font->ascent / 2 - 1;
        XDrawString(dialog.display, win, gc, x + 4, text_y, 
                   dialog.input_text, strlen(dialog.input_text));
        
        // Cursor
        int cursor_x = x + 4 + XTextWidth(dialog.font, dialog.input_text, dialog.input_cursor);
        XDrawLine(dialog.display, win, gc, cursor_x, y + 3, cursor_x, y + height - 3);
    }
}

// Draw the dialog
static void draw_dialog(void) {
    if (!dialog.visible || dialog.dialog_window == None) return;
    
    GC gc = dialog.gc;
    Window win = dialog.dialog_window;
    
    // Background
    XSetForeground(dialog.display, gc, WIN31_LIGHT_GRAY);
    XFillRectangle(dialog.display, win, gc, 0, 0, dialog.width, dialog.height);
    
    // Outer 3D border
    XSetForeground(dialog.display, gc, WIN31_WHITE);
    XDrawLine(dialog.display, win, gc, 0, 0, dialog.width - 1, 0);
    XDrawLine(dialog.display, win, gc, 0, 0, 0, dialog.height - 1);
    
    XSetForeground(dialog.display, gc, WIN31_BLACK);
    XDrawLine(dialog.display, win, gc, 0, dialog.height - 1, dialog.width - 1, dialog.height - 1);
    XDrawLine(dialog.display, win, gc, dialog.width - 1, 0, dialog.width - 1, dialog.height - 1);
    
    // Title bar
    XSetForeground(dialog.display, gc, WIN31_NAVY_BLUE);
    XFillRectangle(dialog.display, win, gc, 3, 3, dialog.width - 6, 20);
    
    // Title text
    if (dialog.title_font) {
        XSetFont(dialog.display, gc, dialog.title_font->fid);
        XSetForeground(dialog.display, gc, WIN31_WHITE);
        
        int title_width = XTextWidth(dialog.title_font, dialog.title, strlen(dialog.title));
        int title_x = (dialog.width - title_width) / 2;
        XDrawString(dialog.display, win, gc, title_x, 18, dialog.title, strlen(dialog.title));
    }
    
    // Icon
    int icon_x = DIALOG_PADDING;
    int icon_y = 30 + DIALOG_PADDING;
    draw_icon(icon_x, icon_y, dialog.type);
    
    // Message
    if (dialog.font) {
        XSetFont(dialog.display, gc, dialog.font->fid);
        XSetForeground(dialog.display, gc, WIN31_BLACK);
        
        int msg_x = icon_x + ICON_SIZE + 15;
        int msg_y = icon_y + 10;
        
        // Word wrap message
        char *msg = dialog.message;
        int max_width = dialog.width - msg_x - DIALOG_PADDING;
        char line[256];
        int line_len = 0;
        
        for (int i = 0; msg[i]; i++) {
            line[line_len++] = msg[i];
            line[line_len] = '\0';
            
            if (msg[i] == '\n' || XTextWidth(dialog.font, line, line_len) > max_width) {
                if (msg[i] != '\n') {
                    // Find last space
                    int last_space = line_len - 1;
                    while (last_space > 0 && line[last_space] != ' ') last_space--;
                    if (last_space > 0) {
                        line[last_space] = '\0';
                        i -= (line_len - last_space - 1);
                    }
                } else {
                    line[--line_len] = '\0';
                }
                
                XDrawString(dialog.display, win, gc, msg_x, msg_y, line, strlen(line));
                msg_y += dialog.font->ascent + dialog.font->descent + 2;
                line_len = 0;
            }
        }
        
        if (line_len > 0) {
            XDrawString(dialog.display, win, gc, msg_x, msg_y, line, strlen(line));
        }
    }
    
    // Input field
    if (dialog.has_input) {
        int input_x = DIALOG_PADDING;
        int input_y = dialog.height - BUTTON_HEIGHT - DIALOG_PADDING - 30;
        int input_w = dialog.width - DIALOG_PADDING * 2;
        draw_input_field(input_x, input_y, input_w, 22);
    }
    
    // Draw buttons
    const char *button_labels[] = {"OK", "Cancel", "Yes", "No", "Retry", "Abort", "Ignore"};
    for (int i = 0; i < dialog.num_buttons; i++) {
        int btn_index = 0;
        switch (dialog.type) {
            case DIALOG_INFO:
            case DIALOG_WARNING:
            case DIALOG_ERROR:
                btn_index = 0;  // OK
                break;
            case DIALOG_QUESTION:
                btn_index = (i == 0) ? 2 : 3;  // Yes/No
                break;
            case DIALOG_INPUT:
                btn_index = i;  // OK/Cancel
                break;
            default:
                btn_index = i;
        }
        
        draw_button(dialog.buttons[i], button_labels[btn_index],
                   false, i == dialog.hover_button, i == dialog.selected_button);
    }
    
    XFlush(dialog.display);
}

// Initialize dialog system
void win31_dialogs_init(Display *dpy, Window root, int screen) {
    dialog.display = dpy;
    dialog.root = root;
    dialog.screen = screen;
    dialog.visible = false;
    dialog.dialog_window = None;
    dialog.buttons = NULL;
    dialog.num_buttons = 0;
    
    dialog.gc = XCreateGC(dpy, root, 0, NULL);
    
    dialog.font = XLoadQueryFont(dpy, "-*-helvetica-medium-r-*-*-12-*-*-*-*-*-*-*");
    if (!dialog.font) dialog.font = XLoadQueryFont(dpy, "fixed");
    
    dialog.title_font = XLoadQueryFont(dpy, "-*-helvetica-bold-r-*-*-12-*-*-*-*-*-*-*");
    if (!dialog.title_font) dialog.title_font = dialog.font;
    
    printf("Dialog system initialized\n");
}

// Cleanup dialog system
void win31_dialogs_cleanup(void) {
    if (dialog.dialog_window != None) {
        XDestroyWindow(dialog.display, dialog.dialog_window);
    }
    if (dialog.buttons) {
        free(dialog.buttons);
    }
    if (dialog.font) XFreeFont(dialog.display, dialog.font);
    if (dialog.title_font && dialog.title_font != dialog.font) {
        XFreeFont(dialog.display, dialog.title_font);
    }
    if (dialog.gc) XFreeGC(dialog.display, dialog.gc);
}

// Show message box
void win31_message_box(const char *title, const char *message, DialogType type, 
                       DialogCallback callback, void *data) {
    if (dialog.visible) return;
    
    strncpy(dialog.title, title, 127);
    strncpy(dialog.message, message, 511);
    dialog.type = type;
    dialog.has_input = false;
    dialog.callback = callback;
    dialog.callback_data = data;
    
    // Calculate size
    int msg_lines = 1;
    for (const char *p = message; *p; p++) {
        if (*p == '\n') msg_lines++;
    }
    
    dialog.width = MIN_DIALOG_WIDTH;
    dialog.height = MIN_DIALOG_HEIGHT + msg_lines * 16;
    
    // Determine buttons
    dialog.num_buttons = (type == DIALOG_QUESTION) ? 2 : 1;
    
    // Center on screen
    int screen_w = DisplayWidth(dialog.display, dialog.screen);
    int screen_h = DisplayHeight(dialog.display, dialog.screen);
    dialog.x = (screen_w - dialog.width) / 2;
    dialog.y = (screen_h - dialog.height) / 2;
    
    // Create dialog window
    XSetWindowAttributes attrs;
    attrs.override_redirect = True;
    attrs.background_pixel = WIN31_LIGHT_GRAY;
    attrs.border_pixel = WIN31_BLACK;
    attrs.save_under = True;
    
    dialog.dialog_window = XCreateWindow(dialog.display, dialog.root,
                                         dialog.x, dialog.y, dialog.width, dialog.height,
                                         1, CopyFromParent, InputOutput, CopyFromParent,
                                         CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWSaveUnder,
                                         &attrs);
    
    XSelectInput(dialog.display, dialog.dialog_window,
                ExposureMask | KeyPressMask | ButtonPressMask | 
                ButtonReleaseMask | PointerMotionMask);
    
    // Create buttons
    dialog.buttons = malloc(dialog.num_buttons * sizeof(Window));
    int total_btn_width = dialog.num_buttons * BUTTON_WIDTH + (dialog.num_buttons - 1) * BUTTON_SPACING;
    int btn_x = (dialog.width - total_btn_width) / 2;
    int btn_y = dialog.height - BUTTON_HEIGHT - DIALOG_PADDING;
    
    for (int i = 0; i < dialog.num_buttons; i++) {
        dialog.buttons[i] = XCreateSimpleWindow(dialog.display, dialog.dialog_window,
                                                btn_x + i * (BUTTON_WIDTH + BUTTON_SPACING), btn_y,
                                                BUTTON_WIDTH, BUTTON_HEIGHT,
                                                0, 0, WIN31_LIGHT_GRAY);
        XSelectInput(dialog.display, dialog.buttons[i],
                    ExposureMask | ButtonPressMask | ButtonReleaseMask |
                    EnterWindowMask | LeaveWindowMask);
        XMapWindow(dialog.display, dialog.buttons[i]);
    }
    
    dialog.selected_button = 0;
    dialog.hover_button = -1;
    dialog.visible = true;
    
    XMapRaised(dialog.display, dialog.dialog_window);
    XGrabKeyboard(dialog.display, dialog.dialog_window, True,
                 GrabModeAsync, GrabModeAsync, CurrentTime);
    
    draw_dialog();
}

// Show input dialog
void win31_input_dialog(const char *title, const char *prompt, const char *default_value,
                        DialogCallback callback, void *data) {
    if (dialog.visible) return;
    
    strncpy(dialog.title, title, 127);
    strncpy(dialog.message, prompt, 511);
    strncpy(dialog.input_text, default_value ? default_value : "", 255);
    dialog.input_cursor = strlen(dialog.input_text);
    dialog.type = DIALOG_INPUT;
    dialog.has_input = true;
    dialog.callback = callback;
    dialog.callback_data = data;
    
    dialog.width = 350;
    dialog.height = 150;
    dialog.num_buttons = 2;
    
    int screen_w = DisplayWidth(dialog.display, dialog.screen);
    int screen_h = DisplayHeight(dialog.display, dialog.screen);
    dialog.x = (screen_w - dialog.width) / 2;
    dialog.y = (screen_h - dialog.height) / 2;
    
    XSetWindowAttributes attrs;
    attrs.override_redirect = True;
    attrs.background_pixel = WIN31_LIGHT_GRAY;
    attrs.border_pixel = WIN31_BLACK;
    attrs.save_under = True;
    
    dialog.dialog_window = XCreateWindow(dialog.display, dialog.root,
                                         dialog.x, dialog.y, dialog.width, dialog.height,
                                         1, CopyFromParent, InputOutput, CopyFromParent,
                                         CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWSaveUnder,
                                         &attrs);
    
    XSelectInput(dialog.display, dialog.dialog_window,
                ExposureMask | KeyPressMask | ButtonPressMask | 
                ButtonReleaseMask | PointerMotionMask);
    
    dialog.buttons = malloc(dialog.num_buttons * sizeof(Window));
    int total_btn_width = dialog.num_buttons * BUTTON_WIDTH + BUTTON_SPACING;
    int btn_x = (dialog.width - total_btn_width) / 2;
    int btn_y = dialog.height - BUTTON_HEIGHT - DIALOG_PADDING;
    
    for (int i = 0; i < dialog.num_buttons; i++) {
        dialog.buttons[i] = XCreateSimpleWindow(dialog.display, dialog.dialog_window,
                                                btn_x + i * (BUTTON_WIDTH + BUTTON_SPACING), btn_y,
                                                BUTTON_WIDTH, BUTTON_HEIGHT,
                                                0, 0, WIN31_LIGHT_GRAY);
        XSelectInput(dialog.display, dialog.buttons[i],
                    ExposureMask | ButtonPressMask | ButtonReleaseMask |
                    EnterWindowMask | LeaveWindowMask);
        XMapWindow(dialog.display, dialog.buttons[i]);
    }
    
    dialog.selected_button = 0;
    dialog.hover_button = -1;
    dialog.visible = true;
    
    XMapRaised(dialog.display, dialog.dialog_window);
    XGrabKeyboard(dialog.display, dialog.dialog_window, True,
                 GrabModeAsync, GrabModeAsync, CurrentTime);
    
    draw_dialog();
}

// Close dialog
static void close_dialog(int result) {
    if (!dialog.visible) return;
    
    XUngrabKeyboard(dialog.display, CurrentTime);
    XUnmapWindow(dialog.display, dialog.dialog_window);
    XDestroyWindow(dialog.display, dialog.dialog_window);
    dialog.dialog_window = None;
    
    if (dialog.buttons) {
        free(dialog.buttons);
        dialog.buttons = NULL;
    }
    
    dialog.visible = false;
    dialog.result = result;
    
    if (dialog.callback) {
        DialogResult res = {
            .button = result,
            .input_text = dialog.has_input ? dialog.input_text : NULL
        };
        dialog.callback(&res, dialog.callback_data);
    }
    
    XFlush(dialog.display);
}

// Handle dialog events
bool win31_dialogs_handle_event(XEvent *ev) {
    if (!dialog.visible) return false;
    
    // Check if event is for dialog or its buttons
    bool is_dialog_event = (ev->xany.window == dialog.dialog_window);
    int btn_index = -1;
    for (int i = 0; i < dialog.num_buttons; i++) {
        if (ev->xany.window == dialog.buttons[i]) {
            btn_index = i;
            is_dialog_event = true;
            break;
        }
    }
    
    if (!is_dialog_event) return false;
    
    switch (ev->type) {
        case Expose:
            if (ev->xexpose.count == 0) {
                draw_dialog();
            }
            return true;
            
        case KeyPress: {
            KeySym keysym = XKeycodeToKeysym(dialog.display, ev->xkey.keycode, 0);
            
            if (keysym == XK_Return) {
                close_dialog(dialog.selected_button);
            } else if (keysym == XK_Escape) {
                close_dialog(-1);
            } else if (keysym == XK_Tab) {
                dialog.selected_button = (dialog.selected_button + 1) % dialog.num_buttons;
                draw_dialog();
            } else if (dialog.has_input) {
                // Handle text input
                if (keysym == XK_BackSpace && dialog.input_cursor > 0) {
                    memmove(&dialog.input_text[dialog.input_cursor - 1],
                           &dialog.input_text[dialog.input_cursor],
                           strlen(&dialog.input_text[dialog.input_cursor]) + 1);
                    dialog.input_cursor--;
                    draw_dialog();
                } else if (keysym == XK_Delete && dialog.input_text[dialog.input_cursor]) {
                    memmove(&dialog.input_text[dialog.input_cursor],
                           &dialog.input_text[dialog.input_cursor + 1],
                           strlen(&dialog.input_text[dialog.input_cursor + 1]) + 1);
                    draw_dialog();
                } else if (keysym == XK_Left && dialog.input_cursor > 0) {
                    dialog.input_cursor--;
                    draw_dialog();
                } else if (keysym == XK_Right && dialog.input_text[dialog.input_cursor]) {
                    dialog.input_cursor++;
                    draw_dialog();
                } else if (keysym == XK_Home) {
                    dialog.input_cursor = 0;
                    draw_dialog();
                } else if (keysym == XK_End) {
                    dialog.input_cursor = strlen(dialog.input_text);
                    draw_dialog();
                } else if (keysym >= 32 && keysym < 127 && strlen(dialog.input_text) < 254) {
                    memmove(&dialog.input_text[dialog.input_cursor + 1],
                           &dialog.input_text[dialog.input_cursor],
                           strlen(&dialog.input_text[dialog.input_cursor]) + 1);
                    dialog.input_text[dialog.input_cursor++] = keysym;
                    draw_dialog();
                }
            }
            return true;
        }
            
        case ButtonPress:
            if (btn_index >= 0) {
                dialog.selected_button = btn_index;
                draw_dialog();
            }
            return true;
            
        case ButtonRelease:
            if (btn_index >= 0 && btn_index == dialog.selected_button) {
                close_dialog(btn_index);
            }
            return true;
            
        case EnterNotify:
            if (btn_index >= 0) {
                dialog.hover_button = btn_index;
                draw_dialog();
            }
            return true;
            
        case LeaveNotify:
            if (btn_index >= 0) {
                dialog.hover_button = -1;
                draw_dialog();
            }
            return true;
    }
    
    return false;
}

// Check if dialog is visible
bool win31_dialogs_is_visible(void) {
    return dialog.visible;
}

// Get input text (for input dialogs)
const char* win31_dialogs_get_input(void) {
    return dialog.input_text;
}
