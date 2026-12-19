cmake_minimum_required(VERSION 3.20)
add_library(rilib)

# Include paths
target_include_directories(rilib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Compiler options
target_compile_options(rilib PRIVATE

    # MSVC
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<CXX_COMPILER_ID:MSVC>:/WX>
    $<$<CXX_COMPILER_ID:MSVC>:/wd4100>

    # GCC
    $<$<CXX_COMPILER_ID:GNU>:-Wall>
    $<$<CXX_COMPILER_ID:GNU>:-Werror>
    $<$<CXX_COMPILER_ID:GNU>:-Wno-unused-parameter>

    # Clang / AppleClang
    $<$<CXX_COMPILER_ID:Clang>:-Wall>
    $<$<CXX_COMPILER_ID:Clang>:-Werror>
    $<$<CXX_COMPILER_ID:Clang>:-Wno-unused-parameter>
    $<$<CXX_COMPILER_ID:AppleClang>:-Wall>
    $<$<CXX_COMPILER_ID:AppleClang>:-Werror>
    $<$<CXX_COMPILER_ID:AppleClang>:-Wno-unused-parameter>
)

# Source files
target_sources(rilib PRIVATE GamepadManager.cpp)

# Libraries
target_link_libraries(rilib PRIVATE SDL3::SDL3)
