# RMS-XR server

The C++ server reads stereo images, estimates disparity with HITNet and relays the reconstructed view to the [HoloLens client](../HololensClient/). It renders the returned guidance with OpenCV viz. Use a Linux desktop session with an NVIDIA GPU and a working display.

## Prepare the build

The original development environment used Ubuntu 20.04 on x86-64, CUDA 11.6, cuDNN 8.4.1 and TensorRT 8.4.2.4. The code uses the TensorRT 8 binding API. Use CMake 3.13 or later in the 3.x series, a C++17 compiler and Python 3.8 or later. Run the following from this directory.

```bash
sudo apt-get install build-essential cmake git python3 libopencv-dev libopencv-contrib-dev \
  libgoogle-glog-dev libboost-all-dev libevent-dev libgflags-dev

git clone https://github.com/chengkunli96/evpp.git build/evpp-src
git -C build/evpp-src checkout 8984ca6b4fa410985ecc4a659fa0c9168dd95489
git -C build/evpp-src submodule update --init --recursive
cmake -S build/evpp-src -B build/evpp-build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$PWD/3rdparty/evpp"
cmake --build build/evpp-build --target install -j4
```

Install CUDA and cuDNN. Extract the matching Linux x86-64 [TensorRT SDK](https://developer.nvidia.com/tensorrt) with its sample headers. Set `TRT` to the extracted SDK directory. The following commands assume a fresh checkout.

```bash
TRT=/path/to/TensorRT-8.4.2.4
mkdir -p 3rdparty/tensorrt
ln -s "$TRT/include" 3rdparty/tensorrt/include
ln -s "$TRT/lib" 3rdparty/tensorrt/lib
ln -s "$TRT/samples/common" 3rdparty/tensorrt/common
export LD_LIBRARY_PATH="$TRT/lib:${LD_LIBRARY_PATH:-}"
```

## Fetch the model and build

[fetch_model.py](fetch_model.py) downloads the [PINTO Model Zoo HITNet archive](https://github.com/PINTO0309/PINTO_model_zoo/tree/main/142_HITNET) (420 MiB), checks both SHA-256 digests and extracts the 480 × 640 Middlebury model. See the upstream model terms before use. To supply the model yourself, place it at `res/hitnet/onnx/middlebury_d400/saved_model_480x640/model_float32_opt.onnx`. CMake copies resources at configure time.

```bash
python3 fetch_model.py
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
```

## Run a stereo sequence

Use your own rectified 640 × 480 RGB pairs with identical filenames in each folder. Files are sorted lexicographically. Use zero-padded numbers and keep unrelated files out of the image folders.

```text
data/scene/
├── camera_parameters.yaml
├── left/
│   ├── 000001.png
│   └── 000002.png
└── right/
    ├── 000001.png
    └── 000002.png
```

The following OpenCV YAML shows the six fields read by [StereoReader](src/stereo_reader.cpp). Replace these illustrative numbers with the rectified intrinsics and baseline of your own rig. Focal length and principal point use pixels. The overlay uses millimetres for translation.

```yaml
%YAML:1.0
---
image_w: 640
image_h: 480
camera_f: 846.225
camera_b: 5.4993
camera_cx: 320.0
camera_cy: 240.0
```

```bash
cd build
./src/hololens_server --sequence "$PWD/../data/scene"
```

The first run builds a TensorRT engine. Look for the original stereo views and disparity window, then connect the headset. Use `--reverse` to swap image order or `--disprange 0 128` to set the disparity encoding range. Stop the server with Ctrl+C.

| TCP port | Data flow |
| --- | --- |
| 48002 | Camera parameters, color and disparity from server to headset |
| 48003 | Tool poses, text and interaction state between participants |
| 48004 | Headset camera upload |
| 48005 | Camera relay to a viewing headset |

The listeners bind to all interfaces. Use an isolated research network with trusted peers and no identifiable patient data. Keep these ports off the public internet.

## Other input modes

- `--camera 0 1` opens two camera devices. Adjust capture settings in [stereo_camera.cpp](src/stereo_camera.cpp) and supply your own calibration in `res/camera/endoscope_calibration.yaml` before configuring the build.
- `--video /absolute/path/to/stereo.mp4` uses hard-coded side-by-side crop rectangles in [stereo_video.cpp](src/stereo_video.cpp). Adapt them to your recording. The reader uses `endoscope_calibration.yaml` beside the video for rectification and the bundled calibration for projection. Use matching calibration at both locations.

The example calibrations describe a particular setup. They are not general device settings. No video, patient records or training data are included.
