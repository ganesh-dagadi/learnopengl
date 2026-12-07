cmake_minimum_required(VERSION 3.16)
project(ganeshLearnGL LANGUAGES C CXX)

# This is to select the language

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# finds the pkg-config util
find_package(PkgConfig REQUIRED)

#adds our executable (main build target)
add_executable(ganeshLearnGL src/main.cpp
               src/xdg-shell-protocol.c
               src/renderer.cpp
               src/util.cpp
               )

#checks the module and IMPORTED_TARGET creates PkgConfig::WAYLAND. WAYLAND is prefix I chose
pkg_check_modules(WAYLAND wayland-client REQUIRED IMPORTED_TARGET)
pkg_check_modules(WAYLAND_EGL wayland-egl REQUIRED IMPORTED_TARGET)
pkg_check_modules(EGL egl REQUIRED IMPORTED_TARGET)
pkg_check_modules(GLES glesv2 REQUIRED IMPORTED_TARGET)
pkg_check_modules(XKBCOMMON xkbcommon REQUIRED IMPORTED_TARGET)

# link wayland to ganeshLearngl
target_link_libraries(ganeshLearnGL
                      PkgConfig::WAYLAND
                      PkgConfig::WAYLAND_EGL
                      PkgConfig::EGL
                      PkgConfig::GLES
                      PkgConfig::XKBCOMMON
                      )
target_include_directories(ganeshLearnGL PRIVATE include)
