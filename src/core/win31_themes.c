// Win3.1 Theme Collection - Multiple classic color schemes
#include "retrowave/win31_themes.h"
#include <stdio.h>
#include <string.h>

// Classic Windows 3.1 (Default)
Win31ColorScheme scheme_win31_classic = {
    .name = "Windows 3.1 Classic",
    .desktop_bg = 0x008080,      // Teal
    .titlebar_active = 0x000080,  // Navy blue
    .titlebar_inactive = 0x808080, // Gray
    .titlebar_text = 0xFFFFFF,    // White
    .window_bg = 0xC0C0C0,        // Light gray
    .window_text = 0x000000,      // Black
    .button_face = 0xC0C0C0,      // Light gray
    .button_highlight = 0xFFFFFF, // White
    .button_shadow = 0x808080,    // Dark gray
    .button_dark = 0x000000,      // Black
    .menu_bg = 0xC0C0C0,
    .menu_text = 0x000000,
    .menu_highlight = 0x000080,
    .menu_highlight_text = 0xFFFFFF,
    .scrollbar_bg = 0xC0C0C0,
    .scrollbar_thumb = 0x808080
};

// Windows 3.1 Hot Dog Stand (infamous high contrast)
Win31ColorScheme scheme_hotdog_stand = {
    .name = "Hot Dog Stand",
    .desktop_bg = 0xFF0000,       // Red
    .titlebar_active = 0xFFFF00,  // Yellow
    .titlebar_inactive = 0x808000, // Olive
    .titlebar_text = 0x000000,    // Black
    .window_bg = 0xFFFF00,        // Yellow
    .window_text = 0xFF0000,      // Red
    .button_face = 0xFFFF00,      // Yellow
    .button_highlight = 0xFFFFFF, // White
    .button_shadow = 0x808000,    // Olive
    .button_dark = 0x000000,      // Black
    .menu_bg = 0xFFFF00,
    .menu_text = 0xFF0000,
    .menu_highlight = 0xFF0000,
    .menu_highlight_text = 0xFFFF00,
    .scrollbar_bg = 0xFFFF00,
    .scrollbar_thumb = 0xFF0000
};

// Windows 3.1 Bordeaux
Win31ColorScheme scheme_bordeaux = {
    .name = "Bordeaux",
    .desktop_bg = 0x400040,       // Dark purple
    .titlebar_active = 0x800040,  // Burgundy
    .titlebar_inactive = 0x404040, // Dark gray
    .titlebar_text = 0xFFFFFF,    // White
    .window_bg = 0xC0C0C0,        // Light gray
    .window_text = 0x000000,      // Black
    .button_face = 0xC0C0C0,
    .button_highlight = 0xFFFFFF,
    .button_shadow = 0x808080,
    .button_dark = 0x000000,
    .menu_bg = 0xC0C0C0,
    .menu_text = 0x000000,
    .menu_highlight = 0x800040,
    .menu_highlight_text = 0xFFFFFF,
    .scrollbar_bg = 0xC0C0C0,
    .scrollbar_thumb = 0x800040
};

// Windows 3.1 Ocean
Win31ColorScheme scheme_ocean = {
    .name = "Ocean",
    .desktop_bg = 0x004080,       // Deep blue
    .titlebar_active = 0x0080C0,  // Cyan blue
    .titlebar_inactive = 0x406080, // Slate blue
    .titlebar_text = 0xFFFFFF,    // White
    .window_bg = 0xC0D0E0,        // Light blue-gray
    .window_text = 0x000040,      // Dark blue
    .button_face = 0xC0D0E0,
    .button_highlight = 0xFFFFFF,
    .button_shadow = 0x608090,
    .button_dark = 0x000040,
    .menu_bg = 0xC0D0E0,
    .menu_text = 0x000040,
    .menu_highlight = 0x0080C0,
    .menu_highlight_text = 0xFFFFFF,
    .scrollbar_bg = 0xC0D0E0,
    .scrollbar_thumb = 0x0080C0
};

// Windows 3.1 Monochrome
Win31ColorScheme scheme_monochrome = {
    .name = "Monochrome",
    .desktop_bg = 0x000000,       // Black
    .titlebar_active = 0xFFFFFF,  // White
    .titlebar_inactive = 0x808080, // Gray
    .titlebar_text = 0x000000,    // Black
    .window_bg = 0xFFFFFF,        // White
    .window_text = 0x000000,      // Black
    .button_face = 0xC0C0C0,
    .button_highlight = 0xFFFFFF,
    .button_shadow = 0x808080,
    .button_dark = 0x000000,
    .menu_bg = 0xFFFFFF,
    .menu_text = 0x000000,
    .menu_highlight = 0x000000,
    .menu_highlight_text = 0xFFFFFF,
    .scrollbar_bg = 0xC0C0C0,
    .scrollbar_thumb = 0x000000
};

// Windows 3.1 Emerald City
Win31ColorScheme scheme_emerald = {
    .name = "Emerald City",
    .desktop_bg = 0x004000,       // Dark green
    .titlebar_active = 0x008040,  // Emerald
    .titlebar_inactive = 0x406040, // Olive green
    .titlebar_text = 0xFFFFFF,    // White
    .window_bg = 0xC0E0C0,        // Light green
    .window_text = 0x004000,      // Dark green
    .button_face = 0xC0E0C0,
    .button_highlight = 0xFFFFFF,
    .button_shadow = 0x608060,
    .button_dark = 0x004000,
    .menu_bg = 0xC0E0C0,
    .menu_text = 0x004000,
    .menu_highlight = 0x008040,
    .menu_highlight_text = 0xFFFFFF,
    .scrollbar_bg = 0xC0E0C0,
    .scrollbar_thumb = 0x008040
};

// Windows 3.1 Plasma Power Saver
Win31ColorScheme scheme_plasma = {
    .name = "Plasma Power Saver",
    .desktop_bg = 0x000000,       // Black
    .titlebar_active = 0xFF00FF,  // Magenta
    .titlebar_inactive = 0x800080, // Purple
    .titlebar_text = 0x000000,    // Black
    .window_bg = 0x000000,        // Black
    .window_text = 0x00FF00,      // Green (CRT style)
    .button_face = 0x400040,
    .button_highlight = 0xFF00FF,
    .button_shadow = 0x400040,
    .button_dark = 0x000000,
    .menu_bg = 0x000000,
    .menu_text = 0x00FF00,
    .menu_highlight = 0xFF00FF,
    .menu_highlight_text = 0x000000,
    .scrollbar_bg = 0x400040,
    .scrollbar_thumb = 0xFF00FF
};

// Windows 95 Preview (forward-looking)
Win31ColorScheme scheme_win95 = {
    .name = "Windows 95 Preview",
    .desktop_bg = 0x008080,       // Teal
    .titlebar_active = 0x000080,  // Navy
    .titlebar_inactive = 0x808080, // Gray
    .titlebar_text = 0xFFFFFF,    // White
    .window_bg = 0xC0C0C0,        // Silver
    .window_text = 0x000000,      // Black
    .button_face = 0xC0C0C0,
    .button_highlight = 0xFFFFFF,
    .button_shadow = 0x808080,
    .button_dark = 0x404040,
    .menu_bg = 0xC0C0C0,
    .menu_text = 0x000000,
    .menu_highlight = 0x000080,
    .menu_highlight_text = 0xFFFFFF,
    .scrollbar_bg = 0xC0C0C0,
    .scrollbar_thumb = 0x808080
};

// All available schemes
static Win31ColorScheme* all_schemes[] = {
    &scheme_win31_classic,
    &scheme_hotdog_stand,
    &scheme_bordeaux,
    &scheme_ocean,
    &scheme_monochrome,
    &scheme_emerald,
    &scheme_plasma,
    &scheme_win95
};

static int num_schemes = sizeof(all_schemes) / sizeof(all_schemes[0]);
static int current_scheme_index = 0;
static Win31ColorScheme* current_scheme = NULL;

// Initialize theme system
void win31_themes_init(void) {
    current_scheme = &scheme_win31_classic;
    current_scheme_index = 0;
    printf("Theme system initialized with %d schemes\n", num_schemes);
}

// Get current color scheme
Win31ColorScheme* win31_get_current_scheme(void) {
    if (!current_scheme) {
        current_scheme = &scheme_win31_classic;
    }
    return current_scheme;
}

// Set color scheme by index
void win31_set_scheme(int index) {
    if (index >= 0 && index < num_schemes) {
        current_scheme_index = index;
        current_scheme = all_schemes[index];
        printf("Theme changed to: %s\n", current_scheme->name);
    }
}

// Set color scheme by name
void win31_set_scheme_by_name(const char* name) {
    for (int i = 0; i < num_schemes; i++) {
        if (strcmp(all_schemes[i]->name, name) == 0) {
            win31_set_scheme(i);
            return;
        }
    }
    printf("Theme not found: %s\n", name);
}

// Cycle to next scheme
void win31_next_scheme(void) {
    current_scheme_index = (current_scheme_index + 1) % num_schemes;
    current_scheme = all_schemes[current_scheme_index];
    printf("Theme changed to: %s\n", current_scheme->name);
}

// Cycle to previous scheme
void win31_prev_scheme(void) {
    current_scheme_index = (current_scheme_index - 1 + num_schemes) % num_schemes;
    current_scheme = all_schemes[current_scheme_index];
    printf("Theme changed to: %s\n", current_scheme->name);
}

// Get number of available schemes
int win31_get_scheme_count(void) {
    return num_schemes;
}

// Get scheme by index
Win31ColorScheme* win31_get_scheme(int index) {
    if (index >= 0 && index < num_schemes) {
        return all_schemes[index];
    }
    return NULL;
}

// Get current scheme index
int win31_get_current_scheme_index(void) {
    return current_scheme_index;
}

// Get scheme name by index
const char* win31_get_scheme_name(int index) {
    if (index >= 0 && index < num_schemes) {
        return all_schemes[index]->name;
    }
    return NULL;
}
