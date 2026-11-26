FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    gdb \
    pkg-config \
    curl \
    ca-certificates \
    libgtk-3-dev \
    qtbase5-dev \
    && rm -rf /var/lib/apt/lists/*

ARG OPENCV_VERSION=5.0.0
RUN mkdir -p /tmp/opencv \
    && curl -fsSL "https://github.com/opencv/opencv/archive/refs/tags/${OPENCV_VERSION}.tar.gz" \
       | tar xz --strip-components=1 -C /tmp/opencv \
    && cmake -S /tmp/opencv -B /tmp/opencv/build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/opt/opencv \
        -DBUILD_LIST=core,imgproc,imgcodecs,videoio,highgui,dnn \
        -DBUILD_SHARED_LIBS=OFF \
        -DBUILD_TESTS=OFF \
        -DBUILD_PERF_TESTS=OFF \
        -DBUILD_EXAMPLES=OFF \
        -DBUILD_opencv_apps=OFF \
    && cmake --build /tmp/opencv/build --target install --parallel "$(nproc)" \
    && rm -rf /tmp/opencv

# Ninja: generate build files for cmaker but faster than default MAKE tool

# gdb: the GNU debugger. 

# pkg-config: a tool that tells compilers where libraries are and what flags they need.

# rm -rf /var/lib/apt/lists/*: remove packages used during installation for smaller image

# --no-install-recommends: It skips optional “recommended” packages



WORKDIR /app

COPY . .

# RUN python3 utils/fix_onnx.py model/hand_landmark_detector.onnx model/hand_landmark_detector_fixed.onnx

# RUN cmake -S . -B build -G Ninja && cmake --build build

RUN mkdir -p /app/data
VOLUME ["/app/data"]

#RUN python3 utils/fix_onnx.py model/hand_landmark_detector.onnx model/hand_landmark_detector_fixed.onnx

RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build

# binaries live in /app/build but the code uses relative paths (model/, data/),
# so the working directory stays /app
CMD ["./build/main"]

# docker run -it --rm   --network host   --device /dev/video0:/dev/video0   --group-add video   -e DISPLAY=$DISPLAY   -e XAUTHORITY=/tmp/.docker.xauth   -v /tmp/.X11-unix:/tmp/.X11-unix   -v $XAUTHORITY:/tmp/.docker.xauth:ro   handpose ./build/main
# docker run --rm -it   --device /dev/video0:/dev/video0 --group-add video  -e DISPLAY=$DISPLAY   -v /tmp/.X11-unix:/tmp/.X11-unix   -v "$(pwd)/data:/app/data"   --user $(id -u):$(id -g)   hand-sign ./build/collector