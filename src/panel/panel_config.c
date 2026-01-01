/**
 * Panel Configuration
 * 
 * Handles panel configuration, theming, and appearance settings.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "retrowave/panel.h"
#include "retrowave/theme.h"

/**
 * Initialize default panel configuration
 */
void panel_init_default_config(PanelConfig *config) {
    if (!config) return;
    
    // Set default configuration
    config->height = 32;
    config->icon_size = 24;
    config->padding = 4;
    config->spacing = 4;
    config->auto_hide = false;
    config->hide_delay = 500;  // ms
    config->show_delay = 200;  // ms
    config->position = PANEL_POSITION_BOTTOM;
    config->show_window_icons = true;
    config->show_clock = true;
    config->show_workspaces = true;
    config->show_system_tray = true;
    config->show_window_list = true;
}

/**
 * Apply theme to panel
 */
void panel_apply_theme(Panel *panel, Theme *theme) {
    if (!panel || !theme) return;
    
    // Apply theme colors
    panel->bg_color = theme->colors[THEME_COLOR_PANEL_BG];
    panel->fg_color = theme->colors[THEME_COLOR_PANEL_FG];
    panel->active_color = theme->colors[THEME_COLOR_ACTIVE];
    panel->hover_color = theme->colors[THEME_COLOR_HOVER];
    panel->border_color = theme->colors[THEME_COLOR_BORDER];
    
    // Update panel appearance
    if (panel->running) {
        XSetWindowBackground(panel->display, panel->window, panel->bg_color);
        XClearWindow(panel->display, panel->window);
    }
}

/**
 * Load panel configuration from file
 * Returns true if successful, false otherwise
 */
bool panel_load_config(PanelConfig *config, const char *filename) {
    if (!config || !filename) return false;
    
    // TODO: Implement configuration file loading
    // For now, just use default config
    panel_init_default_config(config);
    return true;
}

/**
 * Save panel configuration to file
 * Returns true if successful, false otherwise
 */
bool panel_save_config(const PanelConfig *config, const char *filename) {
    if (!config || !filename) return false;
    
    // TODO: Implement configuration file saving
    return true;
}

/**
 * Set panel position and size based on configuration
 */
void panel_update_geometry(Panel *panel, int screen_width, int screen_height) {
    if (!panel) return;
    
    switch (panel->config.position) {
        case PANEL_POSITION_TOP:
            panel->x = 0;
            panel->y = 0;
            panel->width = screen_width;
            panel->height = panel->config.height;
            break;
            
        case PANEL_POSITION_BOTTOM:
            panel->x = 0;
            panel->y = screen_height - panel->config.height;
            panel->width = screen_width;
            panel->height = panel->config.height;
            break;
            
        case PANEL_POSITION_LEFT:
            panel->x = 0;
            panel->y = 0;
            panel->width = panel->config.height * 2; // Wider for vertical text
            panel->height = screen_height;
            break;
            
        case PANEL_POSITION_RIGHT:
            panel->x = screen_width - (panel->config.height * 2);
            panel->y = 0;
            panel->width = panel->config.height * 2; // Wider for vertical text
            panel->height = screen_height;
            break;
    }
    
    // Update window geometry if panel is running
    if (panel->running) {
        XMoveResizeWindow(panel->display, panel->window, 
                         panel->x, panel->y, 
                         panel->width, panel->height);
    }
}

/**
 * Toggle panel auto-hide
 */
void panel_toggle_autohide(Panel *panel, bool enable) {
    if (!panel) return;
    
    panel->config.auto_hide = enable;
    
    if (enable) {
        // Start hidden if auto-hide is enabled
        panel->visible = false;
        // TODO: Implement auto-hide animation
    } else {
        // Show panel if auto-hide is disabled
        panel->visible = true;
        // TODO: Implement show animation
    }
}

/**
 * Set panel position
 */
void panel_set_position(Panel *panel, PanelPosition position) {
    if (!panel || panel->config.position == position) return;
    
    panel->config.position = position;
    
    // Update panel geometry
    int screen_width = DisplayWidth(panel->display, panel->screen);
    int screen_height = DisplayHeight(panel->display, panel->screen);
    panel_update_geometry(panel, screen_width, screen_height);
    
    // Redraw panel
    if (panel->running) {
        XClearWindow(panel->display, panel->window);
    }
}
