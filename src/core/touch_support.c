// Touch Screen Support - XInput2 based touch handling for Win3.1 WM
#include "retrowave/touch_support.h"
#include "retrowave/win31_theme.h"
#include <X11/Xlib.h>
#include <X11/extensions/XInput2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAX_TOUCH_POINTS 10
#define SWIPE_THRESHOLD 100
#define PINCH_THRESHOLD 50
#define LONG_PRESS_MS 500
#define DOUBLE_TAP_MS 300

// Touch point state
typedef struct {
    int id;
    bool active;
    double start_x, start_y;
    double current_x, current_y;
    double prev_x, prev_y;
    Time start_time;
    Time last_time;
    Window target_window;
} TouchPoint;

// Gesture state
typedef struct {
    GestureType current_gesture;
    bool gesture_started;
    double gesture_start_x, gesture_start_y;
    double pinch_start_distance;
    double pinch_current_distance;
    double rotation_start_angle;
    int num_fingers;
} GestureState;

// Touch manager
static struct {
    Display *display;
    Window root;
    int screen;
    
    bool xi2_available;
    int xi2_opcode;
    int xi2_event_base;
    int xi2_error_base;
    
    TouchPoint points[MAX_TOUCH_POINTS];
    int num_active_points;
    
    GestureState gesture;
    
    TouchCallback callback;
    void *callback_data;
    
    // Long press detection
    bool long_press_pending;
    Time long_press_start;
    int long_press_x, long_press_y;
    
    // Double tap detection
    Time last_tap_time;
    int last_tap_x, last_tap_y;
    
    bool initialized;
} touch = {0};

// Calculate distance between two points
static double point_distance(double x1, double y1, double x2, double y2) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    return sqrt(dx * dx + dy * dy);
}

// Calculate angle between two points
static double point_angle(double x1, double y1, double x2, double y2) {
    return atan2(y2 - y1, x2 - x1);
}

// Find touch point by ID
static TouchPoint* find_touch_point(int id) {
    for (int i = 0; i < MAX_TOUCH_POINTS; i++) {
        if (touch.points[i].active && touch.points[i].id == id) {
            return &touch.points[i];
        }
    }
    return NULL;
}

// Allocate new touch point
static TouchPoint* alloc_touch_point(int id) {
    for (int i = 0; i < MAX_TOUCH_POINTS; i++) {
        if (!touch.points[i].active) {
            touch.points[i].id = id;
            touch.points[i].active = true;
            touch.num_active_points++;
            return &touch.points[i];
        }
    }
    return NULL;
}

// Free touch point
static void free_touch_point(TouchPoint *point) {
    if (point && point->active) {
        point->active = false;
        touch.num_active_points--;
    }
}

// Detect gesture from touch points
static void detect_gesture(void) {
    GestureState *g = &touch.gesture;
    
    if (touch.num_active_points == 0) {
        g->current_gesture = GESTURE_NONE;
        g->gesture_started = false;
        return;
    }
    
    // Find active points
    TouchPoint *p1 = NULL, *p2 = NULL;
    for (int i = 0; i < MAX_TOUCH_POINTS && (!p1 || !p2); i++) {
        if (touch.points[i].active) {
            if (!p1) p1 = &touch.points[i];
            else if (!p2) p2 = &touch.points[i];
        }
    }
    
    g->num_fingers = touch.num_active_points;
    
    if (touch.num_active_points == 1 && p1) {
        // Single finger gestures
        double dx = p1->current_x - p1->start_x;
        double dy = p1->current_y - p1->start_y;
        double dist = point_distance(p1->start_x, p1->start_y, p1->current_x, p1->current_y);
        
        if (dist > SWIPE_THRESHOLD) {
            // Determine swipe direction
            if (fabs(dx) > fabs(dy)) {
                g->current_gesture = (dx > 0) ? GESTURE_SWIPE_RIGHT : GESTURE_SWIPE_LEFT;
            } else {
                g->current_gesture = (dy > 0) ? GESTURE_SWIPE_DOWN : GESTURE_SWIPE_UP;
            }
        } else {
            g->current_gesture = GESTURE_TAP;
        }
    }
    else if (touch.num_active_points == 2 && p1 && p2) {
        // Two finger gestures
        double current_dist = point_distance(p1->current_x, p1->current_y, 
                                             p2->current_x, p2->current_y);
        
        if (!g->gesture_started) {
            g->pinch_start_distance = current_dist;
            g->gesture_started = true;
        }
        
        g->pinch_current_distance = current_dist;
        double pinch_delta = current_dist - g->pinch_start_distance;
        
        if (fabs(pinch_delta) > PINCH_THRESHOLD) {
            g->current_gesture = (pinch_delta > 0) ? GESTURE_PINCH_OUT : GESTURE_PINCH_IN;
        } else {
            // Check for two-finger swipe
            double dx1 = p1->current_x - p1->start_x;
            double dy1 = p1->current_y - p1->start_y;
            double dx2 = p2->current_x - p2->start_x;
            double dy2 = p2->current_y - p2->start_y;
            
            // Both fingers moving in same direction
            if ((dx1 > 0) == (dx2 > 0) && (dy1 > 0) == (dy2 > 0)) {
                double avg_dx = (dx1 + dx2) / 2;
                double avg_dy = (dy1 + dy2) / 2;
                
                if (fabs(avg_dx) > SWIPE_THRESHOLD || fabs(avg_dy) > SWIPE_THRESHOLD) {
                    if (fabs(avg_dx) > fabs(avg_dy)) {
                        g->current_gesture = (avg_dx > 0) ? GESTURE_TWO_FINGER_SWIPE_RIGHT 
                                                          : GESTURE_TWO_FINGER_SWIPE_LEFT;
                    } else {
                        g->current_gesture = (avg_dy > 0) ? GESTURE_TWO_FINGER_SWIPE_DOWN
                                                          : GESTURE_TWO_FINGER_SWIPE_UP;
                    }
                }
            }
        }
    }
    else if (touch.num_active_points == 3) {
        // Three finger gestures (workspace switching)
        TouchPoint *points[3];
        int idx = 0;
        for (int i = 0; i < MAX_TOUCH_POINTS && idx < 3; i++) {
            if (touch.points[i].active) {
                points[idx++] = &touch.points[i];
            }
        }
        
        if (idx == 3) {
            double avg_dx = 0, avg_dy = 0;
            for (int i = 0; i < 3; i++) {
                avg_dx += points[i]->current_x - points[i]->start_x;
                avg_dy += points[i]->current_y - points[i]->start_y;
            }
            avg_dx /= 3;
            avg_dy /= 3;
            
            if (fabs(avg_dx) > SWIPE_THRESHOLD) {
                g->current_gesture = (avg_dx > 0) ? GESTURE_THREE_FINGER_SWIPE_RIGHT
                                                  : GESTURE_THREE_FINGER_SWIPE_LEFT;
            } else if (fabs(avg_dy) > SWIPE_THRESHOLD) {
                g->current_gesture = (avg_dy > 0) ? GESTURE_THREE_FINGER_SWIPE_DOWN
                                                  : GESTURE_THREE_FINGER_SWIPE_UP;
            }
        }
    }
}

// Send gesture event to callback
static void send_gesture_event(GestureType type, double x, double y, double delta) {
    if (touch.callback) {
        TouchEvent ev = {
            .type = type,
            .x = x,
            .y = y,
            .delta = delta,
            .num_fingers = touch.gesture.num_fingers,
            .timestamp = 0
        };
        touch.callback(&ev, touch.callback_data);
    }
}

// Initialize touch support
bool touch_init(Display *dpy, Window root, int screen) {
    touch.display = dpy;
    touch.root = root;
    touch.screen = screen;
    touch.initialized = true;
    
    // Check for XInput2
    int event, error;
    if (!XQueryExtension(dpy, "XInputExtension", &touch.xi2_opcode, &event, &error)) {
        printf("XInput extension not available\n");
        touch.xi2_available = false;
        return false;
    }
    
    // Check XInput2 version
    int major = 2, minor = 2;
    if (XIQueryVersion(dpy, &major, &minor) == BadRequest) {
        printf("XInput2 not available\n");
        touch.xi2_available = false;
        return false;
    }
    
    printf("XInput2 version %d.%d available\n", major, minor);
    touch.xi2_available = true;
    
    // Select touch events on root window
    XIEventMask mask;
    unsigned char mask_data[XIMaskLen(XI_LASTEVENT)] = {0};
    
    mask.deviceid = XIAllMasterDevices;
    mask.mask_len = sizeof(mask_data);
    mask.mask = mask_data;
    
    XISetMask(mask_data, XI_TouchBegin);
    XISetMask(mask_data, XI_TouchUpdate);
    XISetMask(mask_data, XI_TouchEnd);
    XISetMask(mask_data, XI_TouchOwnership);
    
    XISelectEvents(dpy, root, &mask, 1);
    
    // Initialize state
    memset(touch.points, 0, sizeof(touch.points));
    touch.num_active_points = 0;
    touch.gesture.current_gesture = GESTURE_NONE;
    
    printf("Touch support initialized\n");
    return true;
}

// Cleanup touch support
void touch_cleanup(void) {
    touch.initialized = false;
    touch.xi2_available = false;
    touch.num_active_points = 0;
}

// Set touch callback
void touch_set_callback(TouchCallback callback, void *data) {
    touch.callback = callback;
    touch.callback_data = data;
}

// Handle XInput2 events
bool touch_handle_event(XEvent *ev) {
    if (!touch.xi2_available) return false;
    
    XGenericEventCookie *cookie = &ev->xcookie;
    
    if (cookie->type != GenericEvent || cookie->extension != touch.xi2_opcode) {
        return false;
    }
    
    if (!XGetEventData(touch.display, cookie)) {
        return false;
    }
    
    bool handled = false;
    XIDeviceEvent *dev_ev = (XIDeviceEvent *)cookie->data;
    
    switch (cookie->evtype) {
        case XI_TouchBegin: {
            TouchPoint *point = alloc_touch_point(dev_ev->detail);
            if (point) {
                point->start_x = point->current_x = point->prev_x = dev_ev->root_x;
                point->start_y = point->current_y = point->prev_y = dev_ev->root_y;
                point->start_time = point->last_time = dev_ev->time;
                point->target_window = dev_ev->child ? dev_ev->child : dev_ev->root;
                
                // Check for double tap
                if (touch.num_active_points == 1) {
                    double tap_dist = point_distance(point->start_x, point->start_y,
                                                     touch.last_tap_x, touch.last_tap_y);
                    if (dev_ev->time - touch.last_tap_time < DOUBLE_TAP_MS && tap_dist < 50) {
                        send_gesture_event(GESTURE_DOUBLE_TAP, point->start_x, point->start_y, 0);
                    }
                    
                    // Start long press timer
                    touch.long_press_pending = true;
                    touch.long_press_start = dev_ev->time;
                    touch.long_press_x = point->start_x;
                    touch.long_press_y = point->start_y;
                }
                
                detect_gesture();
                handled = true;
            }
            break;
        }
        
        case XI_TouchUpdate: {
            TouchPoint *point = find_touch_point(dev_ev->detail);
            if (point) {
                point->prev_x = point->current_x;
                point->prev_y = point->current_y;
                point->current_x = dev_ev->root_x;
                point->current_y = dev_ev->root_y;
                point->last_time = dev_ev->time;
                
                // Cancel long press if moved too much
                if (touch.long_press_pending) {
                    double move_dist = point_distance(point->start_x, point->start_y,
                                                      point->current_x, point->current_y);
                    if (move_dist > 20) {
                        touch.long_press_pending = false;
                    }
                }
                
                detect_gesture();
                
                // Send drag event for single finger
                if (touch.num_active_points == 1 && touch.gesture.current_gesture == GESTURE_TAP) {
                    send_gesture_event(GESTURE_DRAG, point->current_x, point->current_y,
                                      point_distance(point->prev_x, point->prev_y,
                                                    point->current_x, point->current_y));
                }
                
                handled = true;
            }
            break;
        }
        
        case XI_TouchEnd: {
            TouchPoint *point = find_touch_point(dev_ev->detail);
            if (point) {
                // Check for long press
                if (touch.long_press_pending && touch.num_active_points == 1) {
                    if (dev_ev->time - touch.long_press_start >= LONG_PRESS_MS) {
                        send_gesture_event(GESTURE_LONG_PRESS, point->current_x, point->current_y, 0);
                    } else {
                        // Regular tap
                        send_gesture_event(GESTURE_TAP, point->current_x, point->current_y, 0);
                        touch.last_tap_time = dev_ev->time;
                        touch.last_tap_x = point->current_x;
                        touch.last_tap_y = point->current_y;
                    }
                    touch.long_press_pending = false;
                }
                
                // Send final gesture
                if (touch.gesture.current_gesture != GESTURE_NONE &&
                    touch.gesture.current_gesture != GESTURE_TAP) {
                    double delta = 0;
                    if (touch.gesture.current_gesture == GESTURE_PINCH_IN ||
                        touch.gesture.current_gesture == GESTURE_PINCH_OUT) {
                        delta = touch.gesture.pinch_current_distance - 
                                touch.gesture.pinch_start_distance;
                    }
                    send_gesture_event(touch.gesture.current_gesture,
                                      point->current_x, point->current_y, delta);
                }
                
                free_touch_point(point);
                detect_gesture();
                handled = true;
            }
            break;
        }
    }
    
    XFreeEventData(touch.display, cookie);
    return handled;
}

// Check if touch is available
bool touch_is_available(void) {
    return touch.xi2_available;
}

// Get number of active touch points
int touch_get_active_count(void) {
    return touch.num_active_points;
}

// Get current gesture
GestureType touch_get_current_gesture(void) {
    return touch.gesture.current_gesture;
}

// Get gesture name
const char* touch_get_gesture_name(GestureType type) {
    switch (type) {
        case GESTURE_NONE: return "None";
        case GESTURE_TAP: return "Tap";
        case GESTURE_DOUBLE_TAP: return "Double Tap";
        case GESTURE_LONG_PRESS: return "Long Press";
        case GESTURE_DRAG: return "Drag";
        case GESTURE_SWIPE_LEFT: return "Swipe Left";
        case GESTURE_SWIPE_RIGHT: return "Swipe Right";
        case GESTURE_SWIPE_UP: return "Swipe Up";
        case GESTURE_SWIPE_DOWN: return "Swipe Down";
        case GESTURE_PINCH_IN: return "Pinch In";
        case GESTURE_PINCH_OUT: return "Pinch Out";
        case GESTURE_ROTATE: return "Rotate";
        case GESTURE_TWO_FINGER_SWIPE_LEFT: return "Two Finger Swipe Left";
        case GESTURE_TWO_FINGER_SWIPE_RIGHT: return "Two Finger Swipe Right";
        case GESTURE_TWO_FINGER_SWIPE_UP: return "Two Finger Swipe Up";
        case GESTURE_TWO_FINGER_SWIPE_DOWN: return "Two Finger Swipe Down";
        case GESTURE_THREE_FINGER_SWIPE_LEFT: return "Three Finger Swipe Left";
        case GESTURE_THREE_FINGER_SWIPE_RIGHT: return "Three Finger Swipe Right";
        case GESTURE_THREE_FINGER_SWIPE_UP: return "Three Finger Swipe Up";
        case GESTURE_THREE_FINGER_SWIPE_DOWN: return "Three Finger Swipe Down";
        default: return "Unknown";
    }
}
