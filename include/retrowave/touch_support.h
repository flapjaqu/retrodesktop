#ifndef RETROWAVE_TOUCH_SUPPORT_H
#define RETROWAVE_TOUCH_SUPPORT_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Gesture types
typedef enum {
    GESTURE_NONE,
    GESTURE_TAP,
    GESTURE_DOUBLE_TAP,
    GESTURE_LONG_PRESS,
    GESTURE_DRAG,
    GESTURE_SWIPE_LEFT,
    GESTURE_SWIPE_RIGHT,
    GESTURE_SWIPE_UP,
    GESTURE_SWIPE_DOWN,
    GESTURE_PINCH_IN,
    GESTURE_PINCH_OUT,
    GESTURE_ROTATE,
    GESTURE_TWO_FINGER_SWIPE_LEFT,
    GESTURE_TWO_FINGER_SWIPE_RIGHT,
    GESTURE_TWO_FINGER_SWIPE_UP,
    GESTURE_TWO_FINGER_SWIPE_DOWN,
    GESTURE_THREE_FINGER_SWIPE_LEFT,
    GESTURE_THREE_FINGER_SWIPE_RIGHT,
    GESTURE_THREE_FINGER_SWIPE_UP,
    GESTURE_THREE_FINGER_SWIPE_DOWN
} GestureType;

// Touch event structure
typedef struct {
    GestureType type;
    double x, y;
    double delta;
    int num_fingers;
    unsigned long timestamp;
} TouchEvent;

// Touch callback
typedef void (*TouchCallback)(TouchEvent *event, void *data);

// Initialize touch support
bool touch_init(Display *dpy, Window root, int screen);

// Cleanup touch support
void touch_cleanup(void);

// Set touch callback
void touch_set_callback(TouchCallback callback, void *data);

// Handle XInput2 events
bool touch_handle_event(XEvent *ev);

// State queries
bool touch_is_available(void);
int touch_get_active_count(void);
GestureType touch_get_current_gesture(void);
const char* touch_get_gesture_name(GestureType type);

#endif // RETROWAVE_TOUCH_SUPPORT_H
