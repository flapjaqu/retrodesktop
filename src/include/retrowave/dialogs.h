#ifndef RETROWAVE_DIALOGS_H
#define RETROWAVE_DIALOGS_H

#include <X11/Xlib.h>
#include <stdbool.h>

typedef enum {
    MESSAGE_INFO,
    MESSAGE_WARNING,
    MESSAGE_ERROR
} MessageType;

typedef enum {
    DIALOG_OK,
    DIALOG_CANCEL,
    DIALOG_YES,
    DIALOG_NO
} DialogButton;

typedef struct {
    bool accepted;
    DialogButton button_pressed;
    char *file_path;
    char *text_input;
    unsigned long color;
} DialogResult;

typedef enum {
    DIALOG_MESSAGE,
    DIALOG_FILE_PICKER,
    DIALOG_COLOR_PICKER,
    DIALOG_INPUT
} DialogType;

typedef struct {
    DialogType type;
    MessageType msg_type;
    Window window;
    bool active;
    char *title;
    char *message;
    char *default_path;
    char *default_text;
    unsigned long default_color;
    DialogResult result;
} Dialog;

typedef struct {
    Display *display;
    Window parent;
    Dialog *active_dialog;
    int dialog_count;
    GC gc;
    XFontStruct *font;
    unsigned long bg_color;
    unsigned long fg_color;
    unsigned long border_color;
    unsigned long button_color;
    unsigned long button_hover_color;
} DialogManager;

// Dialog functions
void dialog_cleanup(DialogManager *dm);
Dialog* dialog_create(DialogManager* dm, DialogType type);
void dialog_destroy(DialogManager* dm, Dialog* dialog);
void dialog_position_centered(DialogManager* dm, Dialog* dialog, int screen_width, int screen_height);
void dialog_render(DialogManager* dm, Dialog* dialog);
DialogResult dialog_show_message(DialogManager* dm, MessageType type, const char* title, const char* message);
DialogResult dialog_show_file_picker(DialogManager* dm, const char* title, const char* default_path);
DialogResult dialog_show_color_picker(DialogManager* dm, const char* title, unsigned long default_color);
DialogResult dialog_show_input(DialogManager* dm, const char* title, const char* message, const char* default_text);
bool dialog_handle_event(DialogManager* dm, XEvent* event);
bool dialog_init(DialogManager* dm, Display* display, Window parent);

#endif // RETROWAVE_DIALOGS_H
