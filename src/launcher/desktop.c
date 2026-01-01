/**
 * Desktop Entry Parser Implementation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "retrowave/desktop.h"

// Standard desktop directories
static const char *desktop_directories[] = {
    "/usr/share/applications",
    "/usr/local/share/applications",
    "~/.local/share/applications",
    "/var/lib/snapd/desktop/applications",
    NULL
};

// Category mappings
static const struct {
    const char *name;
    ApplicationCategory category;
} category_map[] = {
    {"AudioVideo", CAT_AUDIO_VIDEO},
    {"Audio", CAT_AUDIO},
    {"Video", CAT_VIDEO},
    {"Development", CAT_DEVELOPMENT},
    {"Education", CAT_EDUCATION},
    {"Game", CAT_GAME},
    {"Graphics", CAT_GRAPHICS},
    {"Network", CAT_NETWORK},
    {"Office", CAT_OFFICE},
    {"Science", CAT_SCIENCE},
    {"Settings", CAT_SETTINGS},
    {"System", CAT_SYSTEM},
    {"Utility", CAT_UTILITY},
    {NULL, CAT_OTHER}
};

// Helper functions
static char *trim_whitespace(char *str);
static char *unescape_string(const char *str);
static char *expand_path(const char *path);
static bool parse_boolean(const char *value);
static void parse_categories(DesktopEntry *entry, const char *categories_str);

/**
 * Initialize desktop database
 */
bool desktop_database_init(DesktopDatabase *db) {
    if (!db) return false;
    
    memset(db, 0, sizeof(DesktopDatabase));
    
    // Initial allocation
    db->max_entries = 256;
    db->entries = calloc(db->max_entries, sizeof(DesktopEntry));
    
    if (!db->entries) {
        fprintf(stderr, "Failed to allocate memory for desktop database\n");
        return false;
    }
    
    return true;
}

/**
 * Clean up desktop database
 */
void desktop_database_cleanup(DesktopDatabase *db) {
    if (!db) return;
    
    // Free all entries
    for (int i = 0; i < db->num_entries; i++) {
        desktop_entry_free(&db->entries[i]);
    }
    
    // Free the array
    free(db->entries);
    free(db->search_index);
    
    memset(db, 0, sizeof(DesktopDatabase));
}

/**
 * Scan standard directories for .desktop files
 */
bool desktop_database_scan(DesktopDatabase *db) {
    if (!db) return false;
    
    printf("Scanning desktop directories...\n");
    
    for (int i = 0; desktop_directories[i]; i++) {
        const char *dir_path = desktop_directories[i];
        
        // Expand ~ to home directory
        char expanded_path[512];
        strncpy(expanded_path, dir_path, sizeof(expanded_path));
        
        if (expanded_path[0] == '~') {
            const char *home = getenv("HOME");
            if (home) {
                snprintf(expanded_path, sizeof(expanded_path), "%s%s", 
                        home, dir_path + 1);
            }
        }
        
        DIR *dir = opendir(expanded_path);
        if (!dir) {
            continue; // Directory doesn't exist or can't access
        }
        
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strstr(entry->d_name, ".desktop")) {
                char filepath[1024];
                snprintf(filepath, sizeof(filepath), "%s/%s", 
                        expanded_path, entry->d_name);
                
                DesktopEntry *desktop_entry = desktop_parse_file(filepath);
                if (desktop_entry) {
                    if (!desktop_database_add_entry(db, desktop_entry)) {
                        desktop_entry_free(desktop_entry);
                        free(desktop_entry);
                    }
                }
            }
        }
        
        closedir(dir);
    }
    
    printf("Found %d desktop entries\n", db->num_entries);
    return true;
}

/**
 * Parse a single .desktop file
 */
DesktopEntry *desktop_parse_file(const char *filepath) {
    if (!filepath) return NULL;
    
    FILE *file = fopen(filepath, "r");
    if (!file) {
        return NULL;
    }
    
    // Read entire file
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char *content = malloc(file_size + 1);
    if (!content) {
        fclose(file);
        return NULL;
    }
    
    fread(content, 1, file_size, file);
    content[file_size] = '\0';
    fclose(file);
    
    // Create and parse entry
    DesktopEntry *entry = calloc(1, sizeof(DesktopEntry));
    if (!entry) {
        free(content);
        return NULL;
    }
    
    if (!desktop_parse_entry(entry, content)) {
        free(content);
        free(entry);
        return NULL;
    }
    
    free(content);
    
    // Store filename
    strncpy(entry->filename, filepath, sizeof(entry->filename) - 1);
    
    // Get file modification time
    struct stat st;
    if (stat(filepath, &st) == 0) {
        entry->last_modified = st.st_mtime;
    }
    
    return entry;
}

/**
 * Parse desktop entry from string
 */
bool desktop_parse_entry(DesktopEntry *entry, const char *content) {
    if (!entry || !content) return false;
    
    // Initialize entry
    memset(entry, 0, sizeof(DesktopEntry));
    entry->type = DESKTOP_TYPE_APPLICATION;
    entry->startup_notify = true; // Default value
    
    char *content_copy = strdup(content);
    char *line = strtok(content_copy, "\n");
    bool in_desktop_entry = false;
    
    while (line) {
        // Trim whitespace
        line = trim_whitespace(line);
        
        // Skip empty lines and comments
        if (strlen(line) == 0 || line[0] == '#') {
            line = strtok(NULL, "\n");
            continue;
        }
        
        // Check for group header
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (end) {
                *end = '\0';
                if (strcmp(line + 1, "Desktop Entry") == 0) {
                    in_desktop_entry = true;
                } else {
                    in_desktop_entry = false;
                }
            }
        } else if (in_desktop_entry) {
            // Parse key-value pairs
            char *equals = strchr(line, '=');
            if (equals) {
                *equals = '\0';
                char *key = trim_whitespace(line);
                char *value = trim_whitespace(equals + 1);
                
                // Remove quotes and unescape
                if (value[0] == '"' && value[strlen(value) - 1] == '"') {
                    value[strlen(value) - 1] = '\0';
                    value++;
                }
                char *unescaped = unescape_string(value);
                
                // Parse known keys
                if (strcmp(key, "Type") == 0) {
                    if (strcmp(unescaped, "Application") == 0) {
                        entry->type = DESKTOP_TYPE_APPLICATION;
                    } else if (strcmp(unescaped, "Link") == 0) {
                        entry->type = DESKTOP_TYPE_LINK;
                    } else if (strcmp(unescaped, "Directory") == 0) {
                        entry->type = DESKTOP_TYPE_DIRECTORY;
                    }
                } else if (strcmp(key, "Name") == 0) {
                    strncpy(entry->name, unescaped, sizeof(entry->name) - 1);
                } else if (strcmp(key, "GenericName") == 0) {
                    strncpy(entry->generic_name, unescaped, sizeof(entry->generic_name) - 1);
                } else if (strcmp(key, "Comment") == 0) {
                    strncpy(entry->comment, unescaped, sizeof(entry->comment) - 1);
                } else if (strcmp(key, "Exec") == 0) {
                    strncpy(entry->exec, unescaped, sizeof(entry->exec) - 1);
                } else if (strcmp(key, "TryExec") == 0) {
                    strncpy(entry->try_exec, unescaped, sizeof(entry->try_exec) - 1);
                } else if (strcmp(key, "Path") == 0) {
                    strncpy(entry->path, unescaped, sizeof(entry->path) - 1);
                } else if (strcmp(key, "Icon") == 0) {
                    strncpy(entry->icon, unescaped, sizeof(entry->icon) - 1);
                } else if (strcmp(key, "Categories") == 0) {
                    parse_categories(entry, unescaped);
                } else if (strcmp(key, "Keywords") == 0) {
                    strncpy(entry->keywords, unescaped, sizeof(entry->keywords) - 1);
                } else if (strcmp(key, "MimeType") == 0) {
                    strncpy(entry->mimetype, unescaped, sizeof(entry->mimetype) - 1);
                } else if (strcmp(key, "URL") == 0) {
                    strncpy(entry->url, unescaped, sizeof(entry->url) - 1);
                } else if (strcmp(key, "StartupWMClass") == 0) {
                    strncpy(entry->startup_wm_class, unescaped, sizeof(entry->startup_wm_class) - 1);
                } else if (strcmp(key, "Terminal") == 0) {
                    entry->flags.terminal = parse_boolean(unescaped);
                } else if (strcmp(key, "NoDisplay") == 0) {
                    entry->flags.no_display = parse_boolean(unescaped);
                } else if (strcmp(key, "Hidden") == 0) {
                    entry->flags.hidden = parse_boolean(unescaped);
                } else if (strcmp(key, "StartupNotify") == 0) {
                    entry->flags.startup_notify = parse_boolean(unescaped);
                } else if (strcmp(key, "DBusActivatable") == 0) {
                    entry->flags.dbus_activatable = parse_boolean(unescaped);
                }
                
                free(unescaped);
            }
        }
        
        line = strtok(NULL, "\n");
    }
    
    free(content_copy);
    
    // Don't show entries marked as hidden or no display
    if (entry->flags.hidden || entry->flags.no_display) {
        return false;
    }
    
    return true;
}

/**
 * Free desktop entry resources
 */
void desktop_entry_free(DesktopEntry *entry) {
    // Nothing to free - all fields are stack allocated
    (void)entry;
}

/**
 * Add entry to database
 */
bool desktop_database_add_entry(DesktopDatabase *db, const DesktopEntry *entry) {
    if (!db || !entry) return false;
    
    // Check if we need to resize
    if (db->num_entries >= db->max_entries) {
        int new_max = db->max_entries * 2;
        DesktopEntry *new_entries = realloc(db->entries, 
                                         new_max * sizeof(DesktopEntry));
        if (!new_entries) {
            return false;
        }
        
        db->entries = new_entries;
        db->max_entries = new_max;
    }
    
    // Copy entry
    db->entries[db->num_entries] = *entry;
    db->num_entries++;
    db->dirty = true;
    
    return true;
}

/**
 * Find entry by filename
 */
DesktopEntry *desktop_database_find_by_file(DesktopDatabase *db, const char *filename) {
    if (!db || !filename) return NULL;
    
    for (int i = 0; i < db->num_entries; i++) {
        if (strcmp(db->entries[i].filename, filename) == 0) {
            return &db->entries[i];
        }
    }
    
    return NULL;
}

/**
 * Find entries by category
 */
int desktop_database_find_by_category(DesktopDatabase *db, 
                                   ApplicationCategory category,
                                   DesktopEntry **results, int max_results) {
    if (!db || !results || max_results <= 0) return 0;
    
    int count = 0;
    for (int i = 0; i < db->num_entries && count < max_results; i++) {
        for (int j = 0; j < db->entries[i].num_categories; j++) {
            if (db->entries[i].categories[j] == category) {
                results[count++] = &db->entries[i];
                break;
            }
        }
    }
    
    return count;
}

/**
 * Search entries by name/comment/keywords
 */
int desktop_database_search(DesktopDatabase *db, const char *query,
                         DesktopEntry **results, int max_results) {
    if (!db || !query || !results || max_results <= 0) return 0;
    
    int count = 0;
    char *lower_query = strdup(query);
    for (char *p = lower_query; *p; p++) {
        *p = tolower(*p);
    }
    
    for (int i = 0; i < db->num_entries && count < max_results; i++) {
        DesktopEntry *entry = &db->entries[i];
        
        // Check name
        char *lower_name = strdup(entry->name);
        for (char *p = lower_name; *p; p++) {
            *p = tolower(*p);
        }
        
        if (strstr(lower_name, lower_query)) {
            results[count++] = entry;
            free(lower_name);
            continue;
        }
        free(lower_name);
        
        // Check comment
        if (entry->comment[0]) {
            char *lower_comment = strdup(entry->comment);
            for (char *p = lower_comment; *p; p++) {
                *p = tolower(*p);
            }
            
            if (strstr(lower_comment, lower_query)) {
                results[count++] = entry;
                free(lower_comment);
                continue;
            }
            free(lower_comment);
        }
        
        // Check keywords
        if (entry->keywords[0]) {
            char *lower_keywords = strdup(entry->keywords);
            for (char *p = lower_keywords; *p; p++) {
                *p = tolower(*p);
            }
            
            if (strstr(lower_keywords, lower_query)) {
                results[count++] = entry;
                free(lower_keywords);
                continue;
            }
            free(lower_keywords);
        }
    }
    
    free(lower_query);
    return count;
}

/**
 * Get category name as string
 */
const char *desktop_category_name(ApplicationCategory category) {
    static const char *names[] = {
        "Audio & Video",
        "Audio",
        "Video",
        "Development",
        "Education",
        "Games",
        "Graphics",
        "Network",
        "Office",
        "Science",
        "Settings",
        "System",
        "Utilities",
        "Other"
    };
    
    if (category >= 0 && category < CAT_COUNT) {
        return names[category];
    }
    
    return "Other";
}

/**
 * Get category icon name
 */
const char *desktop_category_icon(ApplicationCategory category) {
    static const char *icons[] = {
        "applications-multimedia",
        "audio-x-generic",
        "video-x-generic",
        "applications-development",
        "applications-education",
        "applications-games",
        "applications-graphics",
        "applications-internet",
        "applications-office",
        "applications-science",
        "preferences-system",
        "applications-system",
        "applications-utilities",
        "applications-other"
    };
    
    if (category >= 0 && category < CAT_COUNT) {
        return icons[category];
    }
    
    return "applications-other";
}

/**
 * Parse category string to enum
 */
ApplicationCategory desktop_parse_category(const char *category_str) {
    if (!category_str) return CAT_OTHER;
    
    for (int i = 0; category_map[i].name; i++) {
        if (strcmp(category_str, category_map[i].name) == 0) {
            return category_map[i].category;
        }
    }
    
    return CAT_OTHER;
}

/**
 * Execute desktop entry
 */
bool desktop_entry_execute(const DesktopEntry *entry, const char *args) {
    if (!entry || !entry->exec[0]) return false;
    
    char command[1024];
    snprintf(command, sizeof(command), "%s %s", entry->exec, args ? args : "");
    
    printf("Executing: %s\n", command);
    
    // Change to working directory if specified
    if (entry->path[0]) {
        chdir(expand_path(entry->path));
    }
    
    // Execute command
    int result = system(command);
    
    return (result == 0);
}

/**
 * Increment launch count for entry
 */
void desktop_entry_increment_launch(DesktopDatabase *db, DesktopEntry *entry) {
    if (!db || !entry) return;
    
    entry->launch_count++;
    entry->last_launched = time(NULL);
    db->dirty = true;
}

/**
 * Toggle favorite status
 */
void desktop_entry_toggle_favorite(DesktopDatabase *db, DesktopEntry *entry) {
    if (!db || !entry) return;
    
    entry->favorite = !entry->favorite;
    db->dirty = true;
}

// Helper function implementations

static char *trim_whitespace(char *str) {
    if (!str) return NULL;
    
    char *end;
    
    // Trim leading space
    while (isspace((unsigned char)*str)) {
        str++;
    }
    
    if (*str == '\0') {
        return str;
    }
    
    // Trim trailing space
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        end--;
    }
    
    // Write new null terminator
    end[1] = '\0';
    
    return str;
}

static char *unescape_string(const char *str) {
    if (!str) return NULL;
    
    char *result = malloc(strlen(str) + 1);
    if (!result) return NULL;
    
    char *dst = result;
    while (*str) {
        if (*str == '\\') {
            str++;
            if (*str) {
                switch (*str) {
                    case 's': *dst++ = ' '; break;
                    case 'n': *dst++ = '\n'; break;
                    case 't': *dst++ = '\t'; break;
                    case 'r': *dst++ = '\r'; break;
                    case '\\': *dst++ = '\\'; break;
                    default: *dst++ = *str; break;
                }
                str++;
            }
        } else {
            *dst++ = *str++;
        }
    }
    *dst = '\0';
    
    return result;
}

static char *expand_path(const char *path) {
    if (!path) return NULL;
    
    if (path[0] == '~') {
        const char *home = getenv("HOME");
        if (home) {
            char *expanded = malloc(strlen(home) + strlen(path));
            if (expanded) {
                sprintf(expanded, "%s%s", home, path + 1);
                return expanded;
            }
        }
    }
    
    return strdup(path);
}

static bool parse_boolean(const char *value) {
    if (!value) return false;
    
    return (strcasecmp(value, "true") == 0 ||
            strcasecmp(value, "1") == 0 ||
            strcasecmp(value, "yes") == 0 ||
            strcasecmp(value, "on") == 0);
}

static void parse_categories(DesktopEntry *entry, const char *categories_str) {
    if (!entry || !categories_str) return;
    
    char *categories_copy = strdup(categories_str);
    char *category = strtok(categories_copy, ";");
    
    while (category && entry->num_categories < CAT_COUNT) {
        category = trim_whitespace(category);
        if (strlen(category) > 0) {
            ApplicationCategory cat = desktop_parse_category(category);
            entry->categories[entry->num_categories++] = cat;
        }
        category = strtok(NULL, ";");
    }
    
    free(categories_copy);
}
