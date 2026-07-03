cmake_minimum_required(VERSION 3.16)
project(ZoomPlusReborn VERSION 2.0.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_definitions(UNICODE _UNICODE
  WINVER=0x0A00 _WIN32_WINNT=0x0A00
  WIN32_LEAN_AND_MEAN NOMINMAX)

add_compile_options(-municode -Wall -Wextra -Wno-unknown-pragmas -Wno-missing-field-initializers)
add_link_options(-municode -mwindows)

set(SOURCES
  src/main.cpp
  src/Settings.cpp
  src/Capture.cpp
  src/ColorFormat.cpp
  src/Clipboard.cpp
  src/ImageIO.cpp
  src/Theme.cpp
  src/MagnifierWindow.cpp
  src/MagnifierChrome.cpp
  src/MagnifierRender.cpp
  src/OptionsDialog.cpp
  src/AboutDialog.cpp
  src/ZoomPlus.rc)

add_executable(ZoomPlus WIN32 ${SOURCES})

# windres needs the include dir to resolve resource.h.
target_include_directories(ZoomPlus PRIVATE src)
set_source_files_properties(src/ZoomPlus.rc PROPERTIES
  COMPILE_FLAGS "-I ${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(ZoomPlus PRIVATE
  gdi32 gdiplus user32 kernel32 comctl32 comdlg32
  shell32 shlwapi advapi32 dwmapi uxtheme ole32 windowscodecs msimg32)

# Optimise release builds and drop the console.
# Optimise release builds for size and speed (LTO + dead-code stripping).
target_compile_options(ZoomPlus PRIVATE
  $<$<CONFIG:Release>:-O2;-flto;-ffunction-sections;-fdata-sections>)
target_link_options(ZoomPlus PRIVATE
  $<$<CONFIG:Release>:-flto;-Wl,--gc-sections>)
