#!/bin/sh
# Links the Linux nxhost:  GEN=<generated profile headers> OUT=<binary> OBJ=<object folder> [GENERIC=1] [J=<jobs>] sh link7.sh
# Compiled with zig cc for aarch64-linux-gnu, so the binary depends only on glibc and runs on every distribution.
# The files compile J at a time (default: every core; zig's own cache keeps the objects whose source and flags did not change, the third-party libraries
# above all). GENERIC=1 builds the generic host (DM_RUNTIME_PROFILE: one binary for every game, which reads the game's profile from DM_PROFILE_PATH at
# start, engine/peanuts/profile); GEN then holds the stand-in headers build_host.sh writes for it.
H=$(cd "$(dirname "$0")" && pwd)
. "$H/paths.sh"
ROOT=$(pn_root "$0"); R="$ROOT/peanuts-native"; W="$ROOT/peanuts-port"
ZIG=$(pn_zig "$W")
[ -n "$ZIG" ] && [ -x "$ZIG" ] || { echo "link7: zig not found (run host/setup_tools.sh)"; exit 1; }
PY=$(pn_python "$W")
[ -d "$W/third_party/zlib" ] || { echo "link7: no zlib source in $W/third_party/zlib (run host/setup_tools.sh)"; exit 1; }
O=${OBJ:-$W/obj}; L=$O/link.log
INC="-I${GEN:-$W/gen} -Iengine/gfx/nvn/include -Ithird_party/vulkan-headers/include -Iengine/host -Iengine/peanuts -Iengine/peanuts/import -Iengine/peanuts/rt -Ithird_party/libvpx -Ithird_party/libvpx/config -Ithird_party/dav1d/include -Ithird_party/stb_vorbis -Ithird_party/zstd -Iengine/host/plat/linux_include -I$W/third_party/zlib"
DEF="-D_GNU_SOURCE -DDM_VK_REPLAY=1 -DDM_NUP_ZSTD -DDM_NSP_DIRECT -DNX_COOP_VENDOR=0"
EXTRA=""
if [ "${GENERIC:-0}" = 1 ]; then INC="$INC -Iengine/peanuts/profile"; DEF="$DEF -DDM_RUNTIME_PROFILE"; EXTRA="engine/peanuts/profile/profile_rt.c"; fi
J=${J:-$(nproc 2>/dev/null || echo 4)}
D=third_party/dav1d
cd "$R" || exit 1
rm -rf "$O"; mkdir -p "$O/asm" "$O/zlib" "$O/vpx" "$O/log"
: > "$L"

# One compile: <kind> <source> <object>, its messages in log/<object name>.log (gathered into link.log in order afterwards)
CC1="$O/cc1.sh"
cat > "$CC1" <<'EOF'
#!/bin/sh
k=$1; f=$2; o=$3; l="$LOGD/$(basename "$o").log"
case $k in
  host)  "$ZIG" cc -target aarch64-linux-gnu -O1 -c "$f" -o "$o" $INC $DEF 2>"$l" || echo "FALHOU: $f" | tee -a "$l" ;;
  vpx)   "$ZIG" cc -target aarch64-linux-gnu -O2 -w -c "$f" -o "$o" -Ithird_party/libvpx -Ithird_party/libvpx/config -D_GNU_SOURCE 2>"$l" ;;
  zlib)  "$ZIG" cc -target aarch64-linux-gnu -O2 -w -c "$f" -o "$o" -I"$W/third_party/zlib" -DZ_HAVE_UNISTD_H 2>"$l" ;;
  dav1d) "$ZIG" cc -target aarch64-linux-gnu -O2 -w -c "$f" -o "$o" -I$D -I$D/include -I$D/config -Iapp/host/dav1d_config -D_GNU_SOURCE 2>"$l" ;;
  zstd)  "$ZIG" cc -target aarch64-linux-gnu -O2 -w -c "$f" -o "$o" -D_GNU_SOURCE 2>"$l" ;;
  asm)   "$ZIG" cc -target aarch64-linux-gnu -c "$f" -o "$o" $INC 2>"$l" || echo "ASM FALHOU: $f" | tee -a "$l" ;;
esac
exit 0
EOF
export ZIG INC DEF W D LOGD="$O/log"

# the jobs, the host's own files first (the longest); NUL-separated so no path is split
JOBS="$O/jobs"; : > "$JOBS"
job() { printf '%s\0%s\0%s\0' "$1" "$2" "$3" >> "$JOBS"; }
for f in engine/host/*.c engine/host/plat/plat_linux.c engine/host/plat/front_linux.c engine/host/plat/front_x11.c engine/host/plat/menu_linux.c engine/host/plat/input_linux.c engine/host/plat/android_api_linux.c engine/host/plat/movie_avc_linux.c engine/host/plat/aac_linux.c engine/host/plat/peanuts_rt_linux.c engine/gfx/*.c engine/gfx/nvn/*.c engine/gfx/tex/*.c engine/gfx/vk_android/*.c engine/peanuts/*.c engine/peanuts/import/*.c $EXTRA; do
  # vka_guest.c: a game's own Vulkan on Android's loader and its surface (android_api_linux.c vka_guest_enabled answers 0)
  # vka_gl.c: the Android EGL / GLES forwarding (AHardwareBuffers); on Linux hle_nvn.c's weak nvn_gl_* answer instead
  case "$f" in */hle_movie_avc.c|*/plat_android.c|*_jni.c|*/nximport_cli.c|*/vka_gl.c|*/vka_guest.c) continue;; esac
  job host "$f" "$O/$(echo "$f" | tr '/' '_').o"
done
for f in $(find third_party/libvpx -name '*.c'); do job vpx "$f" "$O/vpx/$(echo "$f" | tr '/' '_').o"; done
for f in "$W"/third_party/zlib/*.c; do job zlib "$f" "$O/zlib/$(basename "$f").o"; done
for f in $D/src/*.c $D/config/tmpl/*.c $D/src/arm/cpu.c; do
  case "$f" in *_tmpl.c) continue;; esac
  [ -f "$f" ] || continue
  job dav1d "$f" "$O/dav1d_$(echo "$f" | tr '/' '_').o"
done
job zstd third_party/zstd/zstddeclib.c "$O/zstddeclib.o"
"$PY" app/host/macho_asm_to_elf.py engine/host/entry.S "$O/asm/entry.S" >>"$L" 2>&1
"$PY" app/host/macho_asm_to_elf.py engine/gfx/nvn/nvn_entry.S "$O/asm/nvn_entry.S" >>"$L" 2>&1
"$PY" app/host/macho_asm_to_elf.py engine/gfx/nvn/nvn_thunks.S "$O/asm/nvn_thunks.S" >>"$L" 2>&1
for s in "$O"/asm/*.S; do job asm "$s" "${s%.S}.o"; done

xargs -0 -n 3 -P "$J" sh "$CC1" < "$JOBS" | tee -a "$L.fail"
for l in "$O"/log/*.log; do [ -s "$l" ] && cat "$l" >> "$L"; done
[ -f "$L.fail" ] && cat "$L.fail" >> "$L" && rm -f "$L.fail"

if "$ZIG" cc -target aarch64-linux-gnu -O1 -o "${OUT:-$W/nxhost}" "$O"/*.o "$O"/asm/*.o "$O"/zlib/*.o "$O"/vpx/*.o -lpthread -ldl -lm 2>>"$L"; then echo "LINK OK" | tee -a "$L"; else echo "LINK FALHOU" | tee -a "$L"; RC=1; fi
grep -oE 'undefined symbol: [A-Za-z_0-9]+' "$L" | sed 's/undefined symbol: //' | sort -u | tee -a "$L" | head -20
echo "total indefinidos: $(grep -c 'undefined symbol' "$L")"
exit ${RC:-0}
