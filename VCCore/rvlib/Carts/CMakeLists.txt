target_include_directories(rvlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(rvlib PRIVATE CartManager.cpp CartDetector.cpp CartsAtari2600.cpp)
