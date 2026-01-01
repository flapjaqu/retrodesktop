/**
 * Panel Integration Test
 * 
 * Tests the integration between the panel system and the window manager.
 * This test verifies that window operations are properly reflected in the panel.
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

// Test configuration
#define TEST_WINDOWS 5
#define TEST_TITLE_PREFIX "Test Window"

// Global test state
static Display *test_display = NULL;
static Window test_root = 0;
static int test_screen = 0;
static WindowManager test_wm;
static Window test_windows[TEST_WINDOWS];
static const char *test_titles[TEST_WINDOWS] = {
    "Terminal",
    "File Manager",
    "Text Editor",
    "Web Browser",
    "Music Player"
};

// Forward declarations
static void setup_test_environment(void);
static void teardown_test_environment(void);
static void test_window_operations(void);
static void test_focus_changes(void);
static void test_title_changes(void);
static void test_minimize_restore(void);
static void test_window_close(void);
static void verify_panel_state(const char *test_name);

// Test functions

/**
 * Main test runner
 */
int main(int argc, char *argv[]) {
    printf("Panel Integration Test Suite\n");
    printf("============================\n\n");
    
    // Initialize test environment
    setup_test_environment();
    
    // Run integration tests
    test_window_operations();
    test_focus_changes();
    test_title_changes();
    test_minimize_restore();
    test_window_close();
    
    // Cleanup
    teardown_test_environment();
    
    printf("\n============================\n");
    printf("All integration tests passed! ✓\n");
    
    return 0;
}

/**
 * Setup test environment
 */
static void setup_test_environment(void) {
    printf("Setting up test environment...\n");
    
    // Initialize X11 display
    test_display = XOpenDisplay(NULL);
    if (!test_display) {
        fprintf(stderr, "Failed to open X display\n");
        exit(1);
    }
    
    test_screen = DefaultScreen(test_display);
    test_root = RootWindow(test_display, test_screen);
    
    // Initialize window manager structure
    memset(&test_wm, 0, sizeof(WindowManager));
    test_wm.display = test_display;
    test_wm.screen = test_screen;
    test_wm.root = test_root;
    test_wm.screen_width = DisplayWidth(test_display, test_screen);
    test_wm.screen_height = DisplayHeight(test_display, test_screen);
    test_wm.panel_visible = true;
    test_wm.panel_auto_hide = false;
    test_wm.focused_window = None;
    
    // Initialize panel
    if (!wm_init_panel(&test_wm)) {
        fprintf(stderr, "Failed to initialize panel\n");
        exit(1);
    }
    
    // Create test windows
    for (int i = 0; i < TEST_WINDOWS; i++) {
        test_windows[i] = XCreateSimpleWindow(test_display, test_root,
                                            100 + i * 50, 100 + i * 50,
                                            400 + i * 20, 300 + i * 20,
                                            2, BlackPixel(test_display, test_screen),
                                            WhitePixel(test_display, test_screen));
        
        XStoreName(test_display, test_windows[i], test_titles[i]);
        XSelectInput(test_display, test_windows[i], 
                    StructureNotifyMask | PropertyChangeMask | FocusChangeMask);
    }
    
    printf("Test environment ready\n\n");
}

/**
 * Teardown test environment
 */
static void teardown_test_environment(void) {
    printf("\nCleaning up test environment...\n");
    
    // Destroy test windows
    for (int i = 0; i < TEST_WINDOWS; i++) {
        if (test_windows[i]) {
            XDestroyWindow(test_display, test_windows[i]);
        }
    }
    
    // Cleanup panel
    wm_cleanup_panel(&test_wm);
    
    // Close display
    XCloseDisplay(test_display);
    
    printf("Cleanup complete\n");
}

/**
 * Test basic window operations
 */
static void test_window_operations(void) {
    printf("Testing window operations...\n");
    
    // Test window mapping
    for (int i = 0; i < TEST_WINDOWS; i++) {
        XMapWindow(test_display, test_windows[i]);
        wm_on_window_map(&test_wm, test_windows[i]);
        XSync(test_display, False);
    }
    
    verify_panel_state("After mapping windows");
    
    // Verify all windows are in panel
    assert(test_wm.panel.num_tasks == TEST_WINDOWS);
    
    // Verify window titles match
    for (int i = 0; i < TEST_WINDOWS; i++) {
        bool found = false;
        for (int j = 0; j < test_wm.panel.num_tasks; j++) {
            if (test_wm.panel.tasks[j].window == test_windows[i]) {
                assert(strcmp(test_wm.panel.tasks[j].title, test_titles[i]) == 0);
                found = true;
                break;
            }
        }
        assert(found);
    }
    
    printf("✓ Window operations test passed\n");
}

/**
 * Test focus changes
 */
static void test_focus_changes(void) {
    printf("Testing focus changes...\n");
    
    // Test focusing each window
    for (int i = 0; i < TEST_WINDOWS; i++) {
        Window old_focus = test_wm.focused_window;
        test_wm.focused_window = test_windows[i];
        wm_on_focus_change(&test_wm, old_focus, test_windows[i]);
        
        // Verify only one window is active
        int active_count = 0;
        for (int j = 0; j < test_wm.panel.num_tasks; j++) {
            if (test_wm.panel.tasks[j].active) {
                active_count++;
                assert(test_wm.panel.tasks[j].window == test_windows[i]);
            }
        }
        assert(active_count == 1);
    }
    
    // Test clearing focus
    Window old_focus = test_wm.focused_window;
    test_wm.focused_window = None;
    wm_on_focus_change(&test_wm, old_focus, None);
    
    // Verify no window is active
    for (int i = 0; i < test_wm.panel.num_tasks; i++) {
        assert(test_wm.panel.tasks[i].active == false);
    }
    
    printf("✓ Focus changes test passed\n");
}

/**
 * Test title changes
 */
static void test_title_changes(void) {
    printf("Testing title changes...\n");
    
    // Change titles of some windows
    const char *new_titles[] = {
        "Modified Terminal",
        "Updated File Manager",
        "Changed Text Editor"
    };
    
    for (int i = 0; i < 3; i++) {
        XStoreName(test_display, test_windows[i], new_titles[i]);
        wm_on_window_title_change(&test_wm, test_windows[i]);
        
        // Verify title was updated
        for (int j = 0; j < test_wm.panel.num_tasks; j++) {
            if (test_wm.panel.tasks[j].window == test_windows[i]) {
                assert(strcmp(test_wm.panel.tasks[j].title, new_titles[i]) == 0);
                break;
            }
        }
    }
    
    printf("✓ Title changes test passed\n");
}

/**
 * Test minimize/restore operations
 */
static void test_minimize_restore(void) {
    printf("Testing minimize/restore operations...\n");
    
    // Minimize some windows
    for (int i = 0; i < 3; i++) {
        wm_on_window_minimize(&test_wm, test_windows[i]);
        
        // Verify window is marked as minimized
        for (int j = 0; j < test_wm.panel.num_tasks; j++) {
            if (test_wm.panel.tasks[j].window == test_windows[i]) {
                assert(test_wm.panel.tasks[j].minimized == true);
                break;
            }
        }
    }
    
    // Restore windows
    for (int i = 0; i < 3; i++) {
        wm_on_window_restore(&test_wm, test_windows[i]);
        
        // Verify window is no longer minimized
        for (int j = 0; j < test_wm.panel.num_tasks; j++) {
            if (test_wm.panel.tasks[j].window == test_windows[i]) {
                assert(test_wm.panel.tasks[j].minimized == false);
                break;
            }
        }
    }
    
    printf("✓ Minimize/restore test passed\n");
}

/**
 * Test window close operations
 */
static void test_window_close(void) {
    printf("Testing window close operations...\n");
    
    // Close some windows
    for (int i = 0; i < 2; i++) {
        wm_on_window_unmap(&test_wm, test_windows[i]);
        
        // Verify window was removed from panel
        bool found = false;
        for (int j = 0; j < test_wm.panel.num_tasks; j++) {
            if (test_wm.panel.tasks[j].window == test_windows[i]) {
                found = true;
                break;
            }
        }
        assert(found == false);
    }
    
    // Verify remaining windows are still present
    assert(test_wm.panel.num_tasks == TEST_WINDOWS - 2);
    
    printf("✓ Window close test passed\n");
}

/**
 * Verify panel state and print status
 */
static void verify_panel_state(const char *test_name) {
    printf("  Panel state after %s:\n", test_name);
    printf("    Tasks: %d\n", test_wm.panel.num_tasks);
    
    int active_count = 0;
    int minimized_count = 0;
    
    for (int i = 0; i < test_wm.panel.num_tasks; i++) {
        if (test_wm.panel.tasks[i].active) active_count++;
        if (test_wm.panel.tasks[i].minimized) minimized_count++;
    }
    
    printf("    Active: %d\n", active_count);
    printf("    Minimized: %d\n", minimized_count);
}
