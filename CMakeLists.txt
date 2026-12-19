cmake_minimum_required(VERSION 3.21)
project(myproject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV 5.0.0 EXACT REQUIRED
             PATHS /opt/opencv NO_DEFAULT_PATH)

# dlib via tarball (no git needed)
include(FetchContent)
FetchContent_Declare(dlib
    URL https://github.com/davisking/dlib/archive/refs/tags/v19.24.6.tar.gz)
set(DLIB_NO_GUI_SUPPORT ON CACHE BOOL "" FORCE)
set(DLIB_USE_CUDA OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(dlib)

# Shared code, built once
add_library(handsign_core STATIC
    src/lib/hand_keypoint_detection.cpp
    src/lib/hand_motion.cpp
    src/lib/hand_metric.cpp
    src/lib/hand_sign_classification.cpp
    src/lib/get_data.cpp)
target_include_directories(handsign_core PUBLIC src/lib)
# PUBLIC because get_data.h exposes dlib types
target_link_libraries(handsign_core PUBLIC dlib::dlib ${OpenCV_LIBS})
target_compile_options(handsign_core PRIVATE -ffunction-sections -fdata-sections)

include(cmake/download_model.cmake)

add_executable(main src/main.cpp)
target_link_libraries(main PRIVATE handsign_core)
target_link_options(main PRIVATE -Wl,--gc-sections)

add_executable(collector src/collector.cpp)
target_link_libraries(collector PRIVATE handsign_core)
target_link_options(collector PRIVATE -Wl,--gc-sections)