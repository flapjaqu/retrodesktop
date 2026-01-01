#ifndef RETROWAVE_WINDOW_STACK_H
#define RETROWAVE_WINDOW_STACK_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Window stacking order management
typedef struct WindowNode {
    Window window;              // X window ID
    struct WindowNode* prev;    // Previous window in stack
    struct WindowNode* next;    // Next window in stack
    bool is_mapped;             // Whether the window is currently mapped
} WindowNode;

typedef struct {
    WindowNode* top;            // Topmost (most recently used) window
    WindowNode* bottom;         // Bottommost (least recently used) window
    Window focused_window;      // Currently focused window
    WindowNode* nodes;          // Pool of window nodes
    size_t capacity;            // Maximum number of windows to track
    size_t count;              // Current number of tracked windows
} WindowStack;

// Initialize window stack with a given capacity
void window_stack_init(WindowStack* stack, size_t capacity);

// Free resources used by the window stack
void window_stack_cleanup(WindowStack* stack);

// Add a window to the top of the stack
void window_stack_add(WindowStack* stack, Window window);

// Remove a window from the stack
void window_stack_remove(WindowStack* stack, Window window);

// Move a window to the top of the stack
void window_stack_raise(WindowStack* stack, Window window);

// Move a window to the bottom of the stack
void window_stack_lower(WindowStack* stack, Window window);

// Get the window above the specified window in the stack
Window window_stack_above(const WindowStack* stack, Window window);

// Get the window below the specified window in the stack
Window window_stack_below(const WindowStack* stack, Window window);

// Set the focused window
void window_stack_set_focus(WindowStack* stack, Window window);

// Get the currently focused window
Window window_stack_get_focus(const WindowStack* stack);

// Check if a window is in the stack
bool window_stack_contains(const WindowStack* stack, Window window);

// Get an array of all windows in top-to-bottom order
// Caller is responsible for freeing the returned array
Window* window_stack_get_windows(const WindowStack* stack, size_t* count);

// Get the window at the specified position in the stack (0 = top)
Window window_stack_at(const WindowStack* stack, size_t index);

#endif // RETROWAVE_WINDOW_STACK_H
