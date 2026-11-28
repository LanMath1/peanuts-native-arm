#!/bin/sh
set -e
cd /var/home/armada/Workspace/peanuts-builder || exit 1
ZIG=$(cat /var/home/armada/Workspace/peanuts-port/zig.path)
"$ZIG" cc -target aarch64-linux-gnu -O2 -o nxb nxb.c -ldl
echo "nxb OK: $(ls -l nxb | awk '{print $5}') bytes"
