#!/bin/bash

# Build script for Panel Demo Application
# This script compiles the panel demo as a standalone application

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}Building RetroFusion Panel Demo${NC}"
echo "=================================="

# Check if we're in the right directory
if [ ! -f "panel/panel_core.c" ]; then
    echo -e "${RED}Error: panel/panel_core.c not found. Please run from src directory.${NC}"
    exit 1
fi

# Create build directory
mkdir -p build/demo

# Compiler settings
CC=${CC:-gcc}
CFLAGS="-Wall -Wextra -std=c99 -g -O2 -Iinclude"
LDFLAGS="-lX11 -lXft -lXext -lm"

# Source files
PANEL_SOURCES="panel/panel_core.c panel/panel_config.c panel/panel_tasks.c panel/panel_utils.c"
DEMO_SOURCE="demo/panel_demo.c"

# Compile
echo -e "${YELLOW}Compiling panel sources...${NC}"
$CC $CFLAGS -c $PANEL_SOURCES
mv *.o build/demo/

echo -e "${YELLOW}Compiling demo...${NC}"
$CC $CFLAGS -c $DEMO_SOURCE -o build/demo/panel_demo.o

echo -e "${YELLOW}Linking demo application...${NC}"
$CC -o build/demo/panel_demo build/demo/*.o $LDFLAGS

echo -e "${GREEN}Build complete!${NC}"
echo ""
echo "To run the demo:"
echo "  ./build/demo/panel_demo"
echo ""
echo "Make sure you have an X server running."
