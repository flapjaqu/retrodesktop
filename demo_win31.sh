#!/bin/bash
# Demo script for Win3.1 Style Window Manager
# This script launches the WM in a nested X session using Xephyr

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
WM_BINARY="$SCRIPT_DIR/win31_wm"

# Check if WM binary exists
if [ ! -f "$WM_BINARY" ]; then
    echo "Win3.1 WM not found. Building..."
    "$SCRIPT_DIR/build_win31.sh"
fi

# Check for Xephyr
if ! command -v Xephyr &> /dev/null; then
    echo "Xephyr not found. Please install it:"
    echo "  Ubuntu/Debian: sudo apt install xserver-xephyr"
    echo "  Fedora: sudo dnf install xorg-x11-server-Xephyr"
    echo "  Arch: sudo pacman -S xorg-server-xephyr"
    exit 1
fi

# Find an available display
DISPLAY_NUM=1
while [ -e "/tmp/.X${DISPLAY_NUM}-lock" ]; do
    DISPLAY_NUM=$((DISPLAY_NUM + 1))
done

echo "========================================"
echo "  Win3.1 Style Window Manager Demo"
echo "========================================"
echo
echo "Starting Xephyr on display :${DISPLAY_NUM}..."
echo

# Start Xephyr
Xephyr :${DISPLAY_NUM} -screen 1280x800 -title "Win3.1 WM Demo" &
XEPHYR_PID=$!

# Wait for Xephyr to start
sleep 1

# Check if Xephyr is running
if ! kill -0 $XEPHYR_PID 2>/dev/null; then
    echo "Failed to start Xephyr"
    exit 1
fi

echo "Xephyr started (PID: $XEPHYR_PID)"
echo

# Set display for nested session
export DISPLAY=:${DISPLAY_NUM}

# Start the window manager
echo "Starting Win3.1 Window Manager..."
"$WM_BINARY" &
WM_PID=$!

sleep 1

# Launch some demo windows
echo "Launching demo applications..."

# Terminal
xterm -geometry 80x24+50+50 -title "Command Prompt" &
sleep 0.5

# Clock
xclock -geometry 150x150+400+50 &
sleep 0.5

# Calculator (if available)
if command -v xcalc &> /dev/null; then
    xcalc -geometry 200x250+600+50 &
    sleep 0.5
fi

# Another terminal
xterm -geometry 80x24+100+300 -title "Terminal 2" &
sleep 0.5

# Xeyes (fun retro app)
if command -v xeyes &> /dev/null; then
    xeyes -geometry 150x100+800+300 &
fi

echo
echo "========================================"
echo "  Demo Running!"
echo "========================================"
echo
echo "Keyboard Shortcuts:"
echo "  Alt+Tab          - Window cycler"
echo "  F1-F8            - Switch workspace"
echo "  Ctrl+Alt+Arrow   - Switch workspace"
echo "  Super+Arrow      - Snap window to edge/corner"
echo "  Ctrl+D           - Show desktop"
echo "  Ctrl+Return      - Launch terminal"
echo "  Ctrl+Alt+Escape  - Quit WM"
echo
echo "Mouse Actions:"
echo "  Double-click titlebar - Cycle: Original -> Custom -> Maximized"
echo "  Drag to screen edge   - Snap preview appears"
echo "  Drag titlebar         - Move window"
echo "  Drag edges/corners    - Resize window"
echo
echo "Press Ctrl+C here to stop the demo..."
echo

# Wait for user to stop
trap "echo 'Stopping demo...'; kill $WM_PID 2>/dev/null; kill $XEPHYR_PID 2>/dev/null; exit 0" INT TERM

wait $XEPHYR_PID 2>/dev/null || true

echo "Demo ended."
