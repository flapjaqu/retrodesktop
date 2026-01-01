#ifndef RETROWAVE_SWITCHER_H
#define RETROWAVE_SWITCHER_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include "retrowave/window_stack.h"

// Switcher window structure
typedef struct {
    Window window;              // The switcher overlay window
    bool active;                // Whether switcher is currently active
    int current_index;          // Currently selected window index
    Window* windows;            // Array of windows to switch between
    size_t window_count;        // Number of windows in the list
    Window selected_window;     // Currently selected window
    GC gc;                      // Graphics context for rendering
    XFontStruct* font;          // Font for text rendering
    int item_height;            // Height of each window item
    int max_width;              // Maximum width of the switcher
    int max_items;              // Maximum number of items to display
} Switcher;

// Switcher manager
typedef struct {
    Display* display;
    Window root;
    int screen;
    Switcher switcher;
    WindowStack* window_stack;  // Reference to window stack
    unsigned long bg_color;      // Background color
    unsigned long fg_color;      // Foreground color
    unsigned long border_color; // Border color
    unsigned long selected_color; // Selected item color
} SwitcherManager;

// Initialize switcher system
bool switcher_init(SwitcherManager* sm, Display* display, Window root, int screen, WindowStack* window_stack);

// Cleanup switcher system
void switcher_cleanup(SwitcherManager* sm);

// Show/hide switcher
void switcher_show(SwitcherManager* sm);
void switcher_hide(SwitcherManager* sm);

// Navigate through windows
void switcher_next(SwitcherManager* sm);     // Move to next window (Tab)
void switcher_prev(SwitcherManager* sm);     // Move to previous window (Shift+Tab)

// Select the current window and hide switcher
Window switcher_select(SwitcherManager* sm);

// Handle switcher events
bool switcher_handle_event(SwitcherManager* sm, XEvent* event);

// Check if switcher is active
bool switcher_is_active(const SwitcherManager* sm);

// Internal functions
void switcher_render(SwitcherManager* sm);
void switcher_update_window_list(SwitcherManager* sm);
void switcher_position_centered(SwitcherManager* sm);

#endif // RETROWAVE_SWITCHER_H
