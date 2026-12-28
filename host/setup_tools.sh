#!/bin/sh
# Prepares the build toolchain in <root>/peanuts-port on any aarch64 distribution, without root:
#   toolchain/zig-*   the C compiler of the hosts and of nxb (zig cc, glibc target: the binaries run on every
#                     distribution), and bin/ wrappers (cc, gcc, g++, c++, ar, ranlib) that call it
#   env/              Python 3.14 venv (system site packages) with capstone, lz4 and zbic for the packer
#   third_party/zlib  zlib's source (the host compiles it in), and zlib-install/ (zlib for the importer)
#   bin/ninja, cmake  the system's when it has them, else a ninja from pip and the cmake release
#   dotnet/           only when no .NET SDK 10 is found (~/.dotnet, DOTNET_ROOT, PATH)
# Usage: sh host/setup_tools.sh [root]   (root: PEANUTS_ROOT, else the checkout's workspace, else ~/.local/share/peanuts)
# Run it again at any time: what is there already is kept.
set -u
H=$(cd "$(dirname "$0")" && pwd)
. "$H/paths.sh"
[ -n "${1:-}" ] && PEANUTS_ROOT=$1
ROOT=$(pn_root "$0"); W="$ROOT/peanuts-port"

ZIG_VER=0.17.1
DOTNET_VER=10.0.404
CMAKE_VER=3.31.6
ZLIB_VER=1.3.1

log() { echo "[$(date +%T)] $*"; }
fail() { echo "[RED] setup: $*"; exit 1; }
fetch() { curl -fL --retry 2 -o "$2" "$1" || wget -O "$2" "$1"; }

[ "$(uname -m)" = aarch64 ] || fail "this toolchain is for aarch64 (this machine is $(uname -m))"
mkdir -p "$W/bin" "$W/toolchain" "$W/third_party" || fail "cannot write $W"
log "root $ROOT"

log "1/6 zig $ZIG_VER"
Z="$W/toolchain/zig-aarch64-linux-$ZIG_VER/zig"
if [ ! -x "$Z" ]; then
    fetch "https://ziglang.org/download/$ZIG_VER/zig-aarch64-linux-$ZIG_VER.tar.xz" "$W/toolchain/zig.tar.xz" || fail "zig download"
    tar -xJf "$W/toolchain/zig.tar.xz" -C "$W/toolchain" || fail "zig extract"
    rm -f "$W/toolchain/zig.tar.xz"
fi
"$Z" version || fail "zig does not run"
# wrappers find zig relative to themselves, so the folder can move. They always pass the target: without one zig cc
# compiles for the CPU model it detects, and on a Snapdragon 8 Gen 2 (Cortex-X3/A715/A510) that model has SVE/SVE2,
# which the SoC has turned off (no "sve" in /proc/cpuinfo): the importer died with SIGILL in its AES-CTR and zstd
# code. -target aarch64-linux-gnu is the generic ARMv8 baseline link7.sh builds nxhost with; the importer still takes
# the ARMv8 AES/SHA instructions, which it picks at run time (getauxval)
for t in cc gcc clang; do
    printf '#!/bin/sh\nexec "$(dirname "$0")/../toolchain/zig-aarch64-linux-%s/zig" cc -target aarch64-linux-gnu "$@"\n' "$ZIG_VER" > "$W/bin/$t"
done
for t in g++ c++ clang++; do
    printf '#!/bin/sh\nexec "$(dirname "$0")/../toolchain/zig-aarch64-linux-%s/zig" c++ -target aarch64-linux-gnu "$@"\n' "$ZIG_VER" > "$W/bin/$t"
done
# what an older setup built with the CPU-model target is built again
if [ -f "$W/zlib-install/lib/libz.a" ] && ! grep -q 'target-v2' "$W/setup.txt" 2>/dev/null; then
    rm -rf "$W/zlib-build" "$W/zlib-install"
    R0="$ROOT/peanuts-native/.build/nximport"
    [ -d "$R0" ] && rm -rf "$R0" && echo "importer build removed (rebuilt by the next build)"
fi
for t in ar ranlib; do
    printf '#!/bin/sh\nexec "$(dirname "$0")/../toolchain/zig-aarch64-linux-%s/zig" %s "$@"\n' "$ZIG_VER" "$t" > "$W/bin/$t"
done
chmod +x "$W/bin/cc" "$W/bin/gcc" "$W/bin/clang" "$W/bin/g++" "$W/bin/c++" "$W/bin/clang++" "$W/bin/ar" "$W/bin/ranlib"
printf '%s\n' "$Z" > "$W/zig.path"

log "2/6 python 3.14 env (capstone, lz4, zbic)"
if [ -f "$W/env/own-python" ]; then :   # the package's own Python (appimage/make_python.sh), its modules in it
else
if [ ! -x "$W/env/bin/python" ]; then
    PY=$(command -v python3.14 || command -v python3) || fail "no python3"
    "$PY" -c 'import sys; sys.exit(0 if sys.version_info >= (3, 14) else 1)' || fail "Python 3.14 or later is needed ($PY is $("$PY" --version))"
    "$PY" -m venv --system-site-packages "$W/env" || fail "venv"
fi
"$W/env/bin/python" -m pip install --quiet --upgrade pip 2>&1 | tail -1
"$W/env/bin/python" -m pip install --quiet capstone lz4 2>&1 | tail -2
"$W/env/bin/python" -m pip install --quiet zbic==1.0.1.post1 2>&1 | tail -3
fi
"$W/env/bin/python" -c "import capstone, lz4, zbic; print('capstone', capstone.__version__, '| lz4', lz4.__version__, '| zbic ok')" || fail "python modules"

log "3/6 ninja and cmake"
if [ ! -x "$W/bin/ninja" ]; then
    if command -v ninja >/dev/null; then ln -sf "$(command -v ninja)" "$W/bin/ninja"
    else "$W/env/bin/python" -m pip install --quiet ninja && ln -sf "$W/env/bin/ninja" "$W/bin/ninja"; fi
fi
"$W/bin/ninja" --version || fail "ninja"
CMAKE=$(command -v cmake || true)
if [ -z "$CMAKE" ]; then
    if [ ! -x "$W/cmake/bin/cmake" ]; then
        fetch "https://github.com/Kitware/CMake/releases/download/v$CMAKE_VER/cmake-$CMAKE_VER-linux-aarch64.tar.gz" "$W/cmake.tgz" || fail "cmake download"
        tar -xzf "$W/cmake.tgz" -C "$W" && mv "$W/cmake-$CMAKE_VER-linux-aarch64" "$W/cmake" && rm -f "$W/cmake.tgz"
    fi
    CMAKE="$W/cmake/bin/cmake"
fi
"$CMAKE" --version | head -1

log "4/6 .NET SDK 10"
DN=""
for d in "$W/dotnet/dotnet" "${DOTNET_ROOT:+$DOTNET_ROOT/dotnet}" "$HOME/.dotnet/dotnet" "$(command -v dotnet || true)"; do
    [ -n "$d" ] && [ -x "$d" ] && "$d" --list-sdks 2>/dev/null | grep -q '^10\.' && { DN=$d; break; }
done
if [ -z "$DN" ]; then
    fetch "https://builds.dotnet.microsoft.com/dotnet/Sdk/$DOTNET_VER/dotnet-sdk-$DOTNET_VER-linux-arm64.tar.gz" "$W/dotnet.tgz" || fail "dotnet download"
    mkdir -p "$W/dotnet" && tar -xzf "$W/dotnet.tgz" -C "$W/dotnet" && rm -f "$W/dotnet.tgz"
    DN="$W/dotnet/dotnet"
fi
echo "dotnet $DN: $("$DN" --version)"

log "5/6 zlib $ZLIB_VER source"
if [ ! -f "$W/third_party/zlib/zlib.h" ]; then
    fetch "https://github.com/madler/zlib/releases/download/v$ZLIB_VER/zlib-$ZLIB_VER.tar.gz" "$W/zlib.tgz" || fail "zlib download"
    tar -xzf "$W/zlib.tgz" -C "$W/third_party" && rm -rf "$W/third_party/zlib" && mv "$W/third_party/zlib-$ZLIB_VER" "$W/third_party/zlib" && rm -f "$W/zlib.tgz"
fi

log "6/6 zlib for the importer (zig cc)"
if [ ! -f "$W/zlib-install/lib/libz.a" ]; then
    rm -rf "$W/zlib-build"
    "$CMAKE" -S "$W/third_party/zlib" -B "$W/zlib-build" -G Ninja \
        -DCMAKE_MAKE_PROGRAM="$W/bin/ninja" -DCMAKE_C_COMPILER="$W/bin/gcc" \
        -DCMAKE_AR="$W/bin/ar" -DCMAKE_RANLIB="$W/bin/ranlib" \
        -DCMAKE_INSTALL_PREFIX="$W/zlib-install" -DCMAKE_BUILD_TYPE=Release > "$W/zlib-cmake.log" 2>&1 \
        && "$W/bin/ninja" -C "$W/zlib-build" >> "$W/zlib-cmake.log" 2>&1 \
        && "$W/bin/ninja" -C "$W/zlib-build" install >> "$W/zlib-cmake.log" 2>&1 \
        || { tail -8 "$W/zlib-cmake.log"; fail "zlib build (log $W/zlib-cmake.log)"; }
fi
# zlib's CMake renames the source tree's zconf.h to zconf.h.included when it builds out of tree; link7.sh compiles
# zlib from that source and needs it back
Z3="$W/third_party/zlib"
[ -f "$Z3/zconf.h" ] || { [ -f "$Z3/zconf.h.included" ] && cp "$Z3/zconf.h.included" "$Z3/zconf.h"; }
[ -f "$Z3/zconf.h" ] || fail "no zconf.h in $Z3"
ls -l "$W/zlib-install/lib/libz.a"

printf 'wrappers=target-v2\nzig=%s\ndotnet=%s\ncmake=%s\npython=%s\n' "$ZIG_VER" "$("$DN" --version)" "$("$CMAKE" --version | head -1)" "$("$W/env/bin/python" --version)" > "$W/setup.txt"
log "ok: $W"
