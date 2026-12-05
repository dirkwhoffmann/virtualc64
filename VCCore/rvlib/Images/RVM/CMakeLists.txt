target_include_directories(rvlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(rvlib PRIVATE RVMFile.cpp Manifest.cpp SnapshotPool.cpp)
