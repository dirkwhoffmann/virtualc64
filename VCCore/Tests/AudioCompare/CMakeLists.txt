# Records the audio output of the core. It is only built on request.
add_executable(VC64AudioCompare EXCLUDE_FROM_ALL AudioCompare.cpp)
target_link_libraries(VC64AudioCompare VCCore)

# The tool steps the emulator by hand, which needs access to its internals
if(NOT MSVC)
  target_compile_options(VC64AudioCompare PRIVATE -fno-access-control)
endif()
