# ROCK 5B ပေါ်တွင် Vision AI Box တင်ဆင်အသုံးပြုခြင်း

ဤလမ်းညွှန်သည် ROCK 5B (RK3588) ပေါ်ရှိ **64-bit Debian/Ubuntu ARM64** OS ကို
အခြေခံထားသည်။ Project ကို target board ပေါ်တွင် native build လုပ်ပြီး USB/UVC
camera ဖြင့် စတင်အသုံးပြုရန် ရည်ရွယ်သည်။ မိမိသုံးနေသော vendor OS image အလိုက်
package အမည်နှင့် camera permission အနည်းငယ်ကွဲနိုင်သည်။

## Project အကြောင်း အကျဉ်း

- C++20/CMake application ဖြစ်ပြီး web dashboard ကို ပုံမှန်အားဖြင့် TCP `8080` တွင်
  ဖွင့်သည်။ Port ပြောင်းရန် `VISION_AI_BOX_PORT` ကို သတ်မှတ်နိုင်သည်။
- USB camera backend က OpenCV V4L2 ကိုသုံးပြီး `/dev/video0` (device index 0) ကို
  default အဖြစ်ရှာသည်။ Capture/recording timeline သည် 30 FPS ဖြစ်သည်။ Camera
  က အမှန်တကယ်ပေးနိုင်သည့် frame rate သည် အခြေအနေအလိုက် လျော့နိုင်သည်။
- Dashboard သည် **login မလိုပါ**။ Client token သည် browser တစ်ခုကို ထိန်းချုပ်ခွင့်
  ညှိနှိုင်းရန်သာဖြစ်ပြီး authentication မဟုတ်ပါ။ Server သည် network interface
  အားလုံး (`0.0.0.0`) တွင် bind လုပ်သည်။
- Face/object detection plugin များသည် default အနေဖြင့် မတည်ဆောက်ပါ။ ONNX Runtime
  CPU ဖြင့်သာလုပ်ဆောင်ပြီး ROCK 5B NPU/RKNN acceleration ကို ဒီ project က
  အလိုအလျောက်မသုံးပါ။

## 1. OS နှင့် hardware ပြင်ဆင်ရန်

1. ROCK 5B အတွက် ယုံကြည်ရသော vendor သို့မဟုတ် Debian/Ubuntu **ARM64** image ကို
   တင်ပြီး network ရရှိအောင်လုပ်ပါ။
2. အောက်ပါအချက်များကိုစစ်ပါ။

   ```sh
   uname -m                 # aarch64 ဖြစ်ရမည်
   cat /etc/os-release
   nproc
   free -h
   ```

3. USB/UVC camera ကို board ပေါ် တိုက်ရိုက်ချိတ်ပါ။ USB bandwidth/power မလုံလောက်လျှင်
   powered USB hub သုံးပါ။ `v4l-utils` တင်ပြီး camera ကိုစစ်ပါ။

   ```sh
   v4l2-ctl --list-devices
   ls -l /dev/video*
   ```

   `v4l2-ctl` မသိပါက အောက်ပါ dependency အဆင့်တွင် `v4l-utils` ပါဝင်သည်။
4. Continuous camera/AI အသုံးပြုမှုအတွက် အပူထိန်းပေးနိုင်သော case/fan သုံးပါ။
   Recording များသည် project ၏ `media/` အောက်တွင်ရေးသောကြောင့် SD card ထက်
   eMMC/NVMe သို့မဟုတ် လုံလောက်သော free space ရှိသည့် storage ကိုရွေးပါ။

## 2. Build dependency များတင်ရန်

```sh
sudo apt update
sudo apt install -y \
  build-essential cmake pkg-config git \
  libopencv-dev nlohmann-json3-dev \
  libavcodec-dev libavformat-dev libavutil-dev libswscale-dev \
  ffmpeg v4l-utils
```

Compiler နှင့် dependency version များကို အတည်ပြုပါ။

```sh
g++ --version
cmake --version
pkg-config --modversion opencv4
pkg-config --modversion libavcodec libavformat libavutil libswscale
```

## 3. Source ကိုရယူပြီး build/test လုပ်ရန်

မိမိ၏ repository URL ကိုသုံးပါ။ အောက်က `<repo-url>` ကို အစားထိုးပါ။

```sh
git clone <repo-url> vision_ai_box
cd vision_ai_box
```

USB camera အတွက် project automation script ဖြင့် Release build နှင့် tests လုပ်ပါ။
ROCK 5B တွင် အပူနှင့် RAM အသုံးပြုမှုကို ထိန်းရန် build job ကို `2` မှစတင်ပါ။

```sh
./automation --no-run -j2
```

အောင်မြင်ပါက executable သည် `build-usb/bin/vision_ai_box`၊ plugin သည်
`build-usb/bin/plugins/` အောက်တွင်ရှိမည်။ `ctest` အပါအဝင် အလိုအလျောက်စမ်းသပ်မှုများ
မအောင်မြင်ပါက service မတင်မီ error ကို ဖြေရှင်းပါ။ RAM လုံလောက်ပြီး အပူမများပါက
`-j4` ဖြင့် build လုပ်နိုင်သည်။

> README တွင်ရှိသော Docker builder သည် project သီးသန့် image/path အသုံးပြုထားသည်။
> ROCK 5B အတွက် အဲဒီ image က ARM64 ဖြစ်ကြောင်း အတည်မပြုရသေးသောကြောင့် target board
> ပေါ်တွင် native build လုပ်ခြင်းကို ဤလမ်းညွှန်က အကြံပြုသည်။

## 4. Camera နှင့် dashboard ကို ပထမဆုံးစမ်းရန်

Camera ကို `/dev/video0` အဖြစ်မြင်ရပြီး လက်ရှိ user က ဖတ်ခွင့်ရှိကြောင်းစစ်ပါ။

```sh
test -r /dev/video0 && echo "camera device readable" || echo "check camera permissions"
```

Service ကို foreground မှာ စမ်းဖွင့်ပါ။

```sh
./build-usb/bin/vision_ai_box
```

တခြားစက်၏ browser မှာ `http://<ROCK-5B-IP>:8080/` ကိုဖွင့်ပါ။ ROCK 5B ရဲ့ IP ကို
`hostname -I` ဖြင့်ကြည့်နိုင်သည်။ အခြား port လိုပါက ဥပမာ -

```sh
VISION_AI_BOX_PORT=18080 ./build-usb/bin/vision_ai_box
```

စမ်းသပ်ပြီးပါက `Ctrl-C` ဖြင့်သန့်ရှင်းစွာပိတ်ပါ။ Dashboard တွင် camera မတွေ့ပါက
`v4l2-ctl --list-devices`, `/dev/video*` permission နှင့် `journalctl`/terminal
log ကိုစစ်ပါ။ App ၏ ပုံမှန် camera index သည် 0 ဖြစ်သည်။

## 5. systemd ဖြင့် boot အချိန်အလိုအလျောက်စတင်ရန်

ဥပမာအနေနှင့် project ကို `/opt/vision_ai_box` တွင်ထားမည်။ Project ကိုအခြားနေရာတွင်
ထားပါက unit file ထဲရှိ path များကို ပြောင်းပါ။ App သည် plugin များကို executable
ဘေးရှိ `build-usb/bin/plugins/` မှရှာပြီး media/log အချို့ကို current working
directory အောက်တွင်ရေးသည်။ ထို့ကြောင့် `WorkingDirectory` ကို project root ထားရမည်။

```sh
sudo git clone <repo-url> /opt/vision_ai_box
sudo useradd --system --create-home --home-dir /var/lib/vision-ai-box \
  --shell /usr/sbin/nologin vision
sudo usermod -aG video vision
sudo chown -R vision:vision /opt/vision_ai_box
sudo -u vision -H sh -c 'cd /opt/vision_ai_box && ./automation --no-run -j2'
```

`git clone` хийж хараахан амжаагүй бол эхлээд source-ийг `/opt/vision_ai_box` руу
оруулна. Build-ийг `vision` хэрэглэгчээр хийх нь runtime эзэмшил/permission-ийг
тааруулна. Дараа нь `/etc/systemd/system/vision-ai-box.service` файл үүсгэнэ။

```ini
[Unit]
Description=Vision AI Box
After=network.target

[Service]
Type=simple
User=vision
SupplementaryGroups=video
WorkingDirectory=/opt/vision_ai_box
Environment=VISION_AI_BOX_PORT=8080
ExecStart=/opt/vision_ai_box/build-usb/bin/vision_ai_box
Restart=on-failure
RestartSec=3
KillSignal=SIGTERM
TimeoutStopSec=30
NoNewPrivileges=true
PrivateTmp=true

[Install]
WantedBy=multi-user.target
```

Unit ကို enable/start လုပ်ပြီး အခြေအနေ/log စစ်ပါ။

```sh
sudo systemctl daemon-reload
sudo systemctl enable --now vision-ai-box
sudo systemctl status vision-ai-box
sudo journalctl -u vision-ai-box -f
```

ပိတ်ရန်/ပြန်စရန် -

```sh
sudo systemctl stop vision-ai-box
sudo systemctl restart vision-ai-box
```

Camera permission မရပါက `/dev/video0` ၏ group ကိုစစ်ပါ။ ပုံမှန်အားဖြင့် `video`
ဖြစ်သော်လည်း vendor image အလိုက်ကွဲနိုင်သည်။ Group မတူလျှင် unit ရှိ
`SupplementaryGroups=video` ကို သင့်လျော်သည့် group ဖြင့်ပြောင်းပါ။

## 6. Network လုံခြုံရေး

Dashboard တွင် login/authentication မရှိသကဲ့သို့ service သည် `0.0.0.0` တွင်
နားထောင်သည်။ **အင်တာနက်သို့ port-forward မလုပ်ပါနှင့်၊ public network ပေါ်တိုက်ရိုက်
မဖွင့်ပါနှင့်။** ယုံကြည်ရသော LAN သာအသုံးပြုပြီး router/firewall ဖြင့် port ကို
ကန့်သတ်ပါ။ UFW သုံးလျှင် SSH ကိုလည်း သုံးနေပါက အရင်ခွင့်ပြုပြီးမှ dashboard port
ဖွင့်ပါ။

```sh
sudo ufw allow OpenSSH       # SSH သုံးလျှင်သာ; remote lockout မဖြစ်စေရန်
sudo ufw allow 8080/tcp
sudo ufw enable
sudo ufw status
```

Network ပေါ်တွင် HTTP ဖြင့်သာပို့သည်။ LAN အပြင်မှဝင်ရန်လိုလျှင် VPN သို့မဟုတ်
သင့်တော်သော TLS/authentication ထည့်ထားသည့် reverse proxy ကိုအသုံးပြုပါ။

## 7. AI plugin များ (လိုအပ်မှသာ)

`plugins/object_detection` (YOLO26) သို့မဟုတ် `plugins/face_detection` (RetinaFace)
build хийхэд ONNX Runtime **ARM64 C/C++ SDK** နှင့် model ဖိုင်ကို target ပေါ်တွင်
သီးခြားရယူထားရမည်။ CMake option သည် ပုံမှန်အားဖြင့် `OFF` ဖြစ်ပြီး model ဖိုင်များကို
Git ထဲမထည့်ထားပါ။

ဥပမာ YOLO26 ကို SDK နှင့် ONNX/labels ဖိုင်များ အဆင်သင့်ရှိမှ -

```sh
cmake -S . -B build-usb -DCMAKE_BUILD_TYPE=Release -DCAMERA=USB \
  -DVISION_BUILD_YOLO26=ON \
  -DONNXRUNTIME_ROOT=/absolute/path/to/onnxruntime-arm64
cmake --build build-usb --parallel 2
```

ONNX Runtime CPU inference သာ project က configure လုပ်ထားသည်။ YOLO26 Large က
ROCK 5B CPU ပေါ်တွင်လေးနိုင်ပြီး live FPS/latency ကို target board နှင့် မိမိ model
ပေါ်တွင်တိုင်းတာပါ။ NPU အတွက် RKNN သို့ပြောင်းခြင်းသည် သီးခြား porting/integration
အလုပ်ဖြစ်ပြီး ဤ build command ဖြင့် မရနိုင်ပါ။

## 8. RealSense ကင်မရာအကြောင်း

USB camera အစား RealSense သုံးလိုပါက SDK သင့်တော်သော architecture ပေါ်တွင်
တင်ဆင်ပြီး `CAMERA=REALSENSE` ဖြင့် build လုပ်ပါ။ CMake သည် installed
`realsense2` package ကိုရှာပြီး၊ မတွေ့ပါက `LIBREALSENSE_DIR` ထဲရှိ `include/`
နှင့် `lib/` ကိုအသုံးပြုနိုင်သည်။ အခြား guide ရှိ
[`docs/REALSENSE_GPU_MM.md`](REALSENSE_GPU_MM.md) သည် x86_64 + NVIDIA CUDA setup
အတွက်ဖြစ်သည်။

**ROCK 5B GPU ကန့်သတ်ချက်:** အဆိုပါ CUDA setup script သည် Linux `x86_64` ကို
လိုအပ်ပြီး၊ ROCK 5B သည် `aarch64`/RK3588 ဖြစ်သောကြောင့် တိုက်ရိုက်မသုံးနိုင်ပါ။
ROCK 5B ပေါ် RealSense camera build လုပ်နိုင်သော်လည်း ONNX Runtime CPU သာ
အသုံးပြုရန်မျှော်လင့်ပါ။ NVIDIA CUDA သို့မဟုတ် RKNN/NPU အတွက် သီးခြား platform
integration လိုအပ်သည်။

## 9. ထုတ်လုပ်မှုအသုံးမပြုမီ စစ်ဆေးရန်

- Power ပြတ်/ပြန်တက်ပြီး service အလိုအလျောက်တက်လာခြင်း။
- Camera ဖြုတ်/ပြန်တပ်ပြီး reconnect ဖြစ်ခြင်း။
- Dashboard နှင့် video stream အခြေအနေ၊ တစ်ချိန်တည်းတွင် client အသစ်ဝင်လာသည့်အခါ
  အရင် client ကို အစားထိုးခြင်း။
- Recording ကို စ/ရပ်ပြီး `media/recorded_videos/` ထဲ file ရောက်ခြင်း။
- `df -h` ဖြင့် recording သိုလှောင်ရန် disk space လုံလောက်ခြင်း၊ board အပူချိန်နှင့်
  CPU/RAM အသုံးပြုမှု လက်ခံနိုင်ခြင်း။
- UFW/router ဖြင့် dashboard ကို ယုံကြည်ရသော LAN အတွင်းသာထားခြင်း။

လက်ရှိ repository မှာ ROCK 5B ပေါ် hardware validation လုပ်ထားသည့် အထောက်အထား
မပါဝင်ပါ။ အထက်ပါအဆင့်များအောင်မြင်ခြင်းသည် target board ပေါ်တွင် camera၊ browser
stream နှင့် ရေရှည်လုပ်ဆောင်မှုအားလုံး အာမခံသည်ဟု မဆိုလိုပါ။
