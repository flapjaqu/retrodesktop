#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <stdarg.h>
#include <dlfcn.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>
#include "retrowave/plugin.h"

// Helper function to get current timestamp
static char* get_timestamp(void) {
    static char buffer[32];
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    return buffer;
}

bool plugin_manager_init(PluginManager* pm, Display* display, Window root, int screen, const char* plugin_dir) {
    if (!pm || !display) return false;
    
    pm->display = display;
    pm->root = root;
    pm->screen = screen;
    pm->plugins = NULL;
    pm->plugin_count = 0;
    pm->enabled = true;
    
    // Set plugin directory
    if (plugin_dir) {
        pm->plugin_dir = strdup(plugin_dir);
    } else {
        // Default plugin directory
        pm->plugin_dir = strdup("./plugins");
    }
    
    // Create plugin directory if it doesn't exist
    struct stat st = {0};
    if (stat(pm->plugin_dir, &st) == -1) {
        mkdir(pm->plugin_dir, 0755);
    }
    
    // Open log file
    char log_path[512];
    snprintf(log_path, sizeof(log_path), "%s/plugin.log", pm->plugin_dir);
    pm->log_file = fopen(log_path, "a");
    if (!pm->log_file) {
        fprintf(stderr, "Warning: Could not open plugin log file\n");
    }
    
    plugin_manager_log(pm, "system", "Plugin manager initialized");
    
    return true;
}

void plugin_manager_cleanup(PluginManager* pm) {
    if (!pm) return;
    
    // Unload all plugins
    Plugin* current = pm->plugins;
    while (current) {
        Plugin* next = current->next;
        plugin_manager_unload(pm, current->filename);
        current = next;
    }
    
    // Cleanup resources
    if (pm->plugin_dir) {
        free(pm->plugin_dir);
    }
    
    if (pm->log_file) {
        fclose(pm->log_file);
    }
    
    plugin_manager_log(pm, "system", "Plugin manager cleaned up");
}

void plugin_manager_log(PluginManager* pm, const char* plugin_name, const char* format, ...) {
    if (!pm || !pm->log_file || !format) return;
    
    va_list args;
    va_start(args, format);
    
    fprintf(pm->log_file, "[%s] [%s] ", get_timestamp(), plugin_name ? plugin_name : "unknown");
    vfprintf(pm->log_file, format, args);
    fprintf(pm->log_file, "\n");
    fflush(pm->log_file);
    
    va_end(args);
}

bool plugin_manager_load(PluginManager* pm, const char* filename) {
    if (!pm || !filename || !pm->enabled) return false;
    
    // Check if plugin is already loaded
    char plugin_name[256];
    strncpy(plugin_name, filename, sizeof(plugin_name) - 1);
    char* dot = strrchr(plugin_name, '.');
    if (dot) *dot = '\0';
    
    if (plugin_manager_find(pm, plugin_name)) {
        plugin_manager_log(pm, "system", "Plugin %s already loaded", plugin_name);
        return false;
    }
    
    // Construct full path
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", pm->plugin_dir, filename);
    
    // Load the plugin
    void* handle = dlopen(full_path, RTLD_LAZY);
    if (!handle) {
        plugin_manager_log(pm, "system", "Failed to load plugin %s: %s", filename, dlerror());
        return false;
    }
    
    // Get plugin info
    const PluginInfo* (*get_info)(void) = dlsym(handle, "get_info");
    if (!get_info) {
        plugin_manager_log(pm, "system", "Plugin %s missing get_info function", filename);
        dlclose(handle);
        return false;
    }
    
    const PluginInfo* info = get_info();
    if (!info || info->api_version != PLUGIN_API_VERSION) {
        plugin_manager_log(pm, "system", "Plugin %s has incompatible API version", filename);
        dlclose(handle);
        return false;
    }
    
    // Create plugin instance
    Plugin* plugin = calloc(1, sizeof(Plugin));
    if (!plugin) {
        plugin_manager_log(pm, "system", "Failed to allocate memory for plugin %s", filename);
        dlclose(handle);
        return false;
    }
    
    plugin->filename = strdup(filename);
    plugin->handle = handle;
    plugin->loaded = true;
    plugin->enabled = true;
    
    // Load plugin API functions
    plugin->api.init = dlsym(handle, "init");
    plugin->api.cleanup = dlsym(handle, "cleanup");
    plugin->api.handle_event = dlsym(handle, "handle_event");
    plugin->api.update = dlsym(handle, "update");
    plugin->api.render = dlsym(handle, "render");
    plugin->api.config_changed = dlsym(handle, "config_changed");
    
    // Check required functions
    if (!plugin->api.init || !plugin->api.cleanup || !plugin->api.handle_event) {
        plugin_manager_log(pm, "system", "Plugin %s missing required functions", filename);
        free(plugin->filename);
        free(plugin);
        dlclose(handle);
        return false;
    }
    
    // Initialize plugin context
    plugin->context.display = pm->display;
    plugin->context.root = pm->root;
    plugin->context.screen = pm->screen;
    plugin->context.wm_data = NULL; // Will be set by window manager
    plugin->context.log_file = pm->log_file;
    
    // Initialize plugin
    if (!plugin->api.init(&plugin->context)) {
        plugin_manager_log(pm, "system", "Plugin %s failed to initialize", filename);
        free(plugin->filename);
        free(plugin);
        dlclose(handle);
        return false;
    }
    
    // Add to plugin list
    plugin->next = pm->plugins;
    pm->plugins = plugin;
    pm->plugin_count++;
    
    plugin_manager_log(pm, "system", "Loaded plugin %s v%s by %s", 
                      info->name, info->version, info->author);
    
    return true;
}

bool plugin_manager_unload(PluginManager* pm, const char* plugin_name) {
    if (!pm || !plugin_name) return false;
    
    Plugin* current = pm->plugins;
    Plugin* prev = NULL;
    
    while (current) {
        if (strcmp(current->filename, plugin_name) == 0) {
            // Call plugin cleanup
            if (current->api.cleanup) {
                current->api.cleanup();
            }
            
            // Close dynamic library
            if (current->handle) {
                dlclose(current->handle);
            }
            
            // Remove from list
            if (prev) {
                prev->next = current->next;
            } else {
                pm->plugins = current->next;
            }
            
            plugin_manager_log(pm, "system", "Unloaded plugin %s", plugin_name);
            
            // Free resources
            free(current->filename);
            free(current);
            pm->plugin_count--;
            
            return true;
        }
        prev = current;
        current = current->next;
    }
    
    return false;
}

bool plugin_manager_reload(PluginManager* pm, const char* plugin_name) {
    if (!pm || !plugin_name) return false;
    
    char filename[256];
    strncpy(filename, plugin_name, sizeof(filename) - 1);
    
    if (plugin_manager_unload(pm, filename)) {
        return plugin_manager_load(pm, filename);
    }
    
    return false;
}

void plugin_manager_enable(PluginManager* pm, const char* plugin_name) {
    if (!pm || !plugin_name) return;
    
    Plugin* plugin = plugin_manager_find(pm, plugin_name);
    if (plugin) {
        plugin->enabled = true;
        plugin_manager_log(pm, "system", "Enabled plugin %s", plugin_name);
    }
}

void plugin_manager_disable(PluginManager* pm, const char* plugin_name) {
    if (!pm || !plugin_name) return;
    
    Plugin* plugin = plugin_manager_find(pm, plugin_name);
    if (plugin) {
        plugin->enabled = false;
        plugin_manager_log(pm, "system", "Disabled plugin %s", plugin_name);
    }
}

bool plugin_manager_is_enabled(PluginManager* pm, const char* plugin_name) {
    if (!pm || !plugin_name) return false;
    
    Plugin* plugin = plugin_manager_find(pm, plugin_name);
    return plugin ? plugin->enabled : false;
}

Plugin* plugin_manager_find(PluginManager* pm, const char* plugin_name) {
    if (!pm || !plugin_name) return NULL;
    
    Plugin* current = pm->plugins;
    while (current) {
        if (strcmp(current->filename, plugin_name) == 0) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;
}

void plugin_manager_broadcast_event(PluginManager* pm, PluginEvent* event) {
    if (!pm || !event || !pm->enabled) return;
    
    Plugin* current = pm->plugins;
    while (current) {
        if (current->loaded && current->enabled && current->api.handle_event) {
            current->api.handle_event(event);
        }
        current = current->next;
    }
}

void plugin_manager_update(PluginManager* pm, double delta_time) {
    if (!pm || !pm->enabled) return;
    
    Plugin* current = pm->plugins;
    while (current) {
        if (current->loaded && current->enabled && current->api.update) {
            current->api.update(delta_time);
        }
        current = current->next;
    }
}

void plugin_manager_render(PluginManager* pm) {
    if (!pm || !pm->enabled) return;
    
    Plugin* current = pm->plugins;
    while (current) {
        if (current->loaded && current->enabled && current->api.render) {
            current->api.render();
        }
        current = current->next;
    }
}

int plugin_manager_discover(PluginManager* pm) {
    if (!pm || !pm->plugin_dir) return 0;
    
    DIR* dir = opendir(pm->plugin_dir);
    if (!dir) {
        plugin_manager_log(pm, "system", "Could not open plugin directory %s", pm->plugin_dir);
        return 0;
    }
    
    struct dirent* entry;
    int found = 0;
    
    while ((entry = readdir(dir)) != NULL) {
        // Check for .so files (shared libraries)
        int len = strlen(entry->d_name);
        if (len > 3 && strcmp(entry->d_name + len - 3, ".so") == 0) {
            plugin_manager_log(pm, "system", "Discovered plugin: %s", entry->d_name);
            found++;
        }
    }
    
    closedir(dir);
    return found;
}

void plugin_manager_list_loaded(PluginManager* pm) {
    if (!pm) return;
    
    plugin_manager_log(pm, "system", "Loaded plugins (%d):", pm->plugin_count);
    
    Plugin* current = pm->plugins;
    while (current) {
        const PluginInfo* info = current->api.get_info ? current->api.get_info() : NULL;
        plugin_manager_log(pm, "system", "  - %s (%s) %s", 
                          current->filename,
                          info ? info->version : "unknown",
                          current->enabled ? "[enabled]" : "[disabled]");
        current = current->next;
    }
}

// Plugin helper functions
__attribute__((visibility("default")))
void plugin_log(PluginContext* ctx, const char* format, ...) {
    if (!ctx || !ctx->log_file || !format) return;
    
    va_list args;
    va_start(args, format);
    
    fprintf(ctx->log_file, "[%s] [plugin] ", get_timestamp());
    vfprintf(ctx->log_file, format, args);
    fprintf(ctx->log_file, "\n");
    fflush(ctx->log_file);
    
    va_end(args);
}

__attribute__((visibility("default")))
void* plugin_get_wm_data(PluginContext* ctx) {
    return ctx ? ctx->wm_data : NULL;
}

__attribute__((visibility("default")))
bool plugin_register_hotkey(PluginContext* ctx, const char* key_combination, void (*callback)(void)) {
    // This would integrate with the window manager's hotkey system
    // For now, just log the request
    plugin_log(ctx, "Hotkey registration requested: %s", key_combination);
    return true;
}

__attribute__((visibility("default")))
bool plugin_unregister_hotkey(PluginContext* ctx, const char* key_combination) {
    plugin_log(ctx, "Hotkey unregistration requested: %s", key_combination);
    return true;
}
