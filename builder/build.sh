#!/bin/sh
# Builds nxb with the toolchain's zig (the same compiler as the hosts), else the system's cc.
# nxb.c includes ui.c and steam.c (one compilation unit), and stb_image / stb_image_write from the repo.
set -e
B=$(cd "$(dirname "$0")" && pwd)
. "$B/../host/paths.sh"
ROOT=$(pn_root "$B/build.sh")
STB="$ROOT/peanuts-native/dm/peanuts/third_party/stb"
[ -f "$STB/stb_image.h" ] || { echo "nxb: no stb_image.h in $STB"; exit 1; }
ZIG=$(pn_zig "$ROOT/peanuts-port" || true)
cd "$B"
if [ -n "$ZIG" ] && [ -x "$ZIG" ]; then
    "$ZIG" cc -target aarch64-linux-gnu -O2 -I"$STB" -o nxb nxb.c -ldl -lm
else
    echo "nxb: no zig (host/setup_tools.sh installs it): building with cc"
    cc -O2 -I"$STB" -o nxb nxb.c -ldl -lm
fi
echo "nxb OK: $(wc -c < nxb) bytes"
