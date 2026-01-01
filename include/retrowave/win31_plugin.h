#ifndef RETROWAVE_WIN31_PLUGIN_H
#define RETROWAVE_WIN31_PLUGIN_H

#include <X11/Xlib.h>
#include <stdbool.h>

// Plugin info structure
typedef struct {
    char name[64];
    char version[16];
    char author[64];
    char description[256];
} PluginInfo;

// Plugin context passed to callbacks
typedef struct {
    Display *display;
    Window root;
    int screen;
    void *user_data;
} PluginContext;

// Plugin callback types
typedef bool (*PluginInitFunc)(PluginContext *ctx);
typedef void (*PluginCleanupFunc)(PluginContext *ctx);
typedef void (*PluginEventFunc)(PluginContext *ctx, XEvent *ev);
typedef void (*PluginRenderFunc)(PluginContext *ctx);
typedef void (*PluginConfigFunc)(PluginContext *ctx, const char *key, const char *value);
typedef void (*PluginInfoFunc)(PluginInfo *info);

// Plugin system management
void win31_plugin_init(Display *dpy, Window root, int screen);
void win31_plugin_cleanup(void);

// Plugin loading
bool win31_plugin_load(const char *path);
bool win31_plugin_unload(const char *name);
int win31_plugin_scan_directory(void);

// Plugin enable/disable
bool win31_plugin_enable(const char *name);
bool win31_plugin_disable(const char *name);

// Plugin events
void win31_plugin_dispatch_event(XEvent *ev);
void win31_plugin_render_all(void);

// Plugin queries
int win31_plugin_count(void);
bool win31_plugin_get_info(int index, PluginInfo *info);
bool win31_plugin_is_enabled(const char *name);
void win31_plugin_list(void);

#endif // RETROWAVE_WIN31_PLUGIN_H
