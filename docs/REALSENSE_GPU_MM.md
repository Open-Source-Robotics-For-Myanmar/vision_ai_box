# RealSense + NVIDIA GPU ဖြင့် native run လုပ်နည်း

ဒီ setup က **RealSense D435i camera + NVIDIA GPU** ကို သုံးပါတယ်။ RealSense ကို
SDK နဲ့ ရွေးတာဖြစ်လို့ `/dev/video4` စတဲ့ Linux device index ကို app ထဲ ထည့်ရန် မလိုပါ။
လက်ရှိစက်မှာ RTX 4070 Laptop GPU နဲ့ NVIDIA driver 580.196.07 ရှိပါတယ်။

RetinaFace နဲ့ YOLO နှစ်ခုလုံးမှာ `execution_provider=cuda` ကို အသုံးပြုနိုင်ပါတယ်။
Camera acquisition၊ preprocessing၊ crop/JPEG နဲ့ video encode တို့က CPU မှာ ဆက်လုပ်ပါတယ်။
ONNX graph ထဲက CUDA မထောက်ပံ့တဲ့ operator အချို့ကို ONNX Runtime က CPU မှာ
တွက်နိုင်ပါတယ်။ CUDA provider load မရရင် CPU-only session အဖြစ် အလိုအလျောက်
ပြောင်းမသုံးဘဲ plugin error ပြပါတယ်။

## ၁။ စက်အသစ်တွင် dependencies တင်ရန်

[README မှ native dependencies](../README.md) အပြင် —

```bash
sudo apt install -y libusb-1.0-0-dev libudev-dev libssl-dev git
nvidia-smi
```

`nvidia-smi` မှာ GPU နဲ့ driver ကို မြင်ရပါမယ်။ အဲဒီ command ရဲ့ CUDA version
က driver capability ဖြစ်ပါတယ်။ CUDA runtime / cuDNN libraries ရှိပြီးသားလို့
မဆိုလိုပါ။ GPU setup script က လိုအပ်တဲ့ runtime libraries တွေကို user-local
environment မှာ တင်ပေးပါတယ်။

## ၂။ RealSense SDK နှင့် GPU runtime ပြင်ဆင်ရန်

Project root မှာ အောက်ပါ command တွေကို run ပါ။ ပထမအကြိမ်မှာ package/model
မဟုတ်တဲ့ SDK/runtime download များလည်း လိုပြီး အချိန်ယူနိုင်ပါတယ်။

```bash
./scripts/setup_realsense.sh
./scripts/setup_onnx_gpu.sh
```

Script နှစ်ခုက အောက်ပါ folder တွေကို သုံးပါတယ်။ System Python နဲ့ အရင် CPU SDK
ကို အစားမထိုးပါ။ GPU environment ရဲ့ Python ကို runtime libraries ပြင်ဆင်ရာမှာပဲ
သုံးပြီး app inference ကို C++ plugin က လုပ်ပါတယ်။

```text
~/.local/librealsense/2.58.1/
~/.local/share/vision-ai-box/gpu-env/
~/.local/onnxruntime-gpu/1.23.2/
```

RealSense SDK ကို RSUSB backend နဲ့ build လုပ်ထားပါတယ်။ GPU setup script က
Linux x86_64 အတွက် ONNX Runtime GPU 1.23.2၊ CUDA 12.9 နဲ့ cuDNN 9 ကို သုံးပါတယ်။
Package versions ကို `scripts/requirements-gpu.txt` မှာ သတ်မှတ်ထားပါတယ်။
C++ headers နဲ့ runtime ကို version တူညီအောင် ပြင်ဆင်ပေးပါတယ်။ Headers ကို
Microsoft ONNX Runtime v1.23.2 source ရဲ့ jsDelivr mirror မှ ယူပါတယ်။ Model weights
တွေက အရင် `plugins/*/models/` ထဲက ONNX ဖိုင်တွေကိုပဲ အသုံးပြုပါတယ်။

အရင်းအမြစ်များ — [RealSense SDK](https://github.com/realsenseai/librealsense/releases/tag/v2.58.1)၊
[ONNX Runtime CUDA provider](https://onnxruntime.ai/docs/execution-providers/CUDA-ExecutionProvider.html)။

## ၃။ RealSense USB permission — တစ်ကြိမ်သာ လုပ်ရန်

သင့် terminal မှာ run ပါ။ ဒီအဆင့်က `/etc/udev/rules.d/` ထဲ RealSense ရဲ့
တရားဝင် USB permission rules ကို install လုပ်လို့ **sudo password** လိုပါတယ်။

```bash
./scripts/setup_realsense_permissions.sh
```

ပြီးရင် RealSense camera ကို **ဖြုတ်ပြီး ပြန်ချိတ်ပါ**။ ဒီအဆင့်မလုပ်ရင်
`Permission denied` / `failed to open usb interface` ဖြစ်နိုင်ပါတယ်။

Camera ကို စစ်ရန် —

```bash
LD_LIBRARY_PATH="$HOME/.local/librealsense/2.58.1/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  "$HOME/.local/librealsense/2.58.1/bin/rs-enumerate-devices"
```

## ၄။ Build → test → run

အရင် run နေတဲ့ app ကို Ctrl+C နဲ့ ပိတ်ပြီး project root မှာ —

```bash
./run-realsense-gpu
```

ဒီ launcher က —

- `CAMERA=REALSENSE` နဲ့ `build-realsense-gpu/` ထဲ native build လုပ်ပါတယ်။
- GPU ONNX Runtime SDK နဲ့ RealSense SDK ကို link လုပ်ပါတယ်။
- CPU tests ကို run ပြီး app ကို စတင်ပါတယ်။ Node.js ရှိရင် UI tests ပါ run ပါတယ်။
- `VISION_INFERENCE_DEVICE=cuda` သတ်မှတ်ပေးလို့ detector နှစ်ခုလုံး CUDA ကို default ရွေးပါတယ်။
- CUDA/cuDNN library paths ကို process အတွက် ပြင်ဆင်ပေးပါတယ်။

အရင် terminal မှာ export လုပ်ထားတဲ့ CPU `ONNXRUNTIME_ROOT` ကို ဒီ launcher က
GPU SDK path နဲ့ အစားထိုးပေးပါတယ်။ ကိုယ့် GPU SDK path ပြောင်းလိုရင်
`VISION_GPU_SDK=/path/to/gpu-sdk` ကို သုံးပါ။

Build/test ပဲလုပ်ရန် —

```bash
./run-realsense-gpu --no-run
```

Port ပြောင်းရန် —

```bash
./run-realsense-gpu --port 18080
```

RAM နည်းလျှင် —

```bash
JOBS=2 ./run-realsense-gpu
```

## ၅။ Web panel မှာ GPU ရွေးသုံးရန်

ပုံမှန် port အတွက် `http://localhost:8080` ကို browser နဲ့ ဖွင့်ပါ။

1. **Camera Power** ဖွင့်ပြီး RealSense color ပုံ ပေါ်မပေါ် စစ်ပါ။ Backend က aligned depth ကိုလည်း capture လုပ်ပါတယ်။
2. **RetinaFace** သို့မဟုတ် **YOLO** ကို ရွေးပါ။
3. Settings ရဲ့ **Compute device** မှာ **NVIDIA GPU (CUDA)** ကို ရွေးထားပါ။
4. GPU တစ်ခုတည်းရှိရင် **GPU device ID = 0** သုံးပါ။ ပြောင်းပြီးရင် **Save Settings** နှိပ်ပါ။
5. **CUDA model ready** ပေါ်လာရပါမယ်။ **CPU model ready** ဆိုရင် CPU ကို ရွေးထားတာ ဖြစ်ပါတယ်။
6. Seek view မှာ face / human crops နဲ့ zoom ကို အသုံးပြုနိုင်ပါတယ်။

GPU အသုံးပြုမှုကို တခြား terminal မှာ ကြည့်ရန် —

```bash
nvidia-smi -l 1
```

YOLO Nano က သေးတဲ့ model ဖြစ်လို့ GPU utilization က အချိန်တိုအတွင်းပဲ တက်ပြီး
တစ်စက္ကန့်တစ်ကြိမ် sample ယူတဲ့ `nvidia-smi` မှာ အမြဲမြင့်နေမှာ မဟုတ်ပါ။
GPU memory နဲ့ plugin ရဲ့ CUDA ready status ကိုပါ တွဲကြည့်ပါ။

## ၆။ အဖြစ်များတဲ့ error များ

| Error / လက္ခဏာ | ဖြေရှင်းရန် |
| --- | --- |
| `CUDAExecutionProvider unavailable` | CPU SDK နဲ့ build/link ဖြစ်နေနိုင်ပါတယ်။ `./run-realsense-gpu` နဲ့ ပြန် build ပါ။ |
| `libcudnn.so.9` / `libcublas.so.12` / `libcudart.so.12` မတွေ့ | `./scripts/setup_onnx_gpu.sh` ပြီးမပြီး စစ်ပါ။ Library paths ပြင်ပေးတဲ့ launcher ကို အသုံးပြုပါ။ |
| RealSense `Permission denied` | USB permission script ကို sudo ဖြင့် run ပြီး camera ကို ဖြုတ်/ပြန်ချိတ်ပါ။ |
| `RealSense C++ SDK not found` | `./scripts/setup_realsense.sh` ကို အရင် run ပါ။ SDK အခြားနေရာမှာရှိရင် `LIBREALSENSE_DIR` သတ်မှတ်ပါ။ |
| `No device connected` | USB 3 connection၊ cable၊ permission နဲ့ တခြား camera app က အသုံးပြုနေမှုကို စစ်ပါ။ |
| `Cannot resolve requests` | Device ရဲ့ supported color/depth stream profiles နဲ့ app settings ကို စစ်ပါ။ |

CPU mode ပြန်သုံးချင်ရင် web settings ရဲ့ **Compute device → CPU** ကို ရွေးပြီး
Save လုပ်နိုင်ပါတယ်။ ပြောင်းတိုင်း session ကို reload လုပ်ပါတယ်။ CUDA startup
ကြာချိန်နဲ့ ပထမ frame timing က နောက်ပိုင်း frame timing ထက် ပိုကြာနိုင်ပါတယ်။
