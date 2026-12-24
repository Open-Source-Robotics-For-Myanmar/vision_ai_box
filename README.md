# Vision AI Box — Native ဖြင့် build / run လုပ်နည်း

**RealSense + NVIDIA GPU သုံးရန်** — [မြန်မာလို setup / run လမ်းညွှန်](docs/REALSENSE_GPU_MM.md)
ကို ကြည့်ပါ။ SDK/runtime ပြင်ဆင်ပြီးရင် `./run-realsense-gpu` နဲ့ build → test → run လုပ်နိုင်ပါတယ်။

အောက်ပါအပိုင်းက USB camera + CPU အတွက် ဖြစ်ပါတယ်။

ဤလမ်းညွှန်သည် **Ubuntu / Debian Linux ပေါ်တွင် USB camera နှင့် CPU ကိုသုံးပြီး**
project ကို build လုပ်ကာ web dashboard မှ အသုံးပြုရန် ဖြစ်ပါတယ်။
လက်ရှိစက်တွင် Ubuntu 22.04၊ x86_64 နှင့် ONNX Runtime C++ SDK 1.24.3 ကို
အသုံးပြုပြီး စမ်းသပ်ထားပါတယ်။

App မှာ အောက်ပါ detection extension နှစ်ခု ပါဝင်ပါတယ်။

- **RetinaFace** — မျက်နှာ detect လုပ်ရန်။
- **YOLO** — လူနှင့် အခြား object များ detect လုပ်ရန်။ Default model က YOLO26 Nano ဖြစ်ပါတယ်။

Web panel မှာ extension ပြောင်းရွေးနိုင်ပြီး **Seek view** မှာ မျက်နှာ/လူကို crop
လုပ်ပြကာ **1×–4× zoom** ဆွဲနိုင်ပါတယ်။ တစ်ကြိမ်မှာ model တစ်ခုသာ အလုပ်လုပ်ပါတယ်။

## ၁။ Project folder ထဲ ဝင်ပါ

လက်ရှိစက်မှာ အောက်ပါ path ကို သုံးနိုင်ပါတယ်။ တခြားစက်မှာဆို ကိုယ့် project path နဲ့ အစားထိုးပါ။
နောက်ပိုင်း command အားလုံးကို ဒီ folder မှာပဲ run ပါ။

```bash
cd /home/mr_robot/Desktop/Git/vision_ai_box
```

## ၂။ Build အတွက် လိုအပ်တဲ့ package များ

စက်အသစ်မှာ တစ်ကြိမ်တင်ထားရပါမယ်။ တင်ပြီးသားဆို ဒီအဆင့်ကို ကျော်နိုင်ပါတယ်။

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake pkg-config \
  libopencv-dev nlohmann-json3-dev \
  libavcodec-dev libavformat-dev libavutil-dev libswscale-dev \
  ffmpeg v4l-utils curl ca-certificates \
  python3 python3-venv python3-pip
```

C++20 compiler နှင့် CMake 3.16 နှင့်အထက် လိုပါတယ်။ Python ကို YOLO model
export လုပ်ချိန်မှာပဲ လိုပါတယ်။ App ကို run ချိန်မှာ C++ binary ကို သုံးပါတယ်။

Camera ချိတ်ထားတာကို စစ်ရန် —

```bash
v4l2-ctl --list-devices
ls -l /dev/video*
```

Default USB device က `/dev/video0` ဖြစ်ပါတယ်။

## ၃။ ONNX Runtime C/C++ SDK ပြင်ဆင်ပါ

**လက်ရှိစက်မှာ SDK ရှိပြီးသား** ဖြစ်လို့ ဒီ environment variable ကို သတ်မှတ်ရုံပါပဲ။
Terminal အသစ်ဖွင့်ရင် ပြန်သတ်မှတ်ပါ။

```bash
export ONNXRUNTIME_ROOT="$HOME/.local/onnxruntime/1.24.3"
```

လိုအပ်တဲ့ header နဲ့ library ရှိမရှိ စစ်ပါ။

```bash
ls "$ONNXRUNTIME_ROOT/include/onnxruntime_cxx_api.h"
ls "$ONNXRUNTIME_ROOT/lib/libonnxruntime.so"
```

စက်အသစ်မှာ SDK မရှိသေးရင် [ONNX Runtime 1.24.3 release](https://github.com/microsoft/onnxruntime/releases/tag/v1.24.3)
ရဲ့ Assets မှ CPU package ကိုယူပြီး extract လုပ်ပါ။ `uname -m` နဲ့ architecture ကို စစ်နိုင်ပါတယ်။
`x86_64` အတွက် `onnxruntime-linux-x64-1.24.3.tgz`၊ `aarch64` အတွက်
`onnxruntime-linux-aarch64-1.24.3.tgz` ကို သုံးပါ။

ဥပမာ **x86_64 Linux စက်အသစ်အတွက်** —

```bash
curl -fL --retry 3 \
  -o /tmp/vision-onnxruntime-1.24.3.tgz \
  https://github.com/microsoft/onnxruntime/releases/download/v1.24.3/onnxruntime-linux-x64-1.24.3.tgz

mkdir -p "$HOME/.local/onnxruntime/1.24.3"
tar -xzf /tmp/vision-onnxruntime-1.24.3.tgz \
  --strip-components=1 \
  -C "$HOME/.local/onnxruntime/1.24.3"

export ONNXRUNTIME_ROOT="$HOME/.local/onnxruntime/1.24.3"
```

`pip install onnxruntime` တစ်ခုတည်းက ဒီ project build အတွက်လိုတဲ့ C/C++ SDK အစား
မဖြစ်ပါ။ SDK မှာ `include/` နဲ့ `lib/` နှစ်ခုလုံး ပါရပါမယ်။
[တရားဝင် C++ လမ်းညွှန်](https://onnxruntime.ai/docs/get-started/with-cpp.html) ကိုလည်း ကြည့်နိုင်ပါတယ်။

## ၄။ Model ဖိုင်များ ပြင်ဆင်ပါ

**လက်ရှိ workspace မှာ အောက်ပါဖိုင် ၃ ခု ရှိပြီးသားဖြစ်လို့ ထပ် download/export လုပ်ရန် မလိုပါ။**
စက်အသစ်သို့ clone လုပ်တဲ့အခါ model ဖိုင်တွေက Git ထဲ မပါလို့ ပြန်ပြင်ဆင်ရပါမယ်။

```text
plugins/face_detection/models/retinaface.onnx
plugins/object_detection/models/yolo26n.onnx
plugins/object_detection/models/yolo26n.names.json
```

ရှိမရှိ စစ်ရန် —

```bash
ls -lh plugins/face_detection/models/retinaface.onnx \
  plugins/object_detection/models/yolo26n.onnx \
  plugins/object_detection/models/yolo26n.names.json
```

### RetinaFace ဖိုင် မရှိသေးလျှင်

```bash
mkdir -p plugins/face_detection/models
curl -fL --retry 3 \
  -o plugins/face_detection/models/retinaface.onnx \
  https://github.com/leandroveronezi/go-onnxface/releases/download/models-v1/retinaface.onnx
```

### YOLO ဖိုင်များ မရှိသေးလျှင်

Virtual environment သီးခြားပြုလုပ်ပြီး model ကို ONNX အဖြစ် export လုပ်ပါ။
ပထမအကြိမ်မှာ package နဲ့ model weights download လုပ်ရန် internet လိုပါတယ်။

```bash
python3 -m venv plugins/object_detection/.venv
plugins/object_detection/.venv/bin/python -m pip install --upgrade pip
plugins/object_detection/.venv/bin/python -m pip install \
  torch torchvision --index-url https://download.pytorch.org/whl/cpu
plugins/object_detection/.venv/bin/python -m pip install \
  ultralytics onnx onnxruntime
plugins/object_detection/.venv/bin/python plugins/object_detection/export_model.py
```

Default output က `yolo26n.onnx` နဲ့ `yolo26n.names.json` ဖြစ်ပါတယ်။ C++ app က
`.pt` ဖိုင်ကို တိုက်ရိုက် မဖတ်ပါ။ Export ပြီးရင် virtual environment ကို activate
လုပ်ထားစရာ မလိုပါ။

## ၅။ Native build လုပ်ပါ

Project root မှာ အောက်ပါ command များကို အစဉ်လိုက် run ပါ။

```bash
export ONNXRUNTIME_ROOT="$HOME/.local/onnxruntime/1.24.3"

cmake -S . -B build-cpu \
  -DCMAKE_BUILD_TYPE=Release \
  -DCAMERA=USB \
  -DONNXRUNTIME_ROOT="$ONNXRUNTIME_ROOT" \
  -DVISION_BUILD_FACE_DETECTION=ON \
  -DVISION_BUILD_YOLO26=ON \
  -DVISION_OPTIMIZE_SIZE=OFF \
  -DBUILD_TESTING=ON

cmake --build build-cpu --parallel 4
ctest --test-dir build-cpu --output-on-failure
```

RAM နည်းတဲ့စက်မှာ `--parallel 4` ကို `--parallel 2` သို့မဟုတ် `--parallel 1`
ပြောင်းပါ။ `Release` နဲ့ `VISION_OPTIMIZE_SIZE=OFF` က speed အတွက် compiler
optimization သုံးပေးပါတယ်။ Detector flags နှစ်ခုကို `ON` ပေးထားတာကြောင့်
အရင် CMake cache မှာ ပိတ်ထားခဲ့လည်း ဒီ build မှာ နှစ်ခုလုံး ပါဝင်ပါမယ်။

Build ပြီးရင် အဓိကဖိုင်တွေက —

```text
build-cpu/bin/vision_ai_box
build-cpu/bin/plugins/face_detection.so
build-cpu/bin/plugins/object_detection.so
```

Code ပြင်ပြီးနောက် ပုံမှန်အားဖြင့် အောက်ပါ command နှစ်ခုပဲ ပြန်လုပ်ရပါတယ်။
Build options / SDK path ပြောင်းရင်တော့ အပေါ်က configure command ကိုပါ ပြန်လုပ်ပါ။

```bash
cmake --build build-cpu --parallel 4
ctest --test-dir build-cpu --output-on-failure
```

## ၆။ App ကို run ပါ

**Project root ကနေ** run ပါ။ Model paths၊ logs နဲ့ media paths တွေက လက်ရှိ
အလုပ်လုပ်နေတဲ့ folder ကို အခြေခံထားပါတယ်။

```bash
./build-cpu/bin/vision_ai_box
```

ပြီးရင် browser မှာ ဖွင့်ပါ။

```text
http://localhost:8080
```

တခြားစက်ကနေ LAN ဖြင့် ကြည့်မယ်ဆို `http://<app-run-ထားသောစက်၏-IP>:8080` ကို သုံးပါ။
ရပ်ရန် terminal မှာ **Ctrl+C** နှိပ်ပါ။

Port ပြောင်းရန် —

```bash
VISION_AI_BOX_PORT=18080 ./build-cpu/bin/vision_ai_box
```

ဒီအခါ `http://localhost:18080` မှာ ဖွင့်ပါ။

### Web panel မှ အသုံးပြုနည်း

1. Camera ချိတ်ထားပြီး **Camera Power** ဖွင့်ထားပါ။
2. **Choose AI Vision Mode** မှာ **RetinaFace** သို့မဟုတ် **YOLO** ကို ရွေးပါ။
3. Settings မှာ **CPU model ready** ဖြစ်မဖြစ် စစ်ပါ။ Error ရှိရင် model path ကို ပြင်ပြီး **Save Settings** နှိပ်ပါ။
4. **Seek view → Face / human crops** ဖွင့်ထားရင် RetinaFace အတွက် မျက်နှာ၊ YOLO အတွက် လူ crop များကို ပြပါတယ်။ **Zoom** slider နဲ့ ချဲ့ကြည့်နိုင်ပါတယ်။
5. Confidence threshold၊ CPU threads နဲ့ stream labels ကို settings မှာ ပြင်နိုင်ပါတယ်။

Camera ပွင့်တာနဲ့ model က အလိုအလျောက် ရွေးပြီးသား မဖြစ်ပါ။ Dashboard မှာ
သုံးမယ့် model ကို ရွေးပေးရပါတယ်။ Browser အသစ်တစ်ခု ချိတ်ရင် အရင် browser
session ပိတ်သွားမှာ ဖြစ်ပါတယ်။

Recording များကို `media/recorded_videos/`၊ capture ပုံများကို
`media/capture_photos/`၊ logs များကို `logs/` အောက်မှာ သိမ်းပါတယ်။

## ၇။ Command တစ်ကြောင်းဖြင့် build → test → run လုပ်ရန်

အပေါ်က dependencies နဲ့ model ဖိုင်တွေ အဆင်သင့်ရှိရင် project ထဲက `automation`
script ကို သုံးနိုင်ပါတယ်။ ဒီ script ကလည်း native CMake build ကိုပဲ လုပ်ပေးပါတယ်။
အပေါ်က manual build နည်းနဲ့ ဒီနည်းထဲက တစ်နည်းကို ရွေးသုံးပါ။

```bash
ONNXRUNTIME_ROOT="$HOME/.local/onnxruntime/1.24.3" \
VISION_BUILD_FACE_DETECTION=ON \
VISION_BUILD_YOLO26=ON \
VISION_OPTIMIZE_SIZE=OFF \
BUILD_DIR="$PWD/build-cpu" \
JOBS=4 \
./automation
```

Build နဲ့ test ပဲလုပ်ပြီး app မစတင်ချင်ရင် နောက်ဆုံးစာကြောင်းကို
`./automation --no-run` လို့ ပြောင်းပါ။ Port ပြောင်းချင်ရင်
`./automation --port 18080` လို့ သုံးပါ။

Node.js ရှိတဲ့စက်မှာ script က JavaScript syntax နဲ့ UI regression test ကိုပါ
စစ်ပါတယ်။ Node.js မရှိရင် အဲဒီစစ်ဆေးမှုတွေကို ကျော်ပြီး C++ tests ကို ဆက်လုပ်ပါတယ်။

## ၈။ အဖြစ်များတဲ့ ပြဿနာများ

| ပြဿနာ | စစ်ဆေးရန် / ဖြေရှင်းရန် |
| --- | --- |
| `requires ONNX Runtime SDK` | `ONNXRUNTIME_ROOT` အောက်မှာ `include/onnxruntime_cxx_api.h` နဲ့ `lib/libonnxruntime.so` ရှိမရှိ စစ်ပြီး configure ပြန်လုပ်ပါ။ |
| `libonnxruntime.so… cannot open shared object file` | အောက်ပါ `LD_LIBRARY_PATH` command နဲ့ SDK library path ကို ထည့်ပြီး run ပါ။ |
| `Model not found` / `Labels not found` | Project root ကနေ run နေမနေ၊ model ဖိုင် ၃ ခု ရှိမရှိ စစ်ပါ။ |
| Dashboard မှာ detector card မတွေ့ | Detector flags နှစ်ခုကို `ON` ထားပြီး configure/build ပြန်လုပ်ပါ။ `build-cpu/bin/plugins/` ထဲမှာ `.so` နှစ်ခု ရှိမရှိ စစ်ပါ။ |
| `No Camera` / `Unplugged` | `/dev/video0` ရှိမရှိ၊ တခြား app က camera သုံးနေလား၊ ကိုယ့် user မှာ camera access ရှိလား စစ်ပါ။ |
| Build လုပ်ရင်း compiler process ရပ်သွား | RAM မလုံလောက်နိုင်လို့ `--parallel 2` သို့မဟုတ် `--parallel 1` နဲ့ ပြန် build ပါ။ |
| Port ဖွင့်မရ | Terminal logs ကိုကြည့်ပြီး port ကို တခြား process သုံးနေလား စစ်ပါ။ လိုရင် `VISION_AI_BOX_PORT` ပြောင်းပါ။ |

SDK shared library path လိုအပ်တဲ့အခါ —

```bash
LD_LIBRARY_PATH="$ONNXRUNTIME_ROOT/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  ./build-cpu/bin/vision_ai_box
```

Camera permission ကို `video` group ဖြင့်ပေးထားတဲ့ Linux စက်မှာ ကိုယ့် user က
အဲဒီ group ထဲ မပါသေးရင် —

```bash
sudo usermod -aG video "$USER"
```

ပြီးရင် logout / login ပြန်လုပ်ပါ။

CPU နှေးတဲ့အခါ app ရဲ့ Seek view မှာ queue / inference / total ကြာချိန်ကို
ကြည့်ပြီး CPU threads ကို ချိန်ပါ။ RetinaFace နဲ့ YOLO ရဲ့ model အရွယ်အစားမတူလို့
တူညီတဲ့ FPS ရမယ်လို့ မယူဆသင့်ပါ။ ဖော်ပြထားတဲ့ timing က network နဲ့ browser
playback ကြာချိန် မပါသေးတဲ့ server timing ဖြစ်ပါတယ်။

CPU detection နဲ့ latency အသေးစိတ်အတွက် [CPU detection လမ်းညွှန်](docs/CPU_DETECTION.md)
ကို ကြည့်နိုင်ပါတယ်။
