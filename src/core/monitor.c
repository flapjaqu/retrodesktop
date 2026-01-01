#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include "retrowave/monitor.h"

static MonitorChangeCallback change_callback = NULL;

bool monitor_manager_init(MonitorManager* mm, Display* display, Window root, int screen) {
    if (!mm || !display) return false;
    
    mm->display = display;
    mm->root = root;
    mm->screen = screen;
    mm->monitors = NULL;
    mm->monitor_count = 0;
    mm->primary_monitor = -1;
    mm->total_width = 0;
    mm->total_height = 0;
    mm->xrandr_supported = false;
    
    // Check if XRandR is supported
    int major_version, minor_version;
    if (!XRRQueryVersion(display, &major_version, &minor_version)) {
        fprintf(stderr, "XRandR not supported\n");
        return false;
    }
    
    if (major_version < 1 || (major_version == 1 && minor_version < 2)) {
        fprintf(stderr, "XRandR version too old (need 1.2+, have %d.%d)\n", 
                major_version, minor_version);
        return false;
    }
    
    // Get XRandR event and error bases
    if (!XRRQueryExtension(display, &mm->event_base, &mm->error_base)) {
        fprintf(stderr, "XRandR extension not available\n");
        return false;
    }
    
    mm->xrandr_supported = true;
    
    // Select for XRandR events
    XRRSelectInput(display, root, RRScreenChangeNotifyMask | RRCrtcChangeNotifyMask);
    
    // Detect initial monitor configuration
    if (!monitor_manager_detect(mm)) {
        fprintf(stderr, "Failed to detect monitors\n");
        return false;
    }
    
    printf("Monitor manager initialized: %d monitor(s) detected\n", mm->monitor_count);
    return true;
}

void monitor_manager_cleanup(MonitorManager* mm) {
    if (!mm) return;
    
    // Free monitor data
    if (mm->monitors) {
        for (int i = 0; i < mm->monitor_count; i++) {
            if (mm->monitors[i].name) {
                free(mm->monitors[i].name);
            }
            if (mm->monitors[i].screen_resources) {
                XRRFreeScreenResources(mm->monitors[i].screen_resources);
            }
            if (mm->monitors[i].output_info) {
                XRRFreeOutputInfo(mm->monitors[i].output_info);
            }
            if (mm->monitors[i].crtc_info) {
                XRRFreeCrtcInfo(mm->monitors[i].crtc_info);
            }
        }
        free(mm->monitors);
        mm->monitors = NULL;
    }
    
    mm->monitor_count = 0;
    mm->primary_monitor = -1;
}

bool monitor_manager_detect(MonitorManager* mm) {
    if (!mm || !mm->xrandr_supported) return false;
    
    // Free existing monitor data
    monitor_manager_cleanup(mm);
    
    // Get screen resources
    XRRScreenResources* screen_resources = XRRGetScreenResources(mm->display, mm->root);
    if (!screen_resources) {
        fprintf(stderr, "Failed to get screen resources\n");
        return false;
    }
    
    // Count active outputs
    int active_count = 0;
    for (int i = 0; i < screen_resources->noutput; i++) {
        XRROutputInfo* output_info = XRRGetOutputInfo(mm->display, screen_resources, 
                                                     screen_resources->outputs[i]);
        if (output_info) {
            if (output_info->connection == RR_Connected && output_info->crtc != None) {
                active_count++;
            }
            XRRFreeOutputInfo(output_info);
        }
    }
    
    if (active_count == 0) {
        fprintf(stderr, "No active monitors found\n");
        XRRFreeScreenResources(screen_resources);
        return false;
    }
    
    // Allocate monitor array
    mm->monitors = (Monitor*)calloc(active_count, sizeof(Monitor));
    if (!mm->monitors) {
        fprintf(stderr, "Failed to allocate monitor array\n");
        XRRFreeScreenResources(screen_resources);
        return false;
    }
    
    // Fill monitor information
    int monitor_index = 0;
    for (int i = 0; i < screen_resources->noutput; i++) {
        XRROutputInfo* output_info = XRRGetOutputInfo(mm->display, screen_resources, 
                                                     screen_resources->outputs[i]);
        if (!output_info) continue;
        
        if (output_info->connection == RR_Connected && output_info->crtc != None) {
            XRRCrtcInfo* crtc_info = XRRGetCrtcInfo(mm->display, screen_resources, 
                                                    output_info->crtc);
            if (!crtc_info) {
                XRRFreeOutputInfo(output_info);
                continue;
            }
            
            Monitor* monitor = &mm->monitors[monitor_index];
            monitor->id = monitor_index;
            monitor->name = strdup(output_info->name);
            monitor->x = crtc_info->x;
            monitor->y = crtc_info->y;
            monitor->width = crtc_info->width;
            monitor->height = crtc_info->height;
            monitor->width_mm = output_info->mm_width;
            monitor->height_mm = output_info->mm_height;
            monitor->rotation = crtc_info->rotation;
            monitor->active = true;
            
            // Check if this is the primary monitor
            // Note: primary_output might not be available in all XRandR versions
            monitor->primary = (i == 0); // Default first monitor as primary
            if (monitor->primary) {
                mm->primary_monitor = monitor_index;
            }
            
            // Store references (will be freed in cleanup)
            monitor->screen_resources = screen_resources;
            monitor->output_info = output_info;
            monitor->crtc_info = crtc_info;
            
            monitor_index++;
        } else {
            XRRFreeOutputInfo(output_info);
        }
    }
    
    mm->monitor_count = monitor_index;
    
    // Calculate total virtual screen dimensions
    mm->total_width = 0;
    mm->total_height = 0;
    for (int i = 0; i < mm->monitor_count; i++) {
        Monitor* monitor = &mm->monitors[i];
        int right_edge = monitor->x + monitor->width;
        int bottom_edge = monitor->y + monitor->height;
        
        if (right_edge > mm->total_width) mm->total_width = right_edge;
        if (bottom_edge > mm->total_height) mm->total_height = bottom_edge;
    }
    
    // Don't free screen_resources here as monitors hold references to it
    return true;
}

bool monitor_manager_refresh(MonitorManager* mm) {
    if (!mm) return false;
    
    int old_count = mm->monitor_count;
    bool result = monitor_manager_detect(mm);
    
    // Notify of changes if callback is set
    if (change_callback && result) {
        if (mm->monitor_count > old_count) {
            // Monitor added
            for (int i = old_count; i < mm->monitor_count; i++) {
                change_callback(mm, i, true);
            }
        } else if (mm->monitor_count < old_count) {
            // Monitor removed (simple notification)
            change_callback(mm, -1, false);
        }
    }
    
    return result;
}

int monitor_manager_get_count(const MonitorManager* mm) {
    return mm ? mm->monitor_count : 0;
}

Monitor* monitor_manager_get_primary(const MonitorManager* mm) {
    if (!mm || mm->primary_monitor < 0 || mm->primary_monitor >= mm->monitor_count) {
        return NULL;
    }
    return &mm->monitors[mm->primary_monitor];
}

Monitor* monitor_manager_get_by_id(const MonitorManager* mm, int id) {
    if (!mm || id < 0 || id >= mm->monitor_count) {
        return NULL;
    }
    return &mm->monitors[id];
}

Monitor* monitor_manager_get_by_name(const MonitorManager* mm, const char* name) {
    if (!mm || !name) return NULL;
    
    for (int i = 0; i < mm->monitor_count; i++) {
        if (mm->monitors[i].name && strcmp(mm->monitors[i].name, name) == 0) {
            return &mm->monitors[i];
        }
    }
    return NULL;
}

Monitor* monitor_manager_get_at_position(const MonitorManager* mm, int x, int y) {
    if (!mm) return NULL;
    
    for (int i = 0; i < mm->monitor_count; i++) {
        Monitor* monitor = &mm->monitors[i];
        if (x >= monitor->x && x < monitor->x + monitor->width &&
            y >= monitor->y && y < monitor->y + monitor->height) {
            return monitor;
        }
    }
    return NULL;
}

bool monitor_manager_handle_event(MonitorManager* mm, XEvent* event) {
    if (!mm || !event) return false;
    
    if (event->type == mm->event_base + RRScreenChangeNotify) {
        printf("Screen configuration changed, refreshing monitors\n");
        monitor_manager_refresh(mm);
        return true;
    }
    
    if (event->type == mm->event_base + RRNotify) {
        XRRNotifyEvent* notify = (XRRNotifyEvent*)event;
        if (notify->subtype == RRNotify_CrtcChange) {
            printf("CRTC configuration changed, refreshing monitors\n");
            monitor_manager_refresh(mm);
            return true;
        }
    }
    
    return false;
}

void monitor_manager_print_info(const MonitorManager* mm) {
    if (!mm) return;
    
    printf("=== Monitor Information ===\n");
    printf("Total monitors: %d\n", mm->monitor_count);
    printf("Virtual screen: %dx%d\n", mm->total_width, mm->total_height);
    printf("XRandR supported: %s\n", mm->xrandr_supported ? "yes" : "no");
    
    for (int i = 0; i < mm->monitor_count; i++) {
        Monitor* monitor = &mm->monitors[i];
        printf("Monitor %d: %s (%dx%d at %d,%d) %s%s\n",
               monitor->id,
               monitor->name ? monitor->name : "Unknown",
               monitor->width, monitor->height,
               monitor->x, monitor->y,
               monitor->primary ? "[PRIMARY] " : "",
               monitor->active ? "[ACTIVE]" : "[INACTIVE]");
    }
    printf("===========================\n");
}

bool monitor_manager_is_multi_monitor(const MonitorManager* mm) {
    return mm ? mm->monitor_count > 1 : false;
}

int monitor_manager_get_virtual_width(const MonitorManager* mm) {
    return mm ? mm->total_width : 0;
}

int monitor_manager_get_virtual_height(const MonitorManager* mm) {
    return mm ? mm->total_height : 0;
}

bool monitor_manager_get_monitor_bounds(const MonitorManager* mm, int monitor_id,
                                        int* x, int* y, int* width, int* height) {
    Monitor* monitor = monitor_manager_get_by_id(mm, monitor_id);
    if (!monitor) return false;
    
    if (x) *x = monitor->x;
    if (y) *y = monitor->y;
    if (width) *width = monitor->width;
    if (height) *height = monitor->height;
    
    return true;
}

bool monitor_manager_get_work_area(const MonitorManager* mm, int monitor_id,
                                   int* x, int* y, int* width, int* height) {
    // For now, work area is the same as monitor bounds
    // In a full implementation, this would account for panels, docks, etc.
    return monitor_manager_get_monitor_bounds(mm, monitor_id, x, y, width, height);
}

void monitor_manager_set_change_callback(MonitorManager* mm, MonitorChangeCallback callback) {
    change_callback = callback;
}
