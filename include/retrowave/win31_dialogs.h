#ifndef RETROWAVE_WIN31_DIALOGS_H
#define RETROWAVE_WIN31_DIALOGS_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Dialog types
typedef enum {
    DIALOG_INFO,
    DIALOG_WARNING,
    DIALOG_ERROR,
    DIALOG_QUESTION,
    DIALOG_INPUT
} DialogType;

// Dialog result
typedef struct {
    int button;           // Button index clicked (-1 if cancelled)
    const char *input_text;  // Input text (for input dialogs)
} DialogResult;

// Dialog callback
typedef void (*DialogCallback)(DialogResult *result, void *data);

// Initialize dialog system
void win31_dialogs_init(Display *dpy, Window root, int screen);

// Cleanup dialog system
void win31_dialogs_cleanup(void);

// Show message box
void win31_message_box(const char *title, const char *message, DialogType type,
                       DialogCallback callback, void *data);

// Show input dialog
void win31_input_dialog(const char *title, const char *prompt, const char *default_value,
                        DialogCallback callback, void *data);

// Handle dialog events
bool win31_dialogs_handle_event(XEvent *ev);

// State queries
bool win31_dialogs_is_visible(void);
const char* win31_dialogs_get_input(void);

#endif // RETROWAVE_WIN31_DIALOGS_H
