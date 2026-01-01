#!/bin/bash

# Test script for tiling functionality
export DISPLAY=:100

echo "Testing tiling layouts..."

# Wait a moment for windows to be ready
sleep 2

# Test grid layout (Ctrl+G)
echo "Setting grid layout (Ctrl+G)..."
xdotool key ctrl+g
sleep 1

# Test master-stack layout (Ctrl+M)
echo "Setting master-stack layout (Ctrl+M)..."
xdotool key ctrl+m
sleep 1

# Test vertical split layout (Ctrl+V)
echo "Setting vertical split layout (Ctrl+V)..."
xdotool key ctrl+v
sleep 1

# Test horizontal split layout (Ctrl+H)
echo "Setting horizontal split layout (Ctrl+H)..."
xdotool key ctrl+h
sleep 1

# Test floating layout (Ctrl+F)
echo "Setting floating layout (Ctrl+F)..."
xdotool key ctrl+f
sleep 1

# Test window snapping (Alt+Arrow keys)
echo "Testing window snapping..."
xdotool key alt+Left
sleep 1
xdotool key alt+Right
sleep 1
xdotool key alt+Up
sleep 1
xdotool key alt+Down
sleep 1

echo "Tiling test complete!"
