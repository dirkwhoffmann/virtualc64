target_include_directories(VCCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(VCCore PRIVATE

Monitor.cpp
MonitorBase.cpp
ShaderSettings.cpp

)
