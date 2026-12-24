#!/usr/bin/env bash
# Install the upstream RealSense USB permission rules. Run in your terminal.
set -euo pipefail
RS_PREFIX="${LIBREALSENSE_DIR:-$HOME/.local/librealsense/2.58.1}"
RULES="$RS_PREFIX/share/librealsense2/99-realsense-libusb.rules"
[[ -f "$RULES" ]] || { echo 'Run scripts/setup_realsense.sh first.' >&2; exit 1; }
sudo install -m 644 "$RULES" /etc/udev/rules.d/99-realsense-libusb.rules
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=usb
printf 'Unplug and reconnect the RealSense camera, then run ./run-realsense-gpu\n'
