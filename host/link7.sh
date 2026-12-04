#!/bin/sh
# Links the Linux nxhost:  GEN=<generated profile headers> OUT=<binary> OBJ=<object folder> sh link7.sh
# Compiled with zig cc for aarch64-linux-gnu, so the binary depends only on glibc and runs on every distribution.
H=$(cd "$(dirname "$0")" && pwd)
. "$H/paths.sh"
ROOT=$(pn_root "$0"); R="$ROOT/peanuts-native"; W="$ROOT/peanuts-port"
ZIG=$(pn_zig "$W")
[ -n "$ZIG" ] && [ -x "$ZIG" ] || { echo "link7: zig not found (run host/setup_tools.sh)"; exit 1; }
PY=$(pn_python "$W")
[ -d "$W/third_party/zlib" ] || { echo "link7: no zlib source in $W/third_party/zlib (run host/setup_tools.sh)"; exit 1; }
O=${OBJ:-$W/obj}; L=$O/link.log
INC="-I${GEN:-$W/gen} -Idm/gfx/nvn/include -Idm/third_party/vulkan-headers/include -Idm/host -Idm/peanuts -Idm/peanuts/import -Idm/peanuts/rt -Idm/third_party/libvpx -Idm/third_party/libvpx/config -Idm/third_party/dav1d/include -Idm/third_party/stb_vorbis -Idm/third_party/zstd -Idm/host/plat/linux_include -I$W/third_party/zlib"
DEF="-D_GNU_SOURCE -DDM_VK_REPLAY=1 -DDM_NUP_ZSTD -DDM_NSP_DIRECT -DNX_COOP_VENDOR=0"
cd "$R" || exit 1
rm -rf "$O"; mkdir -p "$O/asm" "$O/zlib" "$O/vpx"
: > "$L"
for f in dm/host/*.c dm/host/plat/plat_linux.c dm/host/plat/front_linux.c dm/host/plat/front_x11.c dm/host/plat/menu_linux.c dm/host/plat/input_linux.c dm/host/plat/android_api_linux.c dm/host/plat/movie_avc_linux.c dm/host/plat/aac_linux.c dm/host/plat/peanuts_rt_linux.c dm/gfx/*.c dm/gfx/nvn/*.c dm/gfx/tex/*.c dm/gfx/vk_android/*.c dm/peanuts/*.c dm/peanuts/import/*.c; do
  # vka_gl.c: the Android EGL / GLES forwarding (AHardwareBuffers); on Linux hle_nvn.c's weak nvn_gl_* answer instead
  case "$f" in */hle_movie_avc.c|*/plat_android.c|*_jni.c|*/nximport_cli.c|*/vka_gl.c) continue;; esac
  "$ZIG" cc -target aarch64-linux-gnu -O1 -c "$f" -o "$O/$(echo "$f" | tr '/' '_').o" $INC $DEF 2>>"$L" || echo "FALHOU: $f" | tee -a "$L"
done
for f in $(find dm/third_party/libvpx -name '*.c'); do
  "$ZIG" cc -target aarch64-linux-gnu -O2 -w -c "$f" -o "$O/vpx/$(echo "$f" | tr '/' '_').o" -Idm/third_party/libvpx -Idm/third_party/libvpx/config -D_GNU_SOURCE 2>>"$L"
done
for f in "$W"/third_party/zlib/*.c; do
  "$ZIG" cc -target aarch64-linux-gnu -O2 -w -c "$f" -o "$O/zlib/$(basename "$f").o" -I"$W/third_party/zlib" -DZ_HAVE_UNISTD_H 2>>"$L"
done
D=dm/third_party/dav1d
for f in $D/src/*.c $D/config/tmpl/*.c $D/src/arm/cpu.c; do
  case "$f" in *_tmpl.c) continue;; esac
  [ -f "$f" ] || continue
  "$ZIG" cc -target aarch64-linux-gnu -O2 -w -c "$f" -o "$O/dav1d_$(echo "$f" | tr '/' '_').o" -I$D -I$D/include -I$D/config -Iandroid/host/dav1d_config -D_GNU_SOURCE 2>>"$L"
done
"$ZIG" cc -target aarch64-linux-gnu -O2 -w -c dm/third_party/zstd/zstddeclib.c -o "$O/zstddeclib.o" -D_GNU_SOURCE 2>>"$L"
"$PY" android/host/macho_asm_to_elf.py dm/host/entry.S "$O/asm/entry.S" >>"$L" 2>&1
"$PY" android/host/macho_asm_to_elf.py dm/gfx/nvn/nvn_entry.S "$O/asm/nvn_entry.S" >>"$L" 2>&1
"$PY" android/host/macho_asm_to_elf.py dm/gfx/nvn/nvn_thunks.S "$O/asm/nvn_thunks.S" >>"$L" 2>&1
for s in "$O"/asm/*.S; do "$ZIG" cc -target aarch64-linux-gnu -c "$s" -o "${s%.S}.o" $INC 2>>"$L" || echo "ASM FALHOU: $s" | tee -a "$L"; done
if "$ZIG" cc -target aarch64-linux-gnu -O1 -o "${OUT:-$W/nxhost}" "$O"/*.o "$O"/asm/*.o "$O"/zlib/*.o "$O"/vpx/*.o -lpthread -ldl -lm 2>>"$L"; then echo "LINK OK" | tee -a "$L"; else echo "LINK FALHOU" | tee -a "$L"; RC=1; fi
grep -oE 'undefined symbol: [A-Za-z_0-9]+' "$L" | sed 's/undefined symbol: //' | sort -u | tee -a "$L" | head -20
echo "total indefinidos: $(grep -c 'undefined symbol' "$L")"
exit ${RC:-0}
