# CPU detection extensions and seek view

RetinaFace (`face_detection.so`) and YOLO26 (`object_detection.so`) are built by
default. Both default to ONNX Runtime CPU. CUDA can be selected with a GPU runtime; see
[RealSense + NVIDIA setup](REALSENSE_GPU_MM.md). Select either card under **Choose AI
Vision Mode**; switching unloads the outgoing extension. Weights are downloaded
separately and excluded from Git.

## Prepare models

Run from the repository root. Export dependencies are needed only to prepare
YOLO, not to run the C++ app:

```sh
mkdir -p plugins/face_detection/models
curl -fL -o plugins/face_detection/models/retinaface.onnx \
  https://github.com/leandroveronezi/go-onnxface/releases/download/models-v1/retinaface.onnx
python3 -m venv plugins/object_detection/.venv
plugins/object_detection/.venv/bin/pip install ultralytics onnx onnxruntime
plugins/object_detection/.venv/bin/python plugins/object_detection/export_model.py
```

YOLO26 Nano (`yolo26n`) at 640 pixels is the CPU default. To trade accuracy,
latency and memory, export another supported size with `--weights yolo26s.pt`
(or `m/l/x`), or change `--imgsz` (e.g. 320). Set the resulting model and labels
paths in the dashboard or `VISION_YOLO26_MODEL` / `VISION_YOLO26_LABELS`.
RetinaFace uses its existing ResNet50, fixed 640×640 ONNX contract;
`VISION_FACE_MODEL` overrides its path. RetinaFace is detection, not identity
recognition. Upstream models: [YOLO26](https://docs.ultralytics.com/models/yolo26/),
[RetinaFace export](https://github.com/leandroveronezi/go-onnxface).

## Build and run

Install the existing OpenCV, FFmpeg and nlohmann-json dependencies, and extract
the matching architecture's ONNX Runtime C/C++ SDK. Run from the repository root
so relative model paths resolve:

```sh
cmake -S . -B build-cpu -DCMAKE_BUILD_TYPE=Release -DCAMERA=USB \
  -DONNXRUNTIME_ROOT=/absolute/path/to/onnxruntime \
  -DVISION_BUILD_FACE_DETECTION=ON -DVISION_BUILD_YOLO26=ON \
  -DVISION_OPTIMIZE_SIZE=OFF
cmake --build build-cpu -j2
ctest --test-dir build-cpu --output-on-failure
./build-cpu/bin/vision_ai_box
```

For an existing CMake build, pass both detector flags explicitly because cached
OFF values survive changed defaults. The size optimization default is now OFF,
so Release uses speed optimization. For a core-only build without ONNX Runtime,
set both detector options OFF. `automation` accepts the same options through
environment variables, e.g. `ONNXRUNTIME_ROOT=/path/to/sdk ./automation`.

Open `http://<device-ip>:8080`. Choose **RetinaFace** or **YOLO**.
Settings show model readiness and load errors. Edit model paths, confidence,
CPU threads (1–32, default 2), and label display, then Save Settings. A changed
model path or thread count reloads the session; saving a failed model retries it.
This CPU setup does not enable a GPU/NPU provider. CPU thread spinning is disabled to leave capacity
for capture, recording, HTTP and H.264 encoding.
[ONNX Runtime threading](https://onnxruntime.ai/docs/performance/tune-performance/threading.html)
describes these controls.

## Seek view

Below the live preview, **Face / human crops** displays up to six highest-score
faces (RetinaFace) or `person` / `human` detections (YOLO). Each JPEG comes from
the original capture frame paired with the inference result, rather than a later
video frame. Crops include 10% context, clamp to image bounds, and have a maximum
edge of 320 pixels. The **Zoom** slider magnifies them from 1× to 4×. The semantic
label remains available when **Show Labels on Stream** is off.

The browser requests updates at most four times per second, with one request in
flight. Unchanged results return HTTP 204 without re-encoding. Disabling crops,
opening Query data or hiding the browser tab suspends crop requests. Results
clear when the model switches/unloads, camera stops or the result is older than
two seconds after publication. Crops are held in memory, not saved to disk.

`GET /api/seek?after=<plugin>:<sequence>` returns the latest sequence, plugin,
latency fields and crops with JPEG data URLs. It uses the existing active-client
header or query token, and `Cache-Control: no-store`. This ownership token is
not authentication; the server's existing network access model still applies.

## Latency behavior and verification

- Live inference defaults to best effort with a one-frame waiting slot: capture
  replaces pending old frames while the detector is busy. Reliable mode remains
  an explicit `/api/pipeline` choice and can increase latency by blocking capture.
- Dashboard plugin status uses a cached settings snapshot, so polling/SSE does
  not wait on the inference lock. Inference failure refreshes that snapshot.
- Downscaling writes directly into an owned destination rather than cloning the
  full frame first. USB requests a one-frame V4L2 driver buffer where supported.
- JPEG crops run in an HTTP worker, outside capture and inference locks. Only one
  source frame is retained for the current result; no crop history accumulates.
- `queue_ms` measures frame delivery to processing start; `inference_ms` includes
  pipeline preparation, model processing and status capture; `latency_ms` is the
  sum. These are server timings after frame acquisition, excluding camera exposure,
  driver buffering, network and browser playback. They are not end-to-end latency.

`ctest` covers crop pixels/bounds/filtering/count limits, queue replacement,
model/source pairing, unload cleanup, and nonblocking status reads during a
300 ms synthetic detector, plus the existing pipeline and clock tests.
`node tests/client_ui_test.cjs` covers client takeover and seek rendering/reset.
The model smoke executables accept a photo without requiring a camera (see each
plugin README). Actual FPS depends on CPU, model, resolution and recording load;
measure the panel timings on the deployment device.
