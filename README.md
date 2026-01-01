ls
# RetroFusion DE - A Custom Desktop Environment

A lightweight, retro-futuristic desktop environment built with C99 and minimal dependencies.

## Core Components
- **Window Manager**: Custom-built WM with compositing support
- **Display Manager**: Lightweight login manager
- **Panel**: System information and application launcher
- **Compositor**: For 3D effects and transparency
- **Themes**: Customizable retro-futuristic themes

## Dependencies
- X11/Xlib
- OpenGL (for compositing)
- cURL (for weather data)
- libconfig (for configuration)
- Cairo/Pango (for rendering)

## Building
```bash
mkdir build && cd build
cmake ..
make
```
