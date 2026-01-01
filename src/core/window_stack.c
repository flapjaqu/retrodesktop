#include "retrowave/window_stack.h"
#include <stdlib.h>
#include <string.h>

// Initialize window stack with a given capacity
void window_stack_init(WindowStack* stack, size_t capacity) {
    if (!stack) return;
    
    stack->top = NULL;
    stack->bottom = NULL;
    stack->focused_window = None;
    stack->capacity = capacity;
    stack->count = 0;
    
    // Allocate node pool
    stack->nodes = (WindowNode*)calloc(capacity, sizeof(WindowNode));
    
    // Initialize free list
    for (size_t i = 0; i < capacity - 1; i++) {
        stack->nodes[i].next = &stack->nodes[i + 1];
    }
    stack->nodes[capacity - 1].next = NULL;
}

// Free resources used by the window stack
void window_stack_cleanup(WindowStack* stack) {
    if (!stack) return;
    
    free(stack->nodes);
    stack->nodes = NULL;
    stack->top = NULL;
    stack->bottom = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

// Get a free node from the pool
static WindowNode* get_free_node(WindowStack* stack) {
    if (!stack || stack->count >= stack->capacity) {
        return NULL;
    }
    
    // Find first unused node
    for (size_t i = 0; i < stack->capacity; i++) {
        if (stack->nodes[i].window == None) {
            return &stack->nodes[i];
        }
    }
    
    return NULL;
}

// Add a window to the top of the stack
void window_stack_add(WindowStack* stack, Window window) {
    if (!stack || window == None || window_stack_contains(stack, window)) {
        return;
    }
    
    WindowNode* node = get_free_node(stack);
    if (!node) return;
    
    // Initialize node
    node->window = window;
    node->is_mapped = true;
    node->prev = NULL;
    node->next = stack->top;
    
    if (stack->top) {
        stack->top->prev = node;
    }
    
    stack->top = node;
    
    if (!stack->bottom) {
        stack->bottom = node;
    }
    
    stack->count++;
    
    // Set focus to the newly added window
    window_stack_set_focus(stack, window);
}

// Remove a window from the stack
void window_stack_remove(WindowStack* stack, Window window) {
    if (!stack || window == None || stack->count == 0) {
        return;
    }
    
    // Find the node
    WindowNode* node = NULL;
    for (size_t i = 0; i < stack->capacity; i++) {
        if (stack->nodes[i].window == window) {
            node = &stack->nodes[i];
            break;
        }
    }
    
    if (!node) return;
    
    // Remove from linked list
    if (node->prev) {
        node->prev->next = node->next;
    } else {
        stack->top = node->next;
    }
    
    if (node->next) {
        node->next->prev = node->prev;
    } else {
        stack->bottom = node->prev;
    }
    
    // Clear the node
    node->window = None;
    node->is_mapped = false;
    node->prev = NULL;
    node->next = NULL;
    
    stack->count--;
    
    // Update focus if needed
    if (window == stack->focused_window) {
        stack->focused_window = (stack->top) ? stack->top->window : None;
    }
}

// Move a window to the top of the stack
void window_stack_raise(WindowStack* stack, Window window) {
    if (!stack || window == None || stack->count <= 1 || 
        (stack->top && stack->top->window == window)) {
        return;
    }
    
    // Remove and re-add to move to top
    window_stack_remove(stack, window);
    window_stack_add(stack, window);
}

// Move a window to the bottom of the stack
void window_stack_lower(WindowStack* stack, Window window) {
    if (!stack || window == None || stack->count <= 1 || 
        (stack->bottom && stack->bottom->window == window)) {
        return;
    }
    
    // Find the node
    WindowNode* node = NULL;
    for (size_t i = 0; i < stack->capacity; i++) {
        if (stack->nodes[i].window == window) {
            node = &stack->nodes[i];
            break;
        }
    }
    
    if (!node) return;
    
    // Remove from current position
    if (node->prev) {
        node->prev->next = node->next;
    } else {
        stack->top = node->next;
    }
    
    if (node->next) {
        node->next->prev = node->prev;
    } else {
        stack->bottom = node->prev;
    }
    
    // Add to bottom
    node->prev = stack->bottom;
    node->next = NULL;
    
    if (stack->bottom) {
        stack->bottom->next = node;
    } else {
        stack->top = node;
    }
    
    stack->bottom = node;
}

// Get the window above the specified window in the stack
Window window_stack_above(const WindowStack* stack, Window window) {
    if (!stack || window == None || !stack->top) {
        return None;
    }
    
    // Find the node
    for (size_t i = 0; i < stack->capacity; i++) {
        if (stack->nodes[i].window == window) {
            // Return the window above this one
            return (stack->nodes[i].next) ? stack->nodes[i].next->window : None;
        }
    }
    
    return None;
}

// Get the window below the specified window in the stack
Window window_stack_below(const WindowStack* stack, Window window) {
    if (!stack || window == None || !stack->bottom) {
        return None;
    }
    
    // Find the node
    for (size_t i = 0; i < stack->capacity; i++) {
        if (stack->nodes[i].window == window) {
            // Return the window below this one
            return (stack->nodes[i].prev) ? stack->nodes[i].prev->window : None;
        }
    }
    
    return None;
}

// Set the focused window
void window_stack_set_focus(WindowStack* stack, Window window) {
    if (!stack) return;
    
    // Only set focus if the window is in the stack
    if (window == None || window_stack_contains(stack, window)) {
        stack->focused_window = window;
    }
}

// Get the currently focused window
Window window_stack_get_focus(const WindowStack* stack) {
    return (stack) ? stack->focused_window : None;
}

// Check if a window is in the stack
bool window_stack_contains(const WindowStack* stack, Window window) {
    if (!stack || window == None) return false;
    
    for (size_t i = 0; i < stack->capacity; i++) {
        if (stack->nodes[i].window == window) {
            return true;
        }
    }
    
    return false;
}

// Get an array of all windows in top-to-bottom order
Window* window_stack_get_windows(const WindowStack* stack, size_t* count) {
    if (!stack || !count) return NULL;
    
    *count = stack->count;
    if (*count == 0) return NULL;
    
    Window* windows = (Window*)malloc(sizeof(Window) * (*count));
    if (!windows) return NULL;
    
    size_t i = 0;
    WindowNode* current = stack->top;
    while (current) {
        windows[i++] = current->window;
        current = current->next;
    }
    
    return windows;
}

// Get the window at the specified position in the stack (0 = top)
Window window_stack_at(const WindowStack* stack, size_t index) {
    if (!stack || index >= stack->count) {
        return None;
    }
    
    WindowNode* current = stack->top;
    for (size_t i = 0; i < index && current; i++) {
        current = current->next;
    }
    
    return (current) ? current->window : None;
}
