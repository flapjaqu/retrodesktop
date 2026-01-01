#!/bin/bash

echo "Testing RetroFusion Desktop Environment..."

# Check if we're in an X session
if [ -z "$DISPLAY" ]; then
    echo "No X display detected. Starting with Xvfb for testing..."
    
    # Start Xvfb
    Xvfb :99 -screen 3 1024x768x24 &
    XVFB_PID=$!
    export DISPLAY=:99
    
    # Give Xvfb time to start
    sleep 2
    
    echo "Testing with virtual display..."
    timeout 5 ./build/src/retrowave_wm || echo "Test completed"
    
    # Cleanup
    kill $XVFB_PID 2>/dev/null
else
    echo "Testing with existing X display: $DISPLAY"
    echo "Note: This will attempt to start a window manager on your current display"
    echo "Press Ctrl+C to stop the window manager"
    echo "If you get BadAccess errors, another window manager may be running"
    echo "Use Xvfb mode for safe testing: unset DISPLAY && ./test_wm.sh"
    echo ""
    echo "Starting in 3 seconds... (Ctrl+C to cancel)"
    sleep 3
    
    # Try to run with error handling
    if ! ./build/src/retrowave_wm; then
        echo "Window manager exited with error code $?"
        echo "This is normal if another window manager is running"
        echo "Try running: unset DISPLAY && ./test_wm.sh"
    fi
fi

echo "Test completed."
