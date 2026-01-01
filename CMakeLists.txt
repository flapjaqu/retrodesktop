cmake_minimum_required(VERSION 3.10)
project(RetroFusionDE C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(X11 REQUIRED x11 xext xfixes xcomposite xdamage xrender xrandr xinerama)
pkg_check_modules(CAIRO REQUIRED cairo)
pkg_check_modules(PANGO REQUIRED pango)
pkg_check_modules(PANGO_CAIRO REQUIRED pangocairo)
pkg_check_modules(GL REQUIRED gl)
pkg_check_modules(GLU REQUIRED glu)
pkg_check_modules(CURL REQUIRED libcurl)
pkg_check_modules(CONFIG REQUIRED libconfig)

# Include directories
include_directories(
    ${X11_INCLUDE_DIRS}
    ${CAIRO_INCLUDE_DIRS}
    ${PANGO_INCLUDE_DIRS}
    ${GL_INCLUDE_DIRS}
    ${CURL_INCLUDE_DIRS}
    ${CONFIG_INCLUDE_DIRS}
    include
)

# Add subdirectories
add_subdirectory(src)

# Installation
install(TARGETS retrowave_wm DESTINATION bin)
install(FILES assets/retrowave.conf DESTINATION /etc/retrowave)
