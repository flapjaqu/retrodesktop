// Win3.1 Configuration System - INI-style config file support
#include "retrowave/win31_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>

#define MAX_LINE_LENGTH 512
#define MAX_SECTIONS 32
#define MAX_KEYS_PER_SECTION 64

// Configuration entry
typedef struct {
    char key[64];
    char value[256];
} ConfigEntry;

// Configuration section
typedef struct {
    char name[64];
    ConfigEntry entries[MAX_KEYS_PER_SECTION];
    int num_entries;
} ConfigSection;

// Configuration file
typedef struct {
    char filepath[512];
    ConfigSection sections[MAX_SECTIONS];
    int num_sections;
    bool modified;
} ConfigFile;

static ConfigFile config = {0};

// Trim whitespace from string
static char* trim(char *str) {
    char *end;
    
    while (isspace((unsigned char)*str)) str++;
    
    if (*str == 0) return str;
    
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    
    end[1] = '\0';
    return str;
}

// Find or create section
static ConfigSection* get_section(const char *name, bool create) {
    for (int i = 0; i < config.num_sections; i++) {
        if (strcasecmp(config.sections[i].name, name) == 0) {
            return &config.sections[i];
        }
    }
    
    if (create && config.num_sections < MAX_SECTIONS) {
        ConfigSection *section = &config.sections[config.num_sections++];
        strncpy(section->name, name, 63);
        section->num_entries = 0;
        return section;
    }
    
    return NULL;
}

// Find or create entry in section
static ConfigEntry* get_entry(ConfigSection *section, const char *key, bool create) {
    if (!section) return NULL;
    
    for (int i = 0; i < section->num_entries; i++) {
        if (strcasecmp(section->entries[i].key, key) == 0) {
            return &section->entries[i];
        }
    }
    
    if (create && section->num_entries < MAX_KEYS_PER_SECTION) {
        ConfigEntry *entry = &section->entries[section->num_entries++];
        strncpy(entry->key, key, 63);
        entry->value[0] = '\0';
        return entry;
    }
    
    return NULL;
}

// Get default config path
static void get_default_config_path(char *path, size_t size) {
    const char *home = getenv("HOME");
    if (home) {
        snprintf(path, size, "%s/.config/win31wm/win31wm.ini", home);
    } else {
        snprintf(path, size, "/tmp/win31wm.ini");
    }
}

// Create config directory if needed
static void ensure_config_dir(void) {
    const char *home = getenv("HOME");
    if (home) {
        char dir[512];
        snprintf(dir, sizeof(dir), "%s/.config", home);
        mkdir(dir, 0755);
        snprintf(dir, sizeof(dir), "%s/.config/win31wm", home);
        mkdir(dir, 0755);
    }
}

// Initialize configuration system
void win31_config_init(void) {
    memset(&config, 0, sizeof(config));
    get_default_config_path(config.filepath, sizeof(config.filepath));
    
    // Try to load existing config
    if (access(config.filepath, F_OK) == 0) {
        win31_config_load(config.filepath);
    } else {
        // Create default configuration
        win31_config_set_defaults();
    }
    
    printf("Configuration system initialized\n");
}

// Set default configuration values
void win31_config_set_defaults(void) {
    // Window Manager section
    win31_config_set_string("WindowManager", "Theme", "Windows 3.1 Classic");
    win31_config_set_int("WindowManager", "Workspaces", 4);
    win31_config_set_bool("WindowManager", "Animations", true);
    win31_config_set_int("WindowManager", "AnimationSpeed", 250);
    win31_config_set_bool("WindowManager", "SnapToEdges", true);
    win31_config_set_int("WindowManager", "SnapThreshold", 20);
    
    // Desktop section
    win31_config_set_bool("Desktop", "ShowIcons", true);
    win31_config_set_bool("Desktop", "GridAlign", true);
    win31_config_set_int("Desktop", "IconSpacing", 80);
    
    // Panel section
    win31_config_set_int("Panel", "Height", 28);
    win31_config_set_string("Panel", "Position", "bottom");
    win31_config_set_bool("Panel", "AutoHide", false);
    win31_config_set_bool("Panel", "ShowClock", true);
    win31_config_set_bool("Panel", "ShowWorkspaces", true);
    
    // Keyboard section
    win31_config_set_string("Keyboard", "ModKey", "Super");
    win31_config_set_string("Keyboard", "Terminal", "xterm");
    win31_config_set_string("Keyboard", "Launcher", "dmenu_run");
    
    // Mouse section
    win31_config_set_int("Mouse", "DoubleClickTime", 400);
    win31_config_set_bool("Mouse", "FocusFollowsMouse", false);
    win31_config_set_bool("Mouse", "RaiseOnClick", true);
    
    config.modified = true;
}

// Load configuration from file
bool win31_config_load(const char *filepath) {
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        printf("Could not open config file: %s\n", filepath);
        return false;
    }
    
    strncpy(config.filepath, filepath, sizeof(config.filepath) - 1);
    config.num_sections = 0;
    
    char line[MAX_LINE_LENGTH];
    ConfigSection *current_section = NULL;
    
    while (fgets(line, sizeof(line), fp)) {
        char *trimmed = trim(line);
        
        // Skip empty lines and comments
        if (trimmed[0] == '\0' || trimmed[0] == ';' || trimmed[0] == '#') {
            continue;
        }
        
        // Section header
        if (trimmed[0] == '[') {
            char *end = strchr(trimmed, ']');
            if (end) {
                *end = '\0';
                current_section = get_section(trimmed + 1, true);
            }
            continue;
        }
        
        // Key=Value pair
        char *equals = strchr(trimmed, '=');
        if (equals && current_section) {
            *equals = '\0';
            char *key = trim(trimmed);
            char *value = trim(equals + 1);
            
            ConfigEntry *entry = get_entry(current_section, key, true);
            if (entry) {
                strncpy(entry->value, value, sizeof(entry->value) - 1);
            }
        }
    }
    
    fclose(fp);
    config.modified = false;
    printf("Loaded configuration from: %s\n", filepath);
    return true;
}

// Save configuration to file
bool win31_config_save(const char *filepath) {
    ensure_config_dir();
    
    const char *path = filepath ? filepath : config.filepath;
    FILE *fp = fopen(path, "w");
    if (!fp) {
        printf("Could not save config file: %s\n", path);
        return false;
    }
    
    fprintf(fp, "; Win3.1 Window Manager Configuration\n");
    fprintf(fp, "; Generated automatically\n\n");
    
    for (int i = 0; i < config.num_sections; i++) {
        ConfigSection *section = &config.sections[i];
        fprintf(fp, "[%s]\n", section->name);
        
        for (int j = 0; j < section->num_entries; j++) {
            ConfigEntry *entry = &section->entries[j];
            fprintf(fp, "%s=%s\n", entry->key, entry->value);
        }
        
        fprintf(fp, "\n");
    }
    
    fclose(fp);
    config.modified = false;
    printf("Saved configuration to: %s\n", path);
    return true;
}

// Get string value
const char* win31_config_get_string(const char *section, const char *key, const char *default_value) {
    ConfigSection *sec = get_section(section, false);
    if (sec) {
        ConfigEntry *entry = get_entry(sec, key, false);
        if (entry && entry->value[0] != '\0') {
            return entry->value;
        }
    }
    return default_value;
}

// Get integer value
int win31_config_get_int(const char *section, const char *key, int default_value) {
    const char *str = win31_config_get_string(section, key, NULL);
    if (str) {
        return atoi(str);
    }
    return default_value;
}

// Get boolean value
bool win31_config_get_bool(const char *section, const char *key, bool default_value) {
    const char *str = win31_config_get_string(section, key, NULL);
    if (str) {
        if (strcasecmp(str, "true") == 0 || strcasecmp(str, "yes") == 0 || 
            strcasecmp(str, "1") == 0 || strcasecmp(str, "on") == 0) {
            return true;
        }
        if (strcasecmp(str, "false") == 0 || strcasecmp(str, "no") == 0 || 
            strcasecmp(str, "0") == 0 || strcasecmp(str, "off") == 0) {
            return false;
        }
    }
    return default_value;
}

// Get float value
float win31_config_get_float(const char *section, const char *key, float default_value) {
    const char *str = win31_config_get_string(section, key, NULL);
    if (str) {
        return atof(str);
    }
    return default_value;
}

// Set string value
void win31_config_set_string(const char *section, const char *key, const char *value) {
    ConfigSection *sec = get_section(section, true);
    if (sec) {
        ConfigEntry *entry = get_entry(sec, key, true);
        if (entry) {
            strncpy(entry->value, value, sizeof(entry->value) - 1);
            config.modified = true;
        }
    }
}

// Set integer value
void win31_config_set_int(const char *section, const char *key, int value) {
    char str[32];
    snprintf(str, sizeof(str), "%d", value);
    win31_config_set_string(section, key, str);
}

// Set boolean value
void win31_config_set_bool(const char *section, const char *key, bool value) {
    win31_config_set_string(section, key, value ? "true" : "false");
}

// Set float value
void win31_config_set_float(const char *section, const char *key, float value) {
    char str[32];
    snprintf(str, sizeof(str), "%.2f", value);
    win31_config_set_string(section, key, str);
}

// Check if config has been modified
bool win31_config_is_modified(void) {
    return config.modified;
}

// Get config file path
const char* win31_config_get_path(void) {
    return config.filepath;
}

// Cleanup configuration system
void win31_config_cleanup(void) {
    if (config.modified) {
        win31_config_save(NULL);
    }
}
