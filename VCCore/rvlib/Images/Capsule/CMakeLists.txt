target_include_directories(rvlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(rvlib PRIVATE CapsuleFile.cpp Manifest.cpp SnapshotPool.cpp)
