// Win3.1 Plugin System - Extensible plugin architecture
#include "retrowave/win31_plugin.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAX_PLUGINS 32
#define PLUGIN_DIR "~/.config/win31wm/plugins"

// Plugin instance
typedef struct {
    char name[64];
    char path[256];
    char version[16];
    char author[64];
    char description[256];
    
    void *handle;           // dlopen handle
    bool loaded;
    bool enabled;
    
    // Plugin callbacks
    PluginInitFunc init;
    PluginCleanupFunc cleanup;
    PluginEventFunc on_event;
    PluginRenderFunc on_render;
    PluginConfigFunc on_config;
    
    // Plugin-provided data
    void *user_data;
} PluginInstance;

// Plugin manager
static struct {
    Display *display;
    Window root;
    int screen;
    
    PluginInstance plugins[MAX_PLUGINS];
    int num_plugins;
    
    char plugin_dir[512];
    bool initialized;
} pm = {0};

// Expand ~ in path
static void expand_path(const char *src, char *dst, size_t size) {
    if (src[0] == '~') {
        const char *home = getenv("HOME");
        if (home) {
            snprintf(dst, size, "%s%s", home, src + 1);
        } else {
            strncpy(dst, src, size - 1);
        }
    } else {
        strncpy(dst, src, size - 1);
    }
    dst[size - 1] = '\0';
}

// Find plugin by name
static PluginInstance* find_plugin(const char *name) {
    for (int i = 0; i < pm.num_plugins; i++) {
        if (strcmp(pm.plugins[i].name, name) == 0) {
            return &pm.plugins[i];
        }
    }
    return NULL;
}

// Initialize plugin system
void win31_plugin_init(Display *dpy, Window root, int screen) {
    pm.display = dpy;
    pm.root = root;
    pm.screen = screen;
    pm.num_plugins = 0;
    pm.initialized = true;
    
    expand_path(PLUGIN_DIR, pm.plugin_dir, sizeof(pm.plugin_dir));
    
    // Create plugin directory if it doesn't exist
    mkdir(pm.plugin_dir, 0755);
    
    printf("Plugin system initialized (dir: %s)\n", pm.plugin_dir);
}

// Cleanup plugin system
void win31_plugin_cleanup(void) {
    for (int i = 0; i < pm.num_plugins; i++) {
        if (pm.plugins[i].loaded) {
            win31_plugin_unload(pm.plugins[i].name);
        }
    }
    pm.num_plugins = 0;
    pm.initialized = false;
}

// Load a plugin from shared library
bool win31_plugin_load(const char *path) {
    if (pm.num_plugins >= MAX_PLUGINS) {
        fprintf(stderr, "Maximum plugins reached\n");
        return false;
    }
    
    // Open the shared library
    void *handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        fprintf(stderr, "Failed to load plugin %s: %s\n", path, dlerror());
        return false;
    }
    
    // Get plugin info function
    PluginInfoFunc get_info = (PluginInfoFunc)dlsym(handle, "plugin_get_info");
    if (!get_info) {
        fprintf(stderr, "Plugin %s missing plugin_get_info\n", path);
        dlclose(handle);
        return false;
    }
    
    // Get plugin info
    PluginInfo info;
    memset(&info, 0, sizeof(info));
    get_info(&info);
    
    // Check if already loaded
    if (find_plugin(info.name)) {
        fprintf(stderr, "Plugin %s already loaded\n", info.name);
        dlclose(handle);
        return false;
    }
    
    // Create plugin instance
    PluginInstance *plugin = &pm.plugins[pm.num_plugins];
    memset(plugin, 0, sizeof(PluginInstance));
    
    strncpy(plugin->name, info.name, 63);
    strncpy(plugin->path, path, 255);
    strncpy(plugin->version, info.version, 15);
    strncpy(plugin->author, info.author, 63);
    strncpy(plugin->description, info.description, 255);
    
    plugin->handle = handle;
    plugin->loaded = true;
    plugin->enabled = false;
    
    // Get callback functions
    plugin->init = (PluginInitFunc)dlsym(handle, "plugin_init");
    plugin->cleanup = (PluginCleanupFunc)dlsym(handle, "plugin_cleanup");
    plugin->on_event = (PluginEventFunc)dlsym(handle, "plugin_on_event");
    plugin->on_render = (PluginRenderFunc)dlsym(handle, "plugin_on_render");
    plugin->on_config = (PluginConfigFunc)dlsym(handle, "plugin_on_config");
    
    pm.num_plugins++;
    
    printf("Loaded plugin: %s v%s by %s\n", plugin->name, plugin->version, plugin->author);
    return true;
}

// Unload a plugin
bool win31_plugin_unload(const char *name) {
    PluginInstance *plugin = find_plugin(name);
    if (!plugin || !plugin->loaded) {
        return false;
    }
    
    // Disable first
    if (plugin->enabled) {
        win31_plugin_disable(name);
    }
    
    // Close handle
    if (plugin->handle) {
        dlclose(plugin->handle);
    }
    
    plugin->loaded = false;
    printf("Unloaded plugin: %s\n", name);
    return true;
}

// Enable a plugin
bool win31_plugin_enable(const char *name) {
    PluginInstance *plugin = find_plugin(name);
    if (!plugin || !plugin->loaded || plugin->enabled) {
        return false;
    }
    
    // Call init
    if (plugin->init) {
        PluginContext ctx = {
            .display = pm.display,
            .root = pm.root,
            .screen = pm.screen,
            .user_data = NULL
        };
        
        if (!plugin->init(&ctx)) {
            fprintf(stderr, "Plugin %s init failed\n", name);
            return false;
        }
        
        plugin->user_data = ctx.user_data;
    }
    
    plugin->enabled = true;
    printf("Enabled plugin: %s\n", name);
    return true;
}

// Disable a plugin
bool win31_plugin_disable(const char *name) {
    PluginInstance *plugin = find_plugin(name);
    if (!plugin || !plugin->enabled) {
        return false;
    }
    
    // Call cleanup
    if (plugin->cleanup) {
        PluginContext ctx = {
            .display = pm.display,
            .root = pm.root,
            .screen = pm.screen,
            .user_data = plugin->user_data
        };
        plugin->cleanup(&ctx);
    }
    
    plugin->enabled = false;
    plugin->user_data = NULL;
    printf("Disabled plugin: %s\n", name);
    return true;
}

// Scan plugin directory and load all plugins
int win31_plugin_scan_directory(void) {
    DIR *dir = opendir(pm.plugin_dir);
    if (!dir) {
        return 0;
    }
    
    int loaded = 0;
    struct dirent *entry;
    
    while ((entry = readdir(dir)) != NULL) {
        // Check for .so extension
        size_t len = strlen(entry->d_name);
        if (len > 3 && strcmp(entry->d_name + len - 3, ".so") == 0) {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s", pm.plugin_dir, entry->d_name);
            
            if (win31_plugin_load(path)) {
                loaded++;
            }
        }
    }
    
    closedir(dir);
    return loaded;
}

// Dispatch event to all enabled plugins
void win31_plugin_dispatch_event(XEvent *ev) {
    for (int i = 0; i < pm.num_plugins; i++) {
        PluginInstance *plugin = &pm.plugins[i];
        if (plugin->enabled && plugin->on_event) {
            PluginContext ctx = {
                .display = pm.display,
                .root = pm.root,
                .screen = pm.screen,
                .user_data = plugin->user_data
            };
            plugin->on_event(&ctx, ev);
        }
    }
}

// Call render on all enabled plugins
void win31_plugin_render_all(void) {
    for (int i = 0; i < pm.num_plugins; i++) {
        PluginInstance *plugin = &pm.plugins[i];
        if (plugin->enabled && plugin->on_render) {
            PluginContext ctx = {
                .display = pm.display,
                .root = pm.root,
                .screen = pm.screen,
                .user_data = plugin->user_data
            };
            plugin->on_render(&ctx);
        }
    }
}

// Get number of loaded plugins
int win31_plugin_count(void) {
    return pm.num_plugins;
}

// Get plugin info by index
bool win31_plugin_get_info(int index, PluginInfo *info) {
    if (index < 0 || index >= pm.num_plugins || !info) {
        return false;
    }
    
    PluginInstance *plugin = &pm.plugins[index];
    strncpy(info->name, plugin->name, 63);
    strncpy(info->version, plugin->version, 15);
    strncpy(info->author, plugin->author, 63);
    strncpy(info->description, plugin->description, 255);
    
    return true;
}

// Check if plugin is enabled
bool win31_plugin_is_enabled(const char *name) {
    PluginInstance *plugin = find_plugin(name);
    return plugin && plugin->enabled;
}

// List all plugins
void win31_plugin_list(void) {
    printf("Loaded plugins (%d):\n", pm.num_plugins);
    for (int i = 0; i < pm.num_plugins; i++) {
        PluginInstance *plugin = &pm.plugins[i];
        printf("  [%s] %s v%s - %s\n",
               plugin->enabled ? "ON " : "OFF",
               plugin->name, plugin->version, plugin->description);
    }
}
