#ifndef RETROWAVE_WIN31_THEMES_H
#define RETROWAVE_WIN31_THEMES_H

#include <X11/Xlib.h>

// Win3.1 Color Scheme structure
typedef struct {
    const char* name;
    unsigned long desktop_bg;
    unsigned long titlebar_active;
    unsigned long titlebar_inactive;
    unsigned long titlebar_text;
    unsigned long window_bg;
    unsigned long window_text;
    unsigned long button_face;
    unsigned long button_highlight;
    unsigned long button_shadow;
    unsigned long button_dark;
    unsigned long menu_bg;
    unsigned long menu_text;
    unsigned long menu_highlight;
    unsigned long menu_highlight_text;
    unsigned long scrollbar_bg;
    unsigned long scrollbar_thumb;
} Win31ColorScheme;

// Predefined schemes
extern Win31ColorScheme scheme_win31_classic;
extern Win31ColorScheme scheme_hotdog_stand;
extern Win31ColorScheme scheme_bordeaux;
extern Win31ColorScheme scheme_ocean;
extern Win31ColorScheme scheme_monochrome;
extern Win31ColorScheme scheme_emerald;
extern Win31ColorScheme scheme_plasma;
extern Win31ColorScheme scheme_win95;

// Theme management
void win31_themes_init(void);
Win31ColorScheme* win31_get_current_scheme(void);
void win31_set_scheme(int index);
void win31_set_scheme_by_name(const char* name);
void win31_next_scheme(void);
void win31_prev_scheme(void);
int win31_get_scheme_count(void);
Win31ColorScheme* win31_get_scheme(int index);
int win31_get_current_scheme_index(void);
const char* win31_get_scheme_name(int index);

#endif // RETROWAVE_WIN31_THEMES_H
