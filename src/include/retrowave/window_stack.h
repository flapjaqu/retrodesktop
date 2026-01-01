#ifndef RETROWAVE_WINDOW_STACK_H
#define RETROWAVE_WINDOW_STACK_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct WindowNode {
    Window window;
    bool is_mapped;
    struct WindowNode* prev;
    struct WindowNode* next;
} WindowNode;

typedef struct {
    WindowNode* nodes;
    WindowNode* top;
    WindowNode* bottom;
    Window focused_window;
    size_t capacity;
    size_t count;
} WindowStack;

// Window stack functions
void window_stack_init(WindowStack* stack, size_t capacity);
void window_stack_cleanup(WindowStack* stack);
void window_stack_add(WindowStack* stack, Window window);
void window_stack_remove(WindowStack* stack, Window window);
void window_stack_raise(WindowStack* stack, Window window);
void window_stack_lower(WindowStack* stack, Window window);
Window window_stack_above(const WindowStack* stack, Window window);
Window window_stack_below(const WindowStack* stack, Window window);
void window_stack_set_focus(WindowStack* stack, Window window);
Window window_stack_get_focus(const WindowStack* stack);
bool window_stack_contains(const WindowStack* stack, Window window);
Window* window_stack_get_windows(const WindowStack* stack, size_t* count);
Window window_stack_at(const WindowStack* stack, size_t index);

#endif // RETROWAVE_WINDOW_STACK_H
