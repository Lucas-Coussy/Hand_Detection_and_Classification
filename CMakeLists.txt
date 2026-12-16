cmake_minimum_required(VERSION 3.16)
project(hand_detection_and_classification VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(HD_BUILD_APPS   "Build the main/collector executables (need highgui + a camera)" ON)
option(HD_BUNDLE_DEPS  "Install ONE self-contained libhand_detection.a (OpenCV merged in) + OpenCV headers" OFF)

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

  install(CODE "
    set(_dest \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}\")
    file(MAKE_DIRECTORY \"\${_dest}\")
    set(_mri \"\${_dest}/hand_detection.mri\")
    file(WRITE \"\${_mri}\" \"CREATE \${_dest}/libhand_detection.a\\nADDLIB $<TARGET_FILE:hand_detection>\\n\")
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
