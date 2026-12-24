target_include_directories(VCCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(VCCore PRIVATE

Configurable.cpp
ConfigurableComponent.cpp
CoreError.cpp
Defaults.cpp
DefaultsTable.cpp
Dumpable.cpp
Emulator.cpp
Host.cpp
Option.cpp
SubComponent.cpp

)
