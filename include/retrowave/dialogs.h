#ifndef RETROWAVE_DIALOGS_H
#define RETROWAVE_DIALOGS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Dialog types
typedef enum {
    DIALOG_MESSAGE,      // Message box (OK, Cancel, etc.)
    DIALOG_FILE_PICKER,  // File selection dialog
    DIALOG_COLOR_PICKER, // Color selection dialog
    DIALOG_INPUT         // Text input dialog
} DialogType;

// Message dialog types
typedef enum {
    MSG_INFO,
    MSG_WARNING,
    MSG_ERROR,
    MSG_QUESTION
} MessageType;

// Dialog button types
typedef enum {
    BTN_OK,
    BTN_CANCEL,
    BTN_YES,
    BTN_NO,
    BTN_APPLY,
    BTN_CLOSE
} DialogButton;

// Dialog result structure
typedef struct {
    DialogType type;
    bool accepted;
    DialogButton button_pressed;
    char* file_path;        // For file picker
    char* text_input;       // For input dialog
    unsigned long color;    // For color picker (RGB format)
} DialogResult;

// Dialog window structure
typedef struct {
    Window window;
    DialogType type;
    MessageType msg_type;
    char* title;
    char* message;
    char* default_path;     // For file picker
    char* default_text;     // For input dialog
    unsigned long default_color; // For color picker
    DialogResult result;
    bool active;
} Dialog;

// Dialog manager
typedef struct {
    Display* display;
    Window parent;
    Dialog* active_dialog;
    int dialog_count;
    GC gc;
    XFontStruct* font;
    unsigned long bg_color;
    unsigned long fg_color;
    unsigned long border_color;
    unsigned long button_color;
    unsigned long button_hover_color;
} DialogManager;

// Initialize dialog system
bool dialog_init(DialogManager* dm, Display* display, Window parent);

// Cleanup dialog system
void dialog_cleanup(DialogManager* dm);

// Show dialogs
DialogResult dialog_show_message(DialogManager* dm, MessageType type, const char* title, const char* message);
DialogResult dialog_show_file_picker(DialogManager* dm, const char* title, const char* default_path);
DialogResult dialog_show_color_picker(DialogManager* dm, const char* title, unsigned long default_color);
DialogResult dialog_show_input(DialogManager* dm, const char* title, const char* message, const char* default_text);

// Handle dialog events
bool dialog_handle_event(DialogManager* dm, XEvent* event);

// Internal functions
Dialog* dialog_create(DialogManager* dm, DialogType type);
void dialog_destroy(DialogManager* dm, Dialog* dialog);
void dialog_render(DialogManager* dm, Dialog* dialog);
void dialog_position_centered(DialogManager* dm, Dialog* dialog, int screen_width, int screen_height);

#endif // RETROWAVE_DIALOGS_H
