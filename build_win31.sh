#!/bin/bash
# Build script for Win3.1 Style Window Manager

set -e

echo "========================================"
echo "  Building Win3.1 Style Window Manager"
echo "========================================"
echo

# Check for required packages
check_package() {
    if ! pkg-config --exists "$1" 2>/dev/null; then
        echo "Warning: $1 not found. You may need to install it."
        return 1
    fi
    return 0
}

echo "Checking dependencies..."
check_package x11 || echo "  Install: libx11-dev"
check_package xrandr || echo "  Install: libxrandr-dev"

# Navigate to source directory
cd "$(dirname "$0")/src/core"

echo
echo "Compiling Win3.1 WM..."

# Compile all source files
gcc -Wall -Wextra -O2 -g \
    -I../../include \
    win31_wm.c \
    win31_theme.c \
    win31_themes.c \
    win31_decorations.c \
    win31_config.c \
    win31_dialogs.c \
    win31_plugin.c \
    fluent_animations.c \
    snap.c \
    mate_workspace.c \
    window_cycler.c \
    app_switcher.c \
    desktop_icons.c \
    context_menu.c \
    multi_monitor.c \
    -o ../../win31_wm \
    -lX11 -lXrandr -lm -ldl

echo
echo "Build successful!"
echo "Executable: win31_wm"
echo
echo "To run (in a nested X session or Xephyr):"
echo "  Xephyr :1 -screen 1280x720 &"
echo "  DISPLAY=:1 ./win31_wm"
echo
echo "Or to test with existing windows:"
echo "  DISPLAY=:1 xterm &"
echo "  DISPLAY=:1 xclock &"
