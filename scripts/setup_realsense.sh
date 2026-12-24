#!/usr/bin/env bash
# Install a headless RealSense SDK in the current user's directory.
set -euo pipefail
RS_VERSION=2.58.1
RS_WORK="${VISION_RS_WORK:-$HOME/.local/share/vision-ai-box/librealsense}"
RS_PREFIX="${LIBREALSENSE_DIR:-$HOME/.local/librealsense/$RS_VERSION}"
mkdir -p "$RS_WORK/src" "$RS_PREFIX/share/librealsense2"
curl -fL --retry 3 --retry-all-errors -o "$RS_WORK/source.tgz" \
  "https://github.com/realsenseai/librealsense/archive/refs/tags/v$RS_VERSION.tar.gz"
tar -xzf "$RS_WORK/source.tgz" --strip-components=1 -C "$RS_WORK/src"
# This prefix is user-local; the launcher sets library paths. No system
# ldconfig cache update is needed (upstream otherwise invokes it at install).
python3 - "$RS_WORK/src/CMake/install_config.cmake" <<'PY_LOCAL'
from pathlib import Path
import sys
path = Path(sys.argv[1])
path.write_text(path.read_text().replace(
    'install(CODE "execute_process(COMMAND ldconfig)")',
    '# User-local installation: no system ldconfig update.'))
PY_LOCAL
cmake -S "$RS_WORK/src" -B "$RS_WORK/build" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$RS_PREFIX" \
  -DBUILD_EXAMPLES=OFF -DBUILD_GRAPHICAL_EXAMPLES=OFF -DBUILD_GLSL_EXTENSIONS=OFF \
  -DBUILD_TOOLS=ON -DBUILD_UNIT_TESTS=OFF -DBUILD_WITH_DDS=OFF -DBUILD_ROSBAG2=OFF \
  -DCHECK_FOR_UPDATES=OFF -DFORCE_RSUSB_BACKEND=ON
cmake --build "$RS_WORK/build" --parallel "${JOBS:-4}"
cmake --install "$RS_WORK/build"
install -m 644 "$RS_WORK/src/config/99-realsense-libusb.rules" \
  "$RS_PREFIX/share/librealsense2/99-realsense-libusb.rules"
printf 'RealSense SDK ready: %s\nNext: ./scripts/setup_realsense_permissions.sh\n' "$RS_PREFIX"
