cmake_minimum_required(VERSION 3.21)
project(hand_detection_and_classification VERSION 1.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(HD_BUILD_APPS   "Build the main/collector executables (need highgui + a camera)" ON)
option(HD_BUNDLE_DEPS  "Install ONE self-contained libhand_detection.a (OpenCV, dlib merged in) + their headers" OFF)

include(GNUInstallDirs)

# OpenCV is found through OpenCV_DIR or CMAKE_PREFIX_PATH (e.g. /opt/opencv).
# The library itself only needs core, imgproc and dnn.
set(_hd_cv_components core imgproc dnn)
if(HD_BUILD_APPS)
  list(APPEND _hd_cv_components imgcodecs videoio highgui)
endif()
find_package(OpenCV REQUIRED COMPONENTS ${_hd_cv_components})

# dlib via tarball (no git needed); get_data.h exposes dlib::matrix
include(FetchContent)
FetchContent_Declare(dlib
    URL https://github.com/davisking/dlib/archive/refs/tags/v19.24.6.tar.gz)
set(DLIB_NO_GUI_SUPPORT ON CACHE BOOL "" FORCE)
set(DLIB_USE_CUDA OFF CACHE BOOL "" FORCE)
# only dlib::matrix is used: don't drag image codecs / sqlite / BLAS into the link line
foreach(_o DLIB_PNG_SUPPORT DLIB_JPEG_SUPPORT DLIB_GIF_SUPPORT DLIB_WEBP_SUPPORT DLIB_JXL_SUPPORT
           DLIB_LINK_WITH_SQLITE3 DLIB_USE_BLAS DLIB_USE_LAPACK DLIB_USE_FFMPEG)
  set(${_o} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_MakeAvailable(dlib)

# ---- library (C++ API) ---------------------------------------------------------
add_library(hand_detection STATIC
    src/lib/hand_keypoint_detection.cpp
    src/lib/hand_sign_classification.cpp
    src/lib/get_data.cpp
    src/api/api_classifier.cpp
    src/api/mlas_stub.cpp)
add_library(hand_detection::hand_detection ALIAS hand_detection)   # for FetchContent / add_subdirectory
set_target_properties(hand_detection PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(hand_detection PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/lib>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/api>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_options(hand_detection PRIVATE -ffunction-sections -fdata-sections)
# PUBLIC dlib: get_data.h (included by hand_sign_classification.h) exposes dlib types
target_link_libraries(hand_detection PUBLIC dlib::dlib PRIVATE opencv_core opencv_imgproc opencv_dnn)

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
              src/lib/get_data.h
              src/api/api_classifier.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES cmake/download_model.cmake DESTINATION ${CMAKE_INSTALL_DATADIR}/hand_detection)

if(NOT HD_BUNDLE_DEPS)
  install(TARGETS hand_detection ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
else()
  # Release mode: one libhand_detection.a that already contains OpenCV core/imgproc/dnn and
  # their 3rdparty static libs, plus the OpenCV headers the public headers need.
  include(cmake/hd_bundle.cmake)
  hd_collect_link_flags(opencv_dnn _hd_deps)
  set(_hd_archives "")
  set(_hd_extra "")
  foreach(d IN LISTS _hd_deps)
    if(d MATCHES "\\.a$")
      list(APPEND _hd_archives "${d}")
    else()
      string(REGEX REPLACE "^.*/lib([^/]+)\\.so$" "-l\\1" d "${d}")
      list(APPEND _hd_extra "${d}")      # system libs that cannot be merged (-ldl, -lz, ...)
    endif()
  endforeach()
  list(APPEND _hd_extra -lstdc++ -lm -lpthread -ldl)
  list(REMOVE_DUPLICATES _hd_extra)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # OpenCV 5.0.0's static dnn references an mlas symbol that is never defined on x86:
    # the link only works if unused sections are dropped (as main/collector do).
    list(APPEND _hd_extra -Wl,--gc-sections)
  endif()
  list(JOIN _hd_extra " " _hd_extra_str)
  list(JOIN _hd_archives " " _hd_archives_str)

  foreach(inc IN LISTS OpenCV_INCLUDE_DIRS)
    install(DIRECTORY "${inc}/" DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  endforeach()
  # dlib headers (get_data.h exposes dlib::matrix); dlib's own static lib is merged below
  install(DIRECTORY "${dlib_SOURCE_DIR}/dlib" DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
          FILES_MATCHING PATTERN "*.h")

  install(CODE "
    set(_dest \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}\")
    file(MAKE_DIRECTORY \"\${_dest}\")
    set(_mri \"\${_dest}/hand_detection.mri\")
    file(WRITE \"\${_mri}\" \"CREATE \${_dest}/libhand_detection.a\\nADDLIB $<TARGET_FILE:hand_detection>\\nADDLIB $<TARGET_FILE:dlib>\\n\")
    foreach(a ${_hd_archives_str})
      file(APPEND \"\${_mri}\" \"ADDLIB \${a}\\n\")
    endforeach()
    file(APPEND \"\${_mri}\" \"SAVE\\nEND\\n\")
    file(REMOVE \"\${_dest}/libhand_detection.a\")
    execute_process(COMMAND ${CMAKE_AR} -M INPUT_FILE \"\${_mri}\" RESULT_VARIABLE _rc)
    file(REMOVE \"\${_mri}\")
    if(NOT _rc EQUAL 0)
      message(FATAL_ERROR \"merging static libraries failed (\${_rc})\")
    endif()
    file(WRITE \"\${_dest}/hand_detection_ldflags.txt\" \"-L<dir of this lib> -lhand_detection ${_hd_extra_str}\\n\")
    message(STATUS \"Installing: \${_dest}/libhand_detection.a (self-contained)\")
  ")
endif()
