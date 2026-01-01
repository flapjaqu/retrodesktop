#ifndef RETROWAVE_MONITOR_H
#define RETROWAVE_MONITOR_H

#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <stdbool.h>

// Monitor information structure
typedef struct {
    int id;                     // Monitor ID
    char* name;                 // Monitor name (e.g., "HDMI-1")
    int x, y;                  // Monitor position in virtual screen
    int width, height;          // Monitor resolution
    int width_mm, height_mm;    // Physical dimensions in millimeters
    bool primary;               // Whether this is the primary monitor
    bool active;                // Whether monitor is currently active
    Rotation rotation;          // Current rotation
    XRRScreenResources* screen_resources; // XRandR screen resources
    XRROutputInfo* output_info; // XRandR output info
    XRRCrtcInfo* crtc_info;     // XRandR CRTC info
} Monitor;

// Monitor manager
typedef struct {
    Display* display;
    Window root;
    int screen;
    Monitor* monitors;          // Array of monitors
    int monitor_count;          // Number of monitors
    int primary_monitor;         // Index of primary monitor
    int total_width;            // Total virtual screen width
    int total_height;           // Total virtual screen height
    bool xrandr_supported;      // Whether XRandR is supported
    int event_base;             // XRandR event base
    int error_base;             // XRandR error base
} MonitorManager;

// Monitor manager functions
bool monitor_manager_init(MonitorManager* mm, Display* display, Window root, int screen);
void monitor_manager_cleanup(MonitorManager* mm);

// Monitor detection and management
bool monitor_manager_detect(MonitorManager* mm);
bool monitor_manager_refresh(MonitorManager* mm);
int monitor_manager_get_count(const MonitorManager* mm);
Monitor* monitor_manager_get_primary(const MonitorManager* mm);
Monitor* monitor_manager_get_by_id(const MonitorManager* mm, int id);
Monitor* monitor_manager_get_by_name(const MonitorManager* mm, const char* name);
Monitor* monitor_manager_get_at_position(const MonitorManager* mm, int x, int y);

// Monitor configuration
bool monitor_manager_set_primary(MonitorManager* mm, int monitor_id);
bool monitor_manager_enable(MonitorManager* mm, int monitor_id);
bool monitor_manager_disable(MonitorManager* mm, int monitor_id);
bool monitor_manager_set_resolution(MonitorManager* mm, int monitor_id, int width, int height);
bool monitor_manager_set_position(MonitorManager* mm, int monitor_id, int x, int y);

// Event handling
bool monitor_manager_handle_event(MonitorManager* mm, XEvent* event);
void monitor_manager_update_layout(MonitorManager* mm);

// Utility functions
void monitor_manager_print_info(const MonitorManager* mm);
bool monitor_manager_is_multi_monitor(const MonitorManager* mm);
int monitor_manager_get_virtual_width(const MonitorManager* mm);
int monitor_manager_get_virtual_height(const MonitorManager* mm);

// Monitor geometry helpers
bool monitor_manager_get_monitor_bounds(const MonitorManager* mm, int monitor_id, 
                                        int* x, int* y, int* width, int* height);
bool monitor_manager_get_work_area(const MonitorManager* mm, int monitor_id,
                                   int* x, int* y, int* width, int* height);

// Monitor change notifications
typedef void (*MonitorChangeCallback)(MonitorManager* mm, int monitor_id, bool added);
void monitor_manager_set_change_callback(MonitorManager* mm, MonitorChangeCallback callback);

#endif // RETROWAVE_MONITOR_H
