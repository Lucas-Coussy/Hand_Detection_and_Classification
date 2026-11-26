cmake_minimum_required(VERSION 3.16)
project(myproject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# find_package(OpenCV REQUIRED)

find_package(OpenCV 5.0.0 EXACT REQUIRED PATHS /opt/opencv NO_DEFAULT_PATH)

include(cmake/download_model.cmake)

add_executable(main src/main.cpp
                    src/lib/hand_keypoint_detection.cpp
                    src/lib/hand_sign_classification.cpp)

target_include_directories(main PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(main PRIVATE ${OpenCV_LIBS})

target_link_options(main PRIVATE -Wl,--gc-sections)

add_executable(collector    src/collector.cpp 
                            src/lib/hand_keypoint_detection.cpp 
                            src/lib/hand_sign_classification.cpp)

target_include_directories(collector PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(collector PRIVATE ${OpenCV_LIBS})
target_link_options(collector PRIVATE -Wl,--gc-sections)
