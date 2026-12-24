cmake_minimum_required(VERSION 3.20 FATAL_ERROR)

project(
  utlib
  VERSION 0.1
  DESCRIPTION "A lightweight C++ utility library"
  HOMEPAGE_URL "https://www.dirkwhoffmann.de"
  LANGUAGES CXX C)

# Set the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS False)

# Default to a Debug build, so the unit tests run with assertions enabled
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# This file is the same in all copies of utlib. The coverage support and the unit
# tests only exist in the utlib repository itself, so they are used if present.

# Optional code coverage instrumentation (see cmake/Coverage.cmake)
if(PROJECT_IS_TOP_LEVEL AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Coverage.cmake")
  include(cmake/Coverage.cmake)
endif()

add_library(utlib)

target_include_directories(utlib PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty)

target_compile_features(utlib PUBLIC cxx_std_20)

file(GLOB_RECURSE UTL_SRC
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/*.c")

target_sources(utlib PRIVATE ${UTL_SRC})

# zlib backs the gzip/gunzip codecs in Compressible. Deliberately optional
# rather than REQUIRED: the library is fine without it -- those two codecs
# throw and the rest (lz4, rle2) are unaffected -- and the Windows CI leg has
# no zlib to find. USE_ZLIB is PUBLIC so it reaches the tests, which select
# between a round-trip check and a throws-check on it.
find_package(ZLIB)

if(ZLIB_FOUND)
  target_link_libraries(utlib PUBLIC ZLIB::ZLIB)
  target_compile_definitions(utlib PUBLIC USE_ZLIB=1)
  message(STATUS "utlib: zlib found, gzip/gunzip enabled")
else()
  message(STATUS "utlib: zlib not found, gzip/gunzip will throw")
endif()

if(COMMAND utlib_enable_coverage)
  utlib_enable_coverage(utlib)
endif()

# Only build the tests when utlib is the top-level project, so that adding this
# repository to a consumer (e.g. via add_subdirectory) does not drag them in.
if(PROJECT_IS_TOP_LEVEL AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/unittests/CMakeLists.txt")
  enable_testing()
  add_subdirectory(unittests)
endif()
