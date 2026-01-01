#!/bin/bash

echo "=== RetroDesktop Demo ==="
echo "Starting comprehensive demo of window manager features..."

# Set display
export DISPLAY=:100

# Wait a moment for display to be ready
sleep 2

echo "1. Launching terminal with animation..."
xterm -geometry 80x24+50+50 -title "Terminal 1" &
sleep 1

echo "2. Launching clock application..."
xclock -geometry 200x200+400+100 &
sleep 1

echo "3. Launching calculator..."
xcalc -geometry 300x200+200+300 &
sleep 1

echo "4. Launching second terminal..."
xterm -geometry 80x24+600+50 -title "Terminal 2" &
sleep 1

echo "5. Launching text editor..."
xedit -geometry 400x300+100+400 &
sleep 2

echo "6. Demonstrating window cycling..."
# Send Tab key to cycle through windows
xdotool key Tab
sleep 1
xdotool key Tab
sleep 1
xdotool key Tab
sleep 1

echo "7. Switching to workspace 2..."
xdotool key F2
sleep 1

echo "8. Launching application on workspace 2..."
xterm -geometry 80x24+100+100 -title "Workspace 2 Terminal" &
sleep 1

echo "9. Switching back to workspace 1..."
xdotool key F1
sleep 1

echo "10. Launching application launcher..."
xdotool key ctrl+space
sleep 1

echo "11. Closing application launcher..."
xdotool key Escape
sleep 1

echo "12. Demonstrating desktop toggle..."
xdotool key ctrl+d
sleep 1
xdotool key ctrl+d

echo "=== Demo Complete ==="
echo "RetroDesktop features demonstrated:"
echo "- Window animations (open/close)"
echo "- Multi-workspace support"
echo "- Window cycling and focus management"
echo "- Application launcher"
echo "- Desktop toggle"
echo "- Theme-based decorations"
echo ""
echo "Window manager is still running. Press Ctrl+C in the terminal to stop."
