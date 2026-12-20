target_include_directories(VCCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(VCCore PRIVATE

CoreError.cpp
DefaultsTable.cpp
Dumpable.cpp
Emulator.cpp
Host.cpp
Option.cpp
SubComponent.cpp

)
