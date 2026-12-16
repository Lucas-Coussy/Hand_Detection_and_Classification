cmake_minimum_required(VERSION 3.16)
project(hand_detection_and_classification VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(HD_BUILD_APPS   "Build the main/collector executables (need highgui + a camera)" ON)

include(GNUInstallDirs)

# OpenCV is found through OpenCV_DIR or CMAKE_PREFIX_PATH (e.g. /opt/opencv).
# The library itself only needs core, imgproc and dnn.
set(_hd_cv_components core imgproc dnn)
if(HD_BUILD_APPS)
  list(APPEND _hd_cv_components imgcodecs videoio highgui)
endif()
find_package(OpenCV REQUIRED COMPONENTS ${_hd_cv_components})

# ---- library (C++ API) ---------------------------------------------------------
add_library(hand_detection STATIC
    src/lib/hand_keypoint_detection.cpp
    src/lib/hand_sign_classification.cpp
    src/api/api_classifier.cpp)
add_library(hand_detection::hand_detection ALIAS hand_detection)   # for FetchContent / add_subdirectory
set_target_properties(hand_detection PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(hand_detection PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/lib>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/api>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(hand_detection PRIVATE opencv_core opencv_imgproc opencv_dnn)

# ---- applications (unchanged behaviour: they read the webcam themselves) ----------
if(HD_BUILD_APPS)
  include(cmake/download_model.cmake)

  foreach(app main collector)
    add_executable(${app} src/${app}.cpp)
    target_include_directories(${app} PRIVATE src ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(${app} PRIVATE hand_detection ${OpenCV_LIBS})
    target_link_options(${app} PRIVATE -Wl,--gc-sections)
  endforeach()
endif()

# ---- install -----------------------------------------------------------------
install(FILES src/lib/hand_keypoint_detection.h
              src/lib/hand_sign_classification.h
              src/api/api_classifier.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES cmake/download_model.cmake DESTINATION ${CMAKE_INSTALL_DATADIR}/hand_detection)

install(TARGETS hand_detection ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
