#ifndef RETROWAVE_PLUGIN_H
#define RETROWAVE_PLUGIN_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

// Plugin API version
#define PLUGIN_API_VERSION 1

// Plugin information structure
typedef struct {
    const char* name;
    const char* version;
    const char* description;
    const char* author;
    int api_version;
} PluginInfo;

// Plugin event types
typedef enum {
    EVENT_WINDOW_CREATE,
    EVENT_WINDOW_DESTROY,
    EVENT_WINDOW_FOCUS,
    EVENT_WINDOW_UNFOCUS,
    EVENT_KEY_PRESS,
    EVENT_MOUSE_CLICK,
    EVENT_DESKTOP_CHANGE,
    EVENT_THEME_CHANGE,
    EVENT_CUSTOM
} PluginEventType;

// Plugin event structure
typedef struct {
    PluginEventType type;
    Window window;
    void* data;
    size_t data_size;
} PluginEvent;

// Plugin context - passed to plugin functions
typedef struct {
    Display* display;
    Window root;
    int screen;
    void* wm_data;  // Pointer to window manager data
    FILE* log_file; // Plugin log file
} PluginContext;

// Plugin function pointers
typedef struct {
    // Required functions
    const PluginInfo* (*get_info)(void);
    bool (*init)(PluginContext* ctx);
    void (*cleanup)(void);
    bool (*handle_event)(PluginEvent* event);
    
    // Optional functions
    void (*update)(double delta_time);
    void (*render)(void);
    void (*config_changed)(const char* key, const char* value);
} PluginAPI;

// Plugin instance
typedef struct Plugin {
    char* filename;              // Plugin file path
    void* handle;                // dlopen handle
    PluginAPI api;               // Plugin API functions
    PluginContext context;       // Plugin context
    bool loaded;                 // Whether plugin is loaded
    bool enabled;                // Whether plugin is enabled
    struct Plugin* next;        // Next plugin in list
} Plugin;

// Plugin manager
typedef struct {
    Display* display;
    Window root;
    int screen;
    Plugin* plugins;             // Linked list of loaded plugins
    int plugin_count;            // Number of loaded plugins
    char* plugin_dir;            // Plugin directory path
    FILE* log_file;              // Global plugin log
    bool enabled;                // Whether plugin system is enabled
} PluginManager;

// Plugin manager functions
bool plugin_manager_init(PluginManager* pm, Display* display, Window root, int screen, const char* plugin_dir);
void plugin_manager_cleanup(PluginManager* pm);

// Plugin loading/unloading
bool plugin_manager_load(PluginManager* pm, const char* filename);
bool plugin_manager_unload(PluginManager* pm, const char* plugin_name);
bool plugin_manager_reload(PluginManager* pm, const char* plugin_name);

// Plugin management
void plugin_manager_enable(PluginManager* pm, const char* plugin_name);
void plugin_manager_disable(PluginManager* pm, const char* plugin_name);
bool plugin_manager_is_enabled(PluginManager* pm, const char* plugin_name);

// Event handling
void plugin_manager_broadcast_event(PluginManager* pm, PluginEvent* event);
void plugin_manager_update(PluginManager* pm, double delta_time);
void plugin_manager_render(PluginManager* pm);

// Plugin discovery
int plugin_manager_discover(PluginManager* pm);
void plugin_manager_list_loaded(PluginManager* pm);

// Utility functions
Plugin* plugin_manager_find(PluginManager* pm, const char* plugin_name);
void plugin_manager_log(PluginManager* pm, const char* plugin_name, const char* format, ...);

// Plugin helper functions for plugins
void plugin_log(PluginContext* ctx, const char* format, ...);
void* plugin_get_wm_data(PluginContext* ctx);
bool plugin_register_hotkey(PluginContext* ctx, const char* key_combination, void (*callback)(void));
bool plugin_unregister_hotkey(PluginContext* ctx, const char* key_combination);

// Plugin creation macros for plugin developers
#define PLUGIN_EXPORT __attribute__((visibility("default")))
#define PLUGIN_INFO(name, version, description, author) \
    static const PluginInfo plugin_info = { \
        name, \
        version, \
        description, \
        author, \
        PLUGIN_API_VERSION \
    }; \
    PLUGIN_EXPORT const PluginInfo* get_info(void) { return &plugin_info; }

#define PLUGIN_INIT(func) \
    PLUGIN_EXPORT bool init(PluginContext* ctx) { return func(ctx); }

#define PLUGIN_CLEANUP(func) \
    PLUGIN_EXPORT void cleanup(void) { func(); }

#define PLUGIN_HANDLE_EVENT(func) \
    PLUGIN_EXPORT bool handle_event(PluginEvent* event) { return func(event); }

#define PLUGIN_UPDATE(func) \
    PLUGIN_EXPORT void update(double delta_time) { func(delta_time); }

#define PLUGIN_RENDER(func) \
    PLUGIN_EXPORT void render(void) { func(); }

#define PLUGIN_CONFIG_CHANGED(func) \
    PLUGIN_EXPORT void config_changed(const char* key, const char* value) { func(key, value); }

#endif // RETROWAVE_PLUGIN_H
