set(MODEL_BASE_URL
    "https://huggingface.co/Lambda-ck/Hand_Detection_and_Classification_model/resolve/main/model")
set(MODEL_DIR "${CMAKE_CURRENT_LIST_DIR}/../model")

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