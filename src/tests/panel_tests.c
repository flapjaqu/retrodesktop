/**
 * Panel System Test Suite
 * 
 * Comprehensive tests for the panel system including task management,
 * configuration, rendering, and event handling.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include "retrowave/panel.h"
#include "retrowave/wm.h"

// Test helper functions
static Display *test_display = NULL;
static Window test_root = 0;
static int test_screen = 0;
static Panel test_panel;
static WindowManager test_wm;

// Forward declarations for test functions
static void test_panel_init();
static void test_panel_config();
static void test_task_management();
static void test_task_updates();
static void test_panel_rendering();
static void test_event_handling();
static void test_window_callbacks();
static void test_autohide();
static void test_panel_positioning();

// Test setup and teardown
static void setup_test_environment() {
    // Initialize X11 display for testing
    test_display = XOpenDisplay(NULL);
    if (!test_display) {
        fprintf(stderr, "Failed to open X display for testing\n");
        exit(1);
    }
    
    test_screen = DefaultScreen(test_display);
    test_root = RootWindow(test_display, test_screen);
    
    // Initialize test window manager
    memset(&test_wm, 0, sizeof(WindowManager));
    test_wm.display = test_display;
    test_wm.screen = test_screen;
    test_wm.root = test_root;
    test_wm.screen_width = DisplayWidth(test_display, test_screen);
    test_wm.screen_height = DisplayHeight(test_display, test_screen);
}

static void teardown_test_environment() {
    // Clean up panel if it was initialized
    if (test_panel.running) {
        panel_cleanup(&test_panel);
    }
    
    // Close X display
    if (test_display) {
        XCloseDisplay(test_display);
        test_display = NULL;
    }
}

// Test functions

/**
 * Test panel initialization
 */
static void test_panel_init() {
    printf("Testing panel initialization...\n");
    
    // Initialize panel
    bool result = panel_init(&test_panel, test_display, test_screen, 
                            test_root, test_wm.screen_width, test_wm.screen_height);
    
    assert(result == true);
    assert(test_panel.running == true);
    assert(test_panel.window != 0);
    assert(test_panel.num_tasks == 0);
    assert(test_panel.max_tasks >= 0);
    assert(test_panel.tasks != NULL || test_panel.max_tasks == 0);
    
    printf("✓ Panel initialization successful\n");
}

/**
 * Test panel configuration
 */
static void test_panel_config() {
    printf("Testing panel configuration...\n");
    
    // Test default configuration
    PanelConfig config;
    panel_init_default_config(&config);
    
    assert(config.height > 0);
    assert(config.icon_size > 0);
    assert(config.padding >= 0);
    assert(config.spacing >= 0);
    assert(config.hide_delay >= 0);
    assert(config.show_delay >= 0);
    assert(config.position == PANEL_POSITION_BOTTOM);
    assert(config.show_window_icons == true);
    assert(config.show_clock == true);
    assert(config.show_workspaces == true);
    assert(config.show_system_tray == true);
    assert(config.show_window_list == true);
    
    // Test panel geometry update
    panel_update_geometry(&test_panel, test_wm.screen_width, test_wm.screen_height);
    
    assert(test_panel.width > 0);
    assert(test_panel.height > 0);
    assert(test_panel.x >= 0);
    assert(test_panel.y >= 0);
    
    // Test different positions
    test_panel.config.position = PANEL_POSITION_TOP;
    panel_update_geometry(&test_panel, test_wm.screen_width, test_wm.screen_height);
    assert(test_panel.y == 0);
    
    test_panel.config.position = PANEL_POSITION_BOTTOM;
    panel_update_geometry(&test_panel, test_wm.screen_width, test_wm.screen_height);
    assert(test_panel.y == test_wm.screen_height - test_panel.height);
    
    printf("✓ Panel configuration tests passed\n");
}

/**
 * Test task management
 */
static void test_task_management() {
    printf("Testing task management...\n");
    
    // Test adding tasks
    Window test_window1 = XCreateSimpleWindow(test_display, test_root, 
                                            100, 100, 400, 300, 0,
                                            BlackPixel(test_display, test_screen),
                                            WhitePixel(test_display, test_screen));
    
    Window test_window2 = XCreateSimpleWindow(test_display, test_root, 
                                            200, 200, 500, 400, 0,
                                            BlackPixel(test_display, test_screen),
                                            WhitePixel(test_display, test_screen));
    
    // Add first task
    bool result = panel_add_task(&test_panel, test_window1, "Test Window 1");
    assert(result == true);
    assert(test_panel.num_tasks == 1);
    assert(test_panel.tasks[0].window == test_window1);
    assert(strcmp(test_panel.tasks[0].title, "Test Window 1") == 0);
    assert(test_panel.tasks[0].active == false);
    assert(test_panel.tasks[0].minimized == false);
    
    // Add second task
    result = panel_add_task(&test_panel, test_window2, "Test Window 2");
    assert(result == true);
    assert(test_panel.num_tasks == 2);
    assert(test_panel.tasks[1].window == test_window2);
    assert(strcmp(test_panel.tasks[1].title, "Test Window 2") == 0);
    
    // Test duplicate task (should update existing)
    result = panel_add_task(&test_panel, test_window1, "Updated Title 1");
    assert(result == true);
    assert(test_panel.num_tasks == 2);
    assert(strcmp(test_panel.tasks[0].title, "Updated Title 1") == 0);
    
    // Test removing tasks
    panel_remove_task(&test_panel, test_window1);
    assert(test_panel.num_tasks == 1);
    assert(test_panel.tasks[0].window == test_window2);
    
    panel_remove_task(&test_panel, test_window2);
    assert(test_panel.num_tasks == 0);
    
    // Clean up test windows
    XDestroyWindow(test_display, test_window1);
    XDestroyWindow(test_display, test_window2);
    
    printf("✓ Task management tests passed\n");
}

/**
 * Test task updates
 */
static void test_task_updates() {
    printf("Testing task updates...\n");
    
    Window test_window = XCreateSimpleWindow(test_display, test_root, 
                                           100, 100, 400, 300, 0,
                                           BlackPixel(test_display, test_screen),
                                           WhitePixel(test_display, test_screen));
    
    // Add a task
    panel_add_task(&test_panel, test_window, "Original Title");
    
    // Test title update
    panel_update_task_title(&test_panel, test_window, "New Title");
    assert(strcmp(test_panel.tasks[0].title, "New Title") == 0);
    
    // Test active state
    panel_set_task_active(&test_panel, test_window, true);
    assert(test_panel.tasks[0].active == true);
    
    panel_set_task_active(&test_panel, test_window, false);
    assert(test_panel.tasks[0].active == false);
    
    // Test minimized state
    panel_set_task_minimized(&test_panel, test_window, true);
    assert(test_panel.tasks[0].minimized == true);
    
    panel_set_task_minimized(&test_panel, test_window, false);
    assert(test_panel.tasks[0].minimized == false);
    
    // Clean up
    panel_remove_task(&test_panel, test_window);
    XDestroyWindow(test_display, test_window);
    
    printf("✓ Task update tests passed\n");
}

/**
 * Test panel rendering
 */
static void test_panel_rendering() {
    printf("Testing panel rendering...\n");
    
    // Add some test tasks
    Window test_window1 = XCreateSimpleWindow(test_display, test_root, 
                                            100, 100, 400, 300, 0,
                                            BlackPixel(test_display, test_screen),
                                            WhitePixel(test_display, test_screen));
    
    Window test_window2 = XCreateSimpleWindow(test_display, test_root, 
                                            200, 200, 500, 400, 0,
                                            BlackPixel(test_display, test_screen),
                                            WhitePixel(test_display, test_screen));
    
    panel_add_task(&test_panel, test_window1, "Test Window 1");
    panel_add_task(&test_panel, test_window2, "Test Window 2");
    
    // Test rendering
    panel_render(&test_panel);
    
    // Test update
    panel_update(&test_panel);
    
    // Clean up
    panel_remove_task(&test_panel, test_window1);
    panel_remove_task(&test_panel, test_window2);
    XDestroyWindow(test_display, test_window1);
    XDestroyWindow(test_display, test_window2);
    
    printf("✓ Panel rendering tests passed\n");
}

/**
 * Test event handling
 */
static void test_event_handling() {
    printf("Testing event handling...\n");
    
    // Create a test event
    XEvent ev;
    ev.type = Expose;
    ev.xexpose.window = test_panel.window;
    ev.xexpose.count = 0;
    
    // Test event handling
    panel_handle_event(&test_panel, &ev);
    
    // Test button press event
    ev.type = ButtonPress;
    ev.xbutton.window = test_panel.window;
    ev.xbutton.x = 50;
    ev.xbutton.y = 10;
    ev.xbutton.button = Button1;
    
    panel_handle_event(&test_panel, &ev);
    
    printf("✓ Event handling tests passed\n");
}

/**
 * Test window callbacks
 */
static void test_window_callbacks() {
    printf("Testing window callbacks...\n");
    
    Window test_window = XCreateSimpleWindow(test_display, test_root, 
                                           100, 100, 400, 300, 0,
                                           BlackPixel(test_display, test_screen),
                                           WhitePixel(test_display, test_screen));
    
    // Test window map callback
    wm_on_window_map(&test_wm, test_window);
    assert(test_wm.panel.num_tasks == 1);
    
    // Test window title change
    wm_on_window_title_change(&test_wm, test_window);
    
    // Test focus change
    wm_on_focus_change(&test_wm, None, test_window);
    assert(test_wm.panel.tasks[0].active == true);
    
    // Test window unmap
    wm_on_window_unmap(&test_wm, test_window);
    assert(test_wm.panel.num_tasks == 0);
    
    // Clean up
    XDestroyWindow(test_display, test_window);
    
    printf("✓ Window callback tests passed\n");
}

/**
 * Test auto-hide functionality
 */
static void test_autohide() {
    printf("Testing auto-hide functionality...\n");
    
    // Enable auto-hide
    test_panel.config.auto_hide = true;
    panel_toggle_autohide(&test_panel, true);
    assert(test_panel.config.auto_hide == true);
    
    // Test enter/leave events
    XEvent ev;
    
    // Enter notify
    ev.type = EnterNotify;
    ev.xcrossing.window = test_panel.window;
    ev.xcrossing.mode = NotifyNormal;
    
    panel_handle_event(&test_panel, &ev);
    assert(test_panel.visible == true);
    
    // Leave notify
    ev.type = LeaveNotify;
    ev.xcrossing.window = test_panel.window;
    ev.xcrossing.mode = NotifyNormal;
    
    panel_handle_event(&test_panel, &ev);
    
    // Disable auto-hide
    panel_toggle_autohide(&test_panel, false);
    assert(test_panel.config.auto_hide == false);
    
    printf("✓ Auto-hide tests passed\n");
}

/**
 * Test panel positioning
 */
static void test_panel_positioning() {
    printf("Testing panel positioning...\n");
    
    // Test each position
    PanelPosition positions[] = {
        PANEL_POSITION_TOP,
        PANEL_POSITION_BOTTOM,
        PANEL_POSITION_LEFT,
        PANEL_POSITION_RIGHT
    };
    
    for (int i = 0; i < 4; i++) {
        panel_set_position(&test_panel, positions[i]);
        assert(test_panel.config.position == positions[i]);
        
        // Verify geometry is updated
        panel_update_geometry(&test_panel, test_wm.screen_width, test_wm.screen_height);
        assert(test_panel.width > 0);
        assert(test_panel.height > 0);
    }
    
    printf("✓ Panel positioning tests passed\n");
}

// Main test runner
int main(int argc, char *argv[]) {
    printf("Starting Panel System Test Suite\n");
    printf("================================\n\n");
    
    // Setup test environment
    setup_test_environment();
    
    // Run all tests
    test_panel_init();
    test_panel_config();
    test_task_management();
    test_task_updates();
    test_panel_rendering();
    test_event_handling();
    test_window_callbacks();
    test_autohide();
    test_panel_positioning();
    
    printf("\n================================\n");
    printf("All tests passed successfully! ✓\n");
    
    // Cleanup
    teardown_test_environment();
    
    return 0;
}
