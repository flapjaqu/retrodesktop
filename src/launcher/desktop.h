/**
 * Desktop Entry Parser
 * 
 * Handles parsing of .desktop files according to freedesktop.org specification
 */

#ifndef RETROWAVE_DESKTOP_H
#define RETROWAVE_DESKTOP_H

#include <stdbool.h>
#include <time.h>

// Maximum sizes for desktop entry fields
#define MAX_DESKTOP_NAME 256
#define MAX_DESKTOP_EXEC 512
#define MAX_DESKTOP_ICON 256
#define MAX_DESKTOP_COMMENT 512
#define MAX_DESKTOP_CATEGORIES 512
#define MAX_DESKTOP_KEYWORDS 512
#define MAX_DESKTOP_MIMETYPE 256
#define MAX_DESKTOP_PATH 512
#define MAX_DESKTOP_FILENAME 256

// Desktop entry types
typedef enum {
    DESKTOP_TYPE_APPLICATION,
    DESKTOP_TYPE_LINK,
    DESKTOP_TYPE_DIRECTORY
} DesktopType;

// Desktop entry flags
typedef struct {
    bool no_display;          // Don't show in menus
    bool hidden;              // Hidden entry
    bool terminal;            // Run in terminal
    bool startup_notify;       // Startup notification
    bool dbus_activatable;     // D-Bus activation
} DesktopFlags;

// Application categories
typedef enum {
    CAT_AUDIO_VIDEO,
    CAT_AUDIO,
    CAT_VIDEO,
    CAT_DEVELOPMENT,
    CAT_EDUCATION,
    CAT_GAME,
    CAT_GRAPHICS,
    CAT_NETWORK,
    CAT_OFFICE,
    CAT_SCIENCE,
    CAT_SETTINGS,
    CAT_SYSTEM,
    CAT_UTILITY,
    CAT_OTHER,
    CAT_COUNT
} ApplicationCategory;

// Desktop entry structure
typedef struct {
    // Basic information
    char filename[MAX_DESKTOP_FILENAME];
    DesktopType type;
    DesktopFlags flags;
    
    // Display information
    char name[MAX_DESKTOP_NAME];
    char name_localized[MAX_DESKTOP_NAME];  // Localized name
    char generic_name[MAX_DESKTOP_NAME];
    char comment[MAX_DESKTOP_COMMENT];
    char comment_localized[MAX_DESKTOP_COMMENT];
    
    // Execution
    char exec[MAX_DESKTOP_EXEC];
    char try_exec[MAX_DESKTOP_EXEC];
    char path[MAX_DESKTOP_PATH];
    char working_directory[MAX_DESKTOP_PATH];
    
    // Appearance
    char icon[MAX_DESKTOP_ICON];
    char icon_theme[MAX_DESKTOP_ICON];
    
    // Classification
    ApplicationCategory categories[CAT_COUNT];
    int num_categories;
    char keywords[MAX_DESKTOP_KEYWORDS];
    char mimetype[MAX_DESKTOP_MIMETYPE];
    
    // Additional
    char url[MAX_DESKTOP_PATH];
    char startup_wm_class[MAX_DESKTOP_NAME];
    time_t last_modified;
    
    // Runtime data
    int launch_count;          // Number of times launched
    time_t last_launched;      // Last launch time
    bool favorite;             // User favorite
} DesktopEntry;

// Desktop database structure
typedef struct {
    DesktopEntry *entries;
    int num_entries;
    int max_entries;
    char *search_index;         // For fast search
    bool dirty;                // Needs rebuild
} DesktopDatabase;

// Function declarations

/**
 * Initialize desktop database
 */
bool desktop_database_init(DesktopDatabase *db);

/**
 * Clean up desktop database
 */
void desktop_database_cleanup(DesktopDatabase *db);

/**
 * Scan standard directories for .desktop files
 */
bool desktop_database_scan(DesktopDatabase *db);

/**
 * Parse a single .desktop file
 */
DesktopEntry *desktop_parse_file(const char *filepath);

/**
 * Parse desktop entry from string
 */
bool desktop_parse_entry(DesktopEntry *entry, const char *content);

/**
 * Free desktop entry resources
 */
void desktop_entry_free(DesktopEntry *entry);

/**
 * Add entry to database
 */
bool desktop_database_add_entry(DesktopDatabase *db, const DesktopEntry *entry);

/**
 * Find entry by filename
 */
DesktopEntry *desktop_database_find_by_file(DesktopDatabase *db, const char *filename);

/**
 * Find entries by category
 */
int desktop_database_find_by_category(DesktopDatabase *db, 
                                   ApplicationCategory category,
                                   DesktopEntry **results, int max_results);

/**
 * Search entries by name/comment/keywords
 */
int desktop_database_search(DesktopDatabase *db, const char *query,
                         DesktopEntry **results, int max_results);

/**
 * Get category name as string
 */
const char *desktop_category_name(ApplicationCategory category);

/**
 * Get category icon name
 */
const char *desktop_category_icon(ApplicationCategory category);

/**
 * Parse category string to enum
 */
ApplicationCategory desktop_parse_category(const char *category_str);

/**
 * Execute desktop entry
 */
bool desktop_entry_execute(const DesktopEntry *entry, const char *args);

/**
 * Increment launch count for entry
 */
void desktop_entry_increment_launch(DesktopDatabase *db, DesktopEntry *entry);

/**
 * Toggle favorite status
 */
void desktop_entry_toggle_favorite(DesktopDatabase *db, DesktopEntry *entry);

#endif // RETROWAVE_DESKTOP_H
