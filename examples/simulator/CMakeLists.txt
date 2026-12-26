# The complete example on a computer:
#   cmake -S examples/simulator -B build/simulator [-DLVGL_DIR=/path/to/lvgl] && cmake --build build/simulator
# Without LVGL_DIR, LVGL is downloaded (-DLVGL_TAG=release/v8.3 for v8). With SDL2 installed there is a window.
cmake_minimum_required(VERSION 3.14)
project(appdimens_lvgl_simulator C)

set(LVGL_DIR "" CACHE PATH "LVGL v8.3+ or v9 sources; empty = download")
set(LVGL_TAG "release/v9.2" CACHE STRING "LVGL branch or tag to download")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(NOT LVGL_DIR)
  include(FetchContent)
  FetchContent_Declare(lvgl_src GIT_REPOSITORY https://github.com/lvgl/lvgl.git GIT_TAG ${LVGL_TAG} GIT_SHALLOW TRUE
    SOURCE_SUBDIR do-not-use)   # only the sources: this file builds them
  FetchContent_MakeAvailable(lvgl_src)
  set(LVGL_DIR ${lvgl_src_SOURCE_DIR})
endif()

file(GLOB_RECURSE LVGL_SOURCES ${LVGL_DIR}/src/*.c)
add_library(lvgl STATIC ${LVGL_SOURCES})
target_include_directories(lvgl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${LVGL_DIR} ${LVGL_DIR}/src)
target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)
if(NOT MSVC)
  target_compile_options(lvgl PRIVATE -w)
  target_link_libraries(lvgl PUBLIC m)
endif()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. appdimens-lvgl)
add_executable(appdimens-lvgl-showcase main.c ../showcase/showcase.c)
target_link_libraries(appdimens-lvgl-showcase appdimens::lvgl)
if(NOT MSVC)
  target_compile_options(appdimens-lvgl-showcase PRIVATE -Wall -Wextra)
endif()
find_package(SDL2 QUIET)
if(TARGET SDL2::SDL2)
  target_compile_definitions(appdimens-lvgl-showcase PRIVATE USE_SDL)
  target_link_libraries(appdimens-lvgl-showcase SDL2::SDL2)
else()
  message(STATUS "SDL2 not found: only --check will work")
endif()

enable_testing()
add_test(NAME showcase COMMAND appdimens-lvgl-showcase --check)
