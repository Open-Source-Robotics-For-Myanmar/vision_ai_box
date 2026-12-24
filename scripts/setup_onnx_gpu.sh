#!/usr/bin/env bash
# User-local CUDA 12 / cuDNN 9 runtime for the native C++ app (Linux x86_64).
set -euo pipefail
ORT_VERSION=1.23.2
SETUP_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
GPU_ENV="${VISION_GPU_ENV:-$HOME/.local/share/vision-ai-box/gpu-env}"
GPU_SDK="${VISION_GPU_SDK:-$HOME/.local/onnxruntime-gpu/$ORT_VERSION}"
[[ "$(uname -m)" == x86_64 ]] || { echo 'This setup script requires Linux x86_64.' >&2; exit 1; }
python3 -m venv "$GPU_ENV"
"$GPU_ENV/bin/python" -m pip install -r "$SETUP_DIR/requirements-gpu.txt"
mkdir -p "$GPU_SDK/include" "$GPU_SDK/lib"
# Pinned upstream headers, served through the jsDelivr GitHub mirror.
HEADER_BASE="${VISION_ORT_HEADER_BASE:-https://cdn.jsdelivr.net/gh/microsoft/onnxruntime@v$ORT_VERSION/include/onnxruntime/core/session}"
for header in onnxruntime_c_api.h onnxruntime_cxx_api.h onnxruntime_cxx_inline.h \
              onnxruntime_float16.h onnxruntime_ep_c_api.h; do
  curl -fL --retry 3 --retry-all-errors --connect-timeout 20 \
    -o "$GPU_SDK/include/$header" "$HEADER_BASE/$header"
done
"$GPU_ENV/bin/python" - "$GPU_SDK" <<'PY'
from pathlib import Path
import site, sys
sdk = Path(sys.argv[1])
roots = [Path(path) / 'onnxruntime/capi' for path in site.getsitepackages()]
root = next(path for path in roots if path.is_dir())
for library in root.glob('libonnxruntime*.so*'):
    target = sdk / 'lib' / library.name
    if target.is_symlink(): target.unlink()
    if target.exists(): raise SystemExit(f'Refusing to overwrite {target}')
    target.symlink_to(library)
for alias in ['libonnxruntime.so', 'libonnxruntime.so.1']:
    link = sdk / 'lib' / alias
    if link.is_symlink(): link.unlink()
    if link.exists(): raise SystemExit(f'Refusing to overwrite {link}')
    link.symlink_to(root / 'libonnxruntime.so.1.23.2')
PY
printf 'GPU SDK ready: %s\n' "$GPU_SDK"
