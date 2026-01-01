#ifndef RETROWAVE_PLUGINS_H
#define RETROWAVE_PLUGINS_H

#include <X11/Xlib.h>
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    PLUGIN_EVENT_WINDOW_CREATE,
    PLUGIN_EVENT_WINDOW_DESTROY,
    PLUGIN_EVENT_WINDOW_FOCUS,
    PLUGIN_EVENT_WORKSPACE_SWITCH,
    PLUGIN_EVENT_KEY_PRESS
} PluginEventType;

typedef struct {
    void *handle;
    char *name;
    char *version;
    bool loaded;
} Plugin;

typedef struct {
    Plugin *plugins;
    int num_plugins;
    int max_plugins;
} PluginManager;

// Plugin functions
void plugins_init(PluginManager *plugins);
void plugins_cleanup(PluginManager *plugins);
bool plugins_load(PluginManager *plugins, const char *path);
void plugins_unload(PluginManager *plugins, const char *name);
void plugins_broadcast_event(PluginManager *plugins, PluginEventType type, Window window, void *data, size_t data_size);

#endif // RETROWAVE_PLUGINS_H
