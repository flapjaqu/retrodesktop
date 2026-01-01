#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "retrowave/switcher.h"
#include "retrowave/window_stack.h"
#include "retrowave/theme.h"

#define SWITCHER_WIDTH 400
#define SWITCHER_ITEM_HEIGHT 60
#define SWITCHER_MAX_ITEMS 8
#define SWITCHER_PADDING 10
#define SWITCHER_MARGIN 20

void switcher_toggle(SwitcherManager* sm) {
    if (!sm) return;
    
    if (sm->switcher.active) {
        switcher_hide(sm);
    } else {
        switcher_show(sm);
    }
}
