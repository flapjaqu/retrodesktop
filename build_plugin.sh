#!/bin/bash

# Build script for the example plugin
echo "Building example plugin..."

# Compile the plugin as a shared library
gcc -shared -fPIC -o example_plugin.so example_plugin.c \
    -I./include \
    -ldl

echo "Plugin built: example_plugin.so"

# Create plugins directory if it doesn't exist
mkdir -p plugins

# Move the plugin to the plugins directory
mv example_plugin.so plugins/

echo "Plugin moved to plugins/ directory"
echo "To test the plugin system:"
echo "1. Run the window manager: ./build/src/retrowave_wm"
echo "2. Check the plugin log: cat plugins/plugin.log"
