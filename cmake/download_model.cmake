# Downloads the ONNX models. Usable in two ways:
#
#   * included by the main CMakeLists.txt (configure time);
#   * standalone, e.g. from an application on first launch:
#       cmake -DMODEL_DIR=/path/to/models -P download_model.cmake
#
# MODEL_DIR: output directory (variable, or environment variable, default:
# <repo>/model). Files already present are not downloaded again.
# HF_TOKEN (environment) is sent as a bearer token if set.

if(NOT DEFINED MODEL_DIR)
  if(DEFINED ENV{MODEL_DIR} AND NOT "$ENV{MODEL_DIR}" STREQUAL "")
    set(MODEL_DIR "$ENV{MODEL_DIR}")
  else()
    set(MODEL_DIR "${CMAKE_CURRENT_LIST_DIR}/../model")
  endif()
endif()
get_filename_component(MODEL_DIR "${MODEL_DIR}" ABSOLUTE)

set(MODEL_BASE_URL
    "https://huggingface.co/Lambda-ck/Hand_Detection_and_Classification_model/resolve/main/model")

set(MODEL_FILES
    hand_detector.onnx
    hand_detector.data
    hand_landmark_detector.onnx
    hand_landmark_detector.data)

set(_headers "")
if(DEFINED ENV{HF_TOKEN})
  set(_headers HTTPHEADER "Authorization: Bearer $ENV{HF_TOKEN}")
endif()

file(MAKE_DIRECTORY "${MODEL_DIR}")

foreach(f IN LISTS MODEL_FILES)
  set(dest "${MODEL_DIR}/${f}")
  if(EXISTS "${dest}")
    message(STATUS "Model file ${f} already present, skipping")
  else()
    message(STATUS "Downloading ${f} ...")
    file(DOWNLOAD "${MODEL_BASE_URL}/${f}" "${dest}.part"
         SHOW_PROGRESS STATUS st ${_headers})
    list(GET st 0 code)
    if(NOT code EQUAL 0)
      file(REMOVE "${dest}.part")
      message(FATAL_ERROR "Download of ${f} failed: ${st}")
    endif()
    file(RENAME "${dest}.part" "${dest}")
  endif()
endforeach()
