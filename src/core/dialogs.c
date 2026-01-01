#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "retrowave/dialogs.h"
#include "retrowave/theme.h"

#define DIALOG_WIDTH 400
#define DIALOG_HEIGHT 200
#define BUTTON_WIDTH 80
#define BUTTON_HEIGHT 25
#define PADDING 20
#define BUTTON_SPACING 10


static const char* message_titles[] = {
    "Information",
    "Warning", 
    "Error",
    "Question"
};

bool dialog_init(DialogManager* dm, Display* display, Window parent) {
    if (!dm || !display) return false;
    
    dm->display = display;
    dm->parent = parent;
    dm->active_dialog = NULL;
    dm->dialog_count = 0;
    
    // Load theme colors (simplified retro theme)
    dm->bg_color = 0xC0C0C0; // Light gray
    dm->fg_color = 0x000000; // Black
    dm->border_color = 0x808080; // Gray
    dm->button_color = 0xD0D0D0; // Light gray
    dm->button_hover_color = 0xE0E0E0; // Very light gray
    
    // Create graphics context
    XGCValues gcv;
    gcv.foreground = dm->fg_color;
    gcv.background = dm->bg_color;
    gcv.graphics_exposures = False;
    dm->gc = XCreateGC(display, parent, GCForeground | GCBackground | GCGraphicsExposures, &gcv);
    
    // Load font
    dm->font = XLoadQueryFont(display, "-*-fixed-medium-r-*-*-12-*-*-*-*-*-*-*");
    if (!dm->font) {
        dm->font = XLoadQueryFont(display, "fixed");
    }
    
    if (dm->font) {
        XSetFont(display, dm->gc, dm->font->fid);
    }
    
    return true;
}

void dialog_cleanup(DialogManager* dm) {
    if (!dm) return;
    
    if (dm->active_dialog) {
        dialog_destroy(dm, dm->active_dialog);
    }
    
    if (dm->gc) {
        XFreeGC(dm->display, dm->gc);
    }
    
    if (dm->font) {
        XFreeFont(dm->display, dm->font);
    }
}

Dialog* dialog_create(DialogManager* dm, DialogType type) {
    Dialog* dialog = calloc(1, sizeof(Dialog));
    if (!dialog) return NULL;
    
    dialog->type = type;
    dialog->active = true;
    
    // Create dialog window
    int screen = DefaultScreen(dm->display);
    int screen_width = DisplayWidth(dm->display, screen);
    int screen_height = DisplayHeight(dm->display, screen);
    
    XSetWindowAttributes swa;
    swa.background_pixel = dm->bg_color;
    swa.border_pixel = dm->border_color;
    swa.event_mask = ExposureMask | KeyPressMask | ButtonPressMask | ButtonReleaseMask | StructureNotifyMask;
    swa.override_redirect = True; // Make it a popup
    
    dialog->window = XCreateWindow(
        dm->display,
        RootWindow(dm->display, screen),
        0, 0, DIALOG_WIDTH, DIALOG_HEIGHT,
        2, // border width
        CopyFromParent,
        InputOutput,
        CopyFromParent,
        CWBackPixel | CWBorderPixel | CWEventMask | CWOverrideRedirect,
        &swa
    );
    
    dialog_position_centered(dm, dialog, screen_width, screen_height);
    
    // Set window title and properties
    XTextProperty window_name;
    char* title = dialog->title ? dialog->title : "Dialog";
    XStringListToTextProperty(&title, 1, &window_name);
    XSetWMName(dm->display, dialog->window, &window_name);
    
    // Make dialog modal
    XSetTransientForHint(dm->display, dialog->window, dm->parent);
    
    return dialog;
}

void dialog_destroy(DialogManager* dm, Dialog* dialog) {
    if (!dialog) return;
    
    if (dialog->window) {
        XDestroyWindow(dm->display, dialog->window);
    }
    
    if (dialog->title) free(dialog->title);
    if (dialog->message) free(dialog->message);
    if (dialog->default_path) free(dialog->default_path);
    if (dialog->default_text) free(dialog->default_text);
    if (dialog->result.file_path) free(dialog->result.file_path);
    if (dialog->result.text_input) free(dialog->result.text_input);
    
    free(dialog);
}

void dialog_position_centered(DialogManager* dm, Dialog* dialog, int screen_width, int screen_height) {
    int x = (screen_width - DIALOG_WIDTH) / 2;
    int y = (screen_height - DIALOG_HEIGHT) / 2;
    XMoveWindow(dm->display, dialog->window, x, y);
}

void dialog_render(DialogManager* dm, Dialog* dialog) {
    if (!dialog || !dialog->window) return;
    
    // Clear background
    XClearWindow(dm->display, dialog->window);
    
    // Draw border
    XDrawRectangle(dm->display, dialog->window, dm->gc, 0, 0, DIALOG_WIDTH-1, DIALOG_HEIGHT-1);
    
    // Draw title
    if (dialog->title) {
        int title_y = 20;
        XDrawString(dm->display, dialog->window, dm->gc, PADDING, title_y, 
                    dialog->title, strlen(dialog->title));
    }
    
    // Draw message/content based on dialog type
    int content_y = 50;
    
    switch (dialog->type) {
        case DIALOG_MESSAGE:
            if (dialog->message) {
                XDrawString(dm->display, dialog->window, dm->gc, PADDING, content_y,
                            dialog->message, strlen(dialog->message));
            }
            break;
            
        case DIALOG_FILE_PICKER:
            XDrawString(dm->display, dialog->window, dm->gc, PADDING, content_y,
                        "File picker (simplified)", 23);
            break;
            
        case DIALOG_COLOR_PICKER:
            XDrawString(dm->display, dialog->window, dm->gc, PADDING, content_y,
                        "Color picker (simplified)", 24);
            // Draw color preview
            XSetForeground(dm->display, dm->gc, dialog->default_color);
            XFillRectangle(dm->display, dialog->window, dm->gc, 
                          PADDING, content_y + 10, 50, 50);
            XSetForeground(dm->display, dm->gc, dm->fg_color);
            break;
            
        case DIALOG_INPUT:
            XDrawString(dm->display, dialog->window, dm->gc, PADDING, content_y,
                        dialog->message ? dialog->message : "Enter text:", 
                        dialog->message ? strlen(dialog->message) : 11);
            // Draw input box
            XDrawRectangle(dm->display, dialog->window, dm->gc, 
                          PADDING, content_y + 10, DIALOG_WIDTH - 2*PADDING, 25);
            if (dialog->default_text) {
                XDrawString(dm->display, dialog->window, dm->gc, PADDING + 5, content_y + 25,
                            dialog->default_text, strlen(dialog->default_text));
            }
            break;
    }
    
    // Draw buttons
    int button_y = DIALOG_HEIGHT - BUTTON_HEIGHT - PADDING;
    int button_count = 2; // OK + Cancel by default
    int total_button_width = button_count * BUTTON_WIDTH + (button_count - 1) * BUTTON_SPACING;
    int start_x = (DIALOG_WIDTH - total_button_width) / 2;
    
    // Draw OK button
    XFillRectangle(dm->display, dialog->window, dm->gc, 
                   start_x, button_y, BUTTON_WIDTH, BUTTON_HEIGHT);
    XDrawRectangle(dm->display, dialog->window, dm->gc, 
                   start_x, button_y, BUTTON_WIDTH, BUTTON_HEIGHT);
    XSetForeground(dm->display, dm->gc, dm->bg_color);
    XDrawString(dm->display, dialog->window, dm->gc, 
                start_x + 25, button_y + 17, "OK", 2);
    XSetForeground(dm->display, dm->gc, dm->fg_color);
    
    // Draw Cancel button
    int cancel_x = start_x + BUTTON_WIDTH + BUTTON_SPACING;
    XFillRectangle(dm->display, dialog->window, dm->gc, 
                   cancel_x, button_y, BUTTON_WIDTH, BUTTON_HEIGHT);
    XDrawRectangle(dm->display, dialog->window, dm->gc, 
                   cancel_x, button_y, BUTTON_WIDTH, BUTTON_HEIGHT);
    XSetForeground(dm->display, dm->gc, dm->bg_color);
    XDrawString(dm->display, dialog->window, dm->gc, 
                cancel_x + 15, button_y + 17, "Cancel", 6);
    XSetForeground(dm->display, dm->gc, dm->fg_color);
}

DialogResult dialog_show_message(DialogManager* dm, MessageType type, const char* title, const char* message) {
    Dialog* dialog = dialog_create(dm, DIALOG_MESSAGE);
    if (!dialog) {
        DialogResult result = {0};
        return result;
    }
    
    dialog->msg_type = type;
    dialog->title = strdup(title ? title : message_titles[type]);
    dialog->message = strdup(message ? message : "");
    
    dm->active_dialog = dialog;
    
    // Show dialog
    XMapWindow(dm->display, dialog->window);
    XFlush(dm->display);
    
    // Simple event loop for modal dialog
    XEvent event;
    bool running = true;
    dialog->result.accepted = false;
    dialog->result.button_pressed = DIALOG_CANCEL;
    
    while (running) {
        XNextEvent(dm->display, &event);
        
        if (event.type == ButtonPress) {
            int x = event.xbutton.x;
            int y = event.xbutton.y;
            
            // Check button clicks
            int button_y = DIALOG_HEIGHT - BUTTON_HEIGHT - PADDING;
            int total_button_width = 2 * BUTTON_WIDTH + BUTTON_SPACING;
            int start_x = (DIALOG_WIDTH - total_button_width) / 2;
            
            // OK button
            if (x >= start_x && x < start_x + BUTTON_WIDTH &&
                y >= button_y && y < button_y + BUTTON_HEIGHT) {
                dialog->result.accepted = true;
                dialog->result.button_pressed = DIALOG_OK;
                running = false;
            }
            // Cancel button
            else if (x >= start_x + BUTTON_WIDTH + BUTTON_SPACING &&
                     x < start_x + BUTTON_WIDTH + BUTTON_SPACING + BUTTON_WIDTH &&
                     y >= button_y && y < button_y + BUTTON_HEIGHT) {
                dialog->result.button_pressed = DIALOG_CANCEL;
                running = false;
            }
        }
        else if (event.type == KeyPress) {
            KeySym keysym = XLookupKeysym(&event.xkey, 0);
            if (keysym == XK_Return || keysym == XK_KP_Enter) {
                dialog->result.accepted = true;
                dialog->result.button_pressed = DIALOG_OK;
                running = false;
            }
            else if (keysym == XK_Escape) {
                dialog->result.button_pressed = DIALOG_CANCEL;
                running = false;
            }
        }
    }
    
    DialogResult result = dialog->result;
    dialog_destroy(dm, dialog);
    dm->active_dialog = NULL;
    
    return result;
}

DialogResult dialog_show_file_picker(DialogManager* dm, const char* title, const char* default_path) {
    Dialog* dialog = dialog_create(dm, DIALOG_FILE_PICKER);
    if (!dialog) {
        DialogResult result = {0};
        return result;
    }
    
    dialog->title = strdup(title ? title : "Select File");
    dialog->default_path = strdup(default_path ? default_path : "~");
    
    dm->active_dialog = dialog;
    
    // Show dialog
    XMapWindow(dm->display, dialog->window);
    XFlush(dm->display);
    
    // Simple event loop
    XEvent event;
    bool running = true;
    dialog->result.accepted = false;
    dialog->result.button_pressed = DIALOG_CANCEL;
    
    while (running) {
        XNextEvent(dm->display, &event);
        
        if (event.type == ButtonPress) {
            int x = event.xbutton.x;
            int y = event.xbutton.y;
            
            int button_y = DIALOG_HEIGHT - BUTTON_HEIGHT - PADDING;
            int total_button_width = 2 * BUTTON_WIDTH + BUTTON_SPACING;
            int start_x = (DIALOG_WIDTH - total_button_width) / 2;
            
            if (x >= start_x && x < start_x + BUTTON_WIDTH &&
                y >= button_y && y < button_y + BUTTON_HEIGHT) {
                dialog->result.accepted = true;
                dialog->result.button_pressed = DIALOG_OK;
                dialog->result.file_path = strdup(dialog->default_path);
                running = false;
            }
        }
        else if (event.type == KeyPress) {
            KeySym keysym = XLookupKeysym(&event.xkey, 0);
            if (keysym == XK_Escape) {
                dialog->result.button_pressed = DIALOG_CANCEL;
                running = false;
            }
        }
    }
    
    DialogResult result = dialog->result;
    dialog_destroy(dm, dialog);
    dm->active_dialog = NULL;
    
    return result;
}

DialogResult dialog_show_color_picker(DialogManager* dm, const char* title, unsigned long default_color) {
    Dialog* dialog = dialog_create(dm, DIALOG_COLOR_PICKER);
    if (!dialog) {
        DialogResult result = {0};
        return result;
    }
    
    dialog->title = strdup(title ? title : "Select Color");
    dialog->default_color = default_color;
    
    dm->active_dialog = dialog;
    
    // Show dialog
    XMapWindow(dm->display, dialog->window);
    XFlush(dm->display);
    
    // Simple event loop
    XEvent event;
    bool running = true;
    dialog->result.accepted = false;
    dialog->result.button_pressed = DIALOG_CANCEL;
    dialog->result.color = default_color;
    
    while (running) {
        XNextEvent(dm->display, &event);
        
        if (event.type == ButtonPress) {
            int x = event.xbutton.x;
            int y = event.xbutton.y;
            
            // Check color area click
            if (x >= PADDING && x < PADDING + 50 &&
                y >= 60 && y < 110) {
                // Simple color cycling
                dialog->default_color = (dialog->default_color + 0x404040) & 0xFFFFFF;
                dialog_render(dm, dialog);
                XFlush(dm->display);
            }
            
            int button_y = DIALOG_HEIGHT - BUTTON_HEIGHT - PADDING;
            int total_button_width = 2 * BUTTON_WIDTH + BUTTON_SPACING;
            int start_x = (DIALOG_WIDTH - total_button_width) / 2;
            
            if (x >= start_x && x < start_x + BUTTON_WIDTH &&
                y >= button_y && y < button_y + BUTTON_HEIGHT) {
                dialog->result.accepted = true;
                dialog->result.button_pressed = DIALOG_OK;
                dialog->result.color = dialog->default_color;
                running = false;
            }
        }
        else if (event.type == KeyPress) {
            KeySym keysym = XLookupKeysym(&event.xkey, 0);
            if (keysym == XK_Escape) {
                dialog->result.button_pressed = DIALOG_CANCEL;
                running = false;
            }
        }
    }
    
    DialogResult result = dialog->result;
    dialog_destroy(dm, dialog);
    dm->active_dialog = NULL;
    
    return result;
}

DialogResult dialog_show_input(DialogManager* dm, const char* title, const char* message, const char* default_text) {
    Dialog* dialog = dialog_create(dm, DIALOG_INPUT);
    if (!dialog) {
        DialogResult result = {0};
        return result;
    }
    
    dialog->title = strdup(title ? title : "Input");
    dialog->message = strdup(message ? message : "Enter text:");
    dialog->default_text = strdup(default_text ? default_text : "");
    
    dm->active_dialog = dialog;
    
    // Show dialog
    XMapWindow(dm->display, dialog->window);
    XFlush(dm->display);
    
    // Simple event loop
    XEvent event;
    bool running = true;
    dialog->result.accepted = false;
    dialog->result.button_pressed = DIALOG_CANCEL;
    
    while (running) {
        XNextEvent(dm->display, &event);
        
        if (event.type == ButtonPress) {
            int x = event.xbutton.x;
            int y = event.xbutton.y;
            
            int button_y = DIALOG_HEIGHT - BUTTON_HEIGHT - PADDING;
            int total_button_width = 2 * BUTTON_WIDTH + BUTTON_SPACING;
            int start_x = (DIALOG_WIDTH - total_button_width) / 2;
            
            if (x >= start_x && x < start_x + BUTTON_WIDTH &&
                y >= button_y && y < button_y + BUTTON_HEIGHT) {
                dialog->result.accepted = true;
                dialog->result.button_pressed = DIALOG_OK;
                dialog->result.text_input = strdup(dialog->default_text);
                running = false;
            }
        }
        else if (event.type == KeyPress) {
            KeySym keysym = XLookupKeysym(&event.xkey, 0);
            if (keysym == XK_Escape) {
                dialog->result.button_pressed = DIALOG_CANCEL;
                running = false;
            }
        }
    }
    
    DialogResult result = dialog->result;
    dialog_destroy(dm, dialog);
    dm->active_dialog = NULL;
    
    return result;
}

bool dialog_handle_event(DialogManager* dm, XEvent* event) {
    if (!dm || !dm->active_dialog || !event) return false;
    
    Dialog* dialog = dm->active_dialog;
    
    if (event->type == Expose) {
        dialog_render(dm, dialog);
        return true;
    }
    
    return false;
}
