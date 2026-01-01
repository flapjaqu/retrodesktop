# Add the main executable
add_executable(retrowave_wm
    main.c
    core/wm.c
    core/decorations.c
    core/resize.c
    core/workspace.c
    core/panel.c
    core/panel_manager.c
    core/window_events.c
    core/window_callbacks.c
    core/launcher.c
    core/launcher_manager.c
    launcher/launcher.c
    launcher/desktop.c
    core/menu.c
    core/theme.c
    core/transitions.c
    core/animations.c
    core/effects.c
    core/tray.c
    core/tiling.c
    core/dialogs.c
    core/switcher.c
    core/window_stack.c
    core/plugin.c
    panel/panel_core.c
    panel/panel_config.c
    panel/panel_tasks.c
    panel/panel_utils.c
)

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB2 REQUIRED glib-2.0)
pkg_check_modules(GIO REQUIRED gio-2.0)

# Link libraries
target_link_libraries(retrowave_wm
    ${X11_LIBRARIES}
    ${X11_Xrender_LIB}
    ${CAIRO_LIBRARIES}
    ${PANGO_LIBRARIES}
    ${PANGO_CAIRO_LIBRARIES}
    ${GL_LIBRARIES}
    ${GLU_LIBRARIES}
    ${X11_Xi_LIB}
    rt
    ${CURL_LIBRARIES}
    ${CONFIG_LIBRARIES}
    ${GLIB2_LIBRARIES}
    ${GIO_LIBRARIES}
    m  # math library
)

# Include directories
target_include_directories(retrowave_wm PRIVATE
    ${GLIB2_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
)
