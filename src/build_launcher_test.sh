#!/bin/bash

# Build script for Launcher Test
# This script compiles the launcher test as a standalone application

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}Building RetroFusion Launcher Test${NC}"
echo "=================================="

# Check if we're in the right directory
if [ ! -f "launcher/launcher.c" ]; then
    echo -e "${RED}Error: launcher/launcher.c not found. Please run from src directory.${NC}"
    exit 1
fi

# Create build directory
mkdir -p build/tests

# Compiler settings
CC=${CC:-gcc}
CFLAGS="-Wall -Wextra -std=c99 -g -O2 -Iinclude"
LDFLAGS="-lX11 -lXft -lXext -lm"

# Source files
LAUNCHER_SOURCES="launcher/launcher.c launcher/desktop.c"
TEST_SOURCE="tests/launcher_test.c"

# Compile
echo -e "${YELLOW}Compiling launcher sources...${NC}"
$CC $CFLAGS -c $LAUNCHER_SOURCES
mv *.o build/tests/

echo -e "${YELLOW}Compiling test...${NC}"
$CC $CFLAGS -c $TEST_SOURCE -o build/tests/launcher_test.o

echo -e "${YELLOW}Linking test application...${NC}"
$CC -o build/tests/launcher_test build/tests/*.o $LDFLAGS

echo -e "${GREEN}Build complete!${NC}"
echo ""
echo "To run the test:"
echo "  ./build/tests/launcher_test"
echo ""
echo "Make sure you have an X server running."
