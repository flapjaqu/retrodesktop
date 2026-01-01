#ifndef RETROWAVE_WINDOW_DECORATION_H
#define RETROWAVE_WINDOW_DECORATION_H

#include "retrowave/wm.h"

// Window decoration constants
#define BORDER_WIDTH 2
#define TITLEBAR_HEIGHT 24

// Create window decorations (titlebar, borders, buttons)
void create_window_decoration(WindowManager *wm, WindowFrame *frame);

// Update window title display
void update_window_title(WindowManager *wm, WindowFrame *frame);

#endif // RETROWAVE_WINDOW_DECORATION_H
