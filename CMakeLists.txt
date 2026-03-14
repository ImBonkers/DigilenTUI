cmake_minimum_required(VERSION 3.20)
project(DiligentTUI VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- FTXUI via FetchContent ---
include(FetchContent)
FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
    GIT_TAG        v6.1.9
)
FetchContent_GetProperties(ftxui)
if(NOT ftxui_POPULATED)
    FetchContent_Populate(ftxui)
    set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    add_subdirectory(${ftxui_SOURCE_DIR} ${ftxui_BINARY_DIR})
endif()

# --- libdwf (WaveForms SDK) ---
find_library(DWF_LIBRARY dwf)
find_path(DWF_INCLUDE_DIR dwf.h
    PATHS /usr/local/include/digilent/waveforms /usr/include/digilent/waveforms
)

option(DWF_MOCK "Build with mock DWF backend (no hardware required)" OFF)
if(NOT DWF_LIBRARY OR NOT DWF_INCLUDE_DIR)
    message(WARNING "libdwf not found — building with mock DWF backend")
    set(DWF_MOCK ON CACHE BOOL "" FORCE)
endif()

# --- Sources ---
set(SOURCES
    src/main.cpp
    src/app.cpp
    src/device/device.cpp
    src/instruments/oscilloscope.cpp
    src/instruments/wavegen.cpp
    src/instruments/logic.cpp
    src/instruments/pattern.cpp
    src/instruments/supplies.cpp
    src/instruments/dmm.cpp
    src/instruments/static_io.cpp
    src/ui/dashboard.cpp
    src/ui/scope_view.cpp
    src/ui/wavegen_view.cpp
    src/ui/logic_view.cpp
    src/ui/pattern_view.cpp
    src/ui/supplies_view.cpp
    src/ui/dmm_view.cpp
    src/ui/static_io_view.cpp
)

add_executable(diligent_tui ${SOURCES})

target_include_directories(diligent_tui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(diligent_tui PRIVATE
    ftxui::screen
    ftxui::dom
    ftxui::component
)

if(DWF_MOCK)
    target_compile_definitions(diligent_tui PRIVATE DWF_MOCK=1)
    target_include_directories(diligent_tui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/device/mock)
else()
    target_include_directories(diligent_tui PRIVATE ${DWF_INCLUDE_DIR})
    target_link_libraries(diligent_tui PRIVATE ${DWF_LIBRARY})
endif()

target_link_libraries(diligent_tui PRIVATE pthread)
