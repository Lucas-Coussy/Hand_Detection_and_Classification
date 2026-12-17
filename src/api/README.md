# C++ library (libhand_detection)

`libhand_detection.a` is the hand keypoint detector and sign classifier (the code of
`src/lib/` and `src/api/`) as a static C++ library, without camera or window: it takes a
`cv::Mat` and returns hands. `main` and `collector` use it too.

## C++ API

| Header | Content |
|---|---|
| `hand_keypoint_detection.h` | `hand_keypoint_detection(detectorOnnx, landmarkOnnx)`, `process(const cv::Mat&)` -> `std::vector<Hand>` (up to 2 smoothed hands, 21 points, ROI, `score`), `resetTracking()`, `minCutoff` / `beta` |
| `hand_sign_classification.h` | `Hand_metric` (16 normalised distances), `get_hand_metric`, `similarity`, `get_hand_sign(hand, threshold, Data&)` (rows come from `get_data.h`) |
| `get_data.h` | `get_data::readCSV(path)` -> `Data` (labels + `dlib::matrix` samples). Exposes dlib types, so dlib's headers are needed to include it |
| `api_classifier.h` | Same scoring as `get_hand_sign`, on samples kept in memory: `load_csv(path)`, `save_csv(path)`, `add_sample(label, metric)`, `clear()`, `samples()`, `classify(hand, threshold, &score)` |

Model paths (`hand_detector.onnx`, `hand_landmark_detector.onnx`) are given to the constructor.
One object = one thread at a time; independent objects can run in parallel.

## Build

```bash
# library only: no highgui/GTK/Qt, only OpenCV core + imgproc + dnn (dlib is fetched by CMake)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DHD_BUILD_APPS=OFF \
      -DCMAKE_PREFIX_PATH=/opt/opencv        # or -DOpenCV_DIR=...
cmake --build build
cmake --install build --prefix /usr/local     # libhand_detection.a + the 4 headers
```

From another CMake project (FetchContent or add_subdirectory), link `hand_detection::hand_detection`
(include directories are carried by the target).

With Docker: `docker build --target lib -t hand-detection-lib .` (the default target still builds
`main` and `collector`).

## Self-contained release archive

`-DHD_BUNDLE_DEPS=ON` changes what `cmake --install` produces, for people who do not want to build
OpenCV:

```
include/                       the 4 headers + the OpenCV and dlib headers they need (opencv2/..., dlib/...)
lib/libhand_detection.a        one archive: this library + OpenCV core/imgproc/dnn + dlib + their static deps
lib/hand_detection_ldflags.txt the system libraries to add when linking (-lz -ldl -lm ... -Wl,--gc-sections)
```

`-Wl,--gc-sections` is needed on Linux: OpenCV 5.0.0's static `dnn` references an `mlas` symbol that
is never defined on x86, and the link only works if unused sections are dropped.

Typical use from a project that wraps the library in C (e.g. cgo): compile the wrapper with
`-I<release>/include -std=c++17` and link with `-L<release>/lib -lhand_detection` followed by the
flags of `hand_detection_ldflags.txt`.

## Models

```bash
cmake -DMODEL_DIR=/path/to/models -P cmake/download_model.cmake
```

Files already present are skipped (`HF_TOKEN` is used if set). The script is also installed in
`share/hand_detection/`. The `.data` files must stay next to the `.onnx` files.
