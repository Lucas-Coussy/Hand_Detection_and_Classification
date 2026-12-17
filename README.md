# Project of Hand Dectection and Classification

This project aim to propose a tool for hand signs detection in real time for hand controled games.
This project is a dependancy of another projet (link to add), that's in charge of using detected signs as input for a game (virtua fighter).

This project contain a Dockerfile that allow to run it inside a Docker image.

<p align="center">
  <img src="docs/visuals/output.gif" alt="HDC_Visuals" width="50%"/>
</p>

# Downloading the models weights

When you build the CMake project inside Docker, the following line includes
`cmake/download_model.cmake`, which downloads the weights for both models from a huggingface repository:

```cmake
include(cmake/download_model.cmake)
```

- **Hand detection model**: locates hands in the image.
- **Hand keypoints model**: predicts the hand landmarks.

The weights are saved to `/model`. The download is skipped if the
files are already present.

# collector.cpp

Collector builds a labeled dataset of hand signs from the webcam. It guides the user through a fixed session and records one CSV line per sample.

## Hand structure

The hand is described by 21 keypoints (MediaPipe hand landmark convention). Each `Hand` stores them in `pts` as 2D pixel coordinates.

| Index | Meaning                                          |
|-------|--------------------------------------------------|
| 0     | Wrist                                            |
| 1-4   | Thumb (CMC, MCP, IP, TIP), tip = 4               |
| 5-8   | Index (MCP, PIP, DIP, TIP), tip = 8              |
| 9-12  | Middle (MCP, PIP, DIP, TIP), root = 9, tip = 12  |
| 13-16 | Ring (MCP, PIP, DIP, TIP), tip = 16              |
| 17-20 | Pinky (MCP, PIP, DIP, TIP), tip = 20             |

## Features

`hand_sign_classification::get_hand_metric` converts the 21 keypoints into 16 distances (`Hand_metric::distance`):

| Index | Distance                                   |
|-------|--------------------------------------------|
| 0-4   | wrist to each fingertip (thumb to pinky)   |
| 5-8   | thumb tip to index, middle, ring, pinky tips |
| 9-11  | index tip to middle, ring, pinky tips      |
| 12-13 | middle tip to ring, pinky tips             |
| 14    | ring tip to pinky tip                      |
| 15    | wrist to middle finger root (normalization value, about the palm size) |

Using distances instead of absolute keypoint positions makes the features invariant to rotation and translation of the hand. Dividing d0-d14 by d15 also makes them invariant to scale (distance to the camera).

> Values are stored **raw, in pixels**, including d15. Normalization must be applied at training and inference time.

## Usage

```
docker run --rm -it   --device /dev/video0:/dev/video0 --group-add video  -e DISPLAY=$DISPLAY   -v /tmp/.X11-unix:/tmp/.X11-unix   -v "$(pwd)/data:/app/data"   --user $(id -u):$(id -g)   hand-sign ./build/collector
```

- Samples are **appended** to the file **data/signs.csv**, so several sessions accumulate.
- `ESC` aborts the session. Samples already written are kept.

## Session flow

Configured at the top of `collector.cpp`:

| Parameter         | Default                        | Role                                      |
|-------------------|--------------------------------|-------------------------------------------|
| `LABELS`          | `fist`, `flat_hand`, `v_sign`  | Signs recorded, in this order             |
| `SHOTS_PER_LABEL` | 3                              | Samples taken for each sign               |
| `PREP_S`          | 4.0 s                          | Countdown before the first shot of a sign |
| `SHOT_DELAY_S`    | 1.0 s                          | Countdown between shots of the same sign  |
| `FLASH_S`         | 0.15 s                         | White border flash when a shot is taken   |

For each frame:

1. Read the frame, mirror it, detect the hand and predict its keypoints.
2. Draw the skeleton and keypoints.
3. When the countdown reaches zero **and exactly one hand is visible**, compute the 16 distances and write one CSV line, then flash the border.
4. If zero or several hands are visible, no shot is taken. The collector waits and displays `waiting for a hand...` or `show ONE hand only`.
5. Display the overlay: current label, shot number, total samples and countdown.

The session ends after the last label, or when `ESC` is pressed. The number of samples written is printed at the end.

## Output format

One line per sample:

```
label,d0,d1,d2,...,d15
```

Example:

```
fist,112.4,98.1,95.7,90.3,88.2,...,104.6
```

# main.cpp

Real-time hand sign recognition from the webcam. For each frame, it detects the hand(s), draws the skeleton, and displays the sign recognized for the first detected hand.

It relies on the dataset built by `collector.cpp` (`data/signs.csv`).

## Usage

```
./main
```

- Requires `data/signs.csv` (see `collector.cpp`) and the ONNX models in `model/`.
- `ESC` quits.

## Pipeline

For each frame:

1. Read the frame from the camera (640x480) and mirror it.
2. Detect hands and predict their 21 keypoints (`hand_keypoint_detection::process`).
3. Draw the skeleton and keypoints. Each hand gets its own line color (yellow for the first, cyan for the second).
4. If at least one hand is detected, classify the **first** hand with `hand_sign_classification::get_hand_sign`. Otherwise display `no sign`.
5. Display the overlay: FPS, number of hands, and the recognized sign.

## Sign classification

`get_hand_sign(hand, threshold)` is a **nearest neighbor** classifier over the samples stored in `data/signs.csv`.

1. Compute the 16 distances of the current hand (`get_hand_metric`).
2. Read every row of the CSV (`label,d0,...,d15`). Rows that do not have exactly 17 cells, or contain a non-numeric value (header, corrupted row), are skipped.
3. Compute a similarity score between the current hand and each row.
4. Keep the label of the row with the **lowest score** (closest sample).
5. If the best score is below `threshold`, return its label. Otherwise return `unknown`.

### Similarity score

```
score = sum over i = 0..14 of ( a[i] / a[15]  -  b[i] / b[15] )^2
```

- It is a **squared Euclidean distance** between the two hands' normalized distance vectors.
- Each distance is divided by `d15` (wrist to middle finger root, the palm size). This makes the comparison independent of the hand size in the image, hence of the distance to the camera. Combined with the use of distances, it is also invariant to rotation and translation.
- A score of 0 means identical hands. **Lower is more similar.**
- `d15` itself is not part of the sum, since it is the normalization value.

### Threshold

The threshold is the maximum score accepted for a match. In `main.cpp` it is set to `1.0`.

| Score        | Result                        |
|--------------|-------------------------------|
| < threshold  | Label of the closest sample   |
| >= threshold | `unknown`                     |

## Displayed values

| Text                         | Meaning                                              |
|------------------------------|------------------------------------------------------|
| `xx.x fps  hands: n`         | Processing speed and number of detected hands        |
| `fist`, `flat_hand`, ...     | Recognized sign (label from the dataset)             |
| `unknown`                    | No sample is close enough (score >= threshold)       |
| `no sign`                    | No hand detected                                     |
| `error`                      | `data/signs.csv` could not be opened                 |

## Known limitations

- Only the first hand (`hands[0]`) is classified and handsign using two hand isn't managed for the moment.
- The CSV file is **re-read and parsed on every frame**. It is fine for a small dataset, but it should be loaded once at startup if the dataset grows.

# Library usage

The detector and classifier can also be built as a static C++ library (`libhand_detection.a`) with
no camera or window dependency, and a self-contained release archive (OpenCV included) can be
produced for projects that wrap it (e.g. in C for cgo).

Build, install, release archive and C++ API: see [src/api/README.md](src/api/README.md).
