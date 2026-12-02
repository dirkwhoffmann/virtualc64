target_include_directories(rvlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(rvlib PRIVATE
        AnyImage.cpp
        BinaryImage.cpp
        DiskImage.cpp
        FloppyDiskImage.cpp
        HardDiskImage.cpp
        ImageError.cpp)

add_subdirectory(ADF)
add_subdirectory(D64)
add_subdirectory(DMS)
add_subdirectory(EADF)
add_subdirectory(Encoders)
add_subdirectory(EXE)
add_subdirectory(HDF)
add_subdirectory(IMG)
add_subdirectory(ST)
add_subdirectory(Capsule)
