#!/bin/sh
# The TotK motion library (docs/totk-upscale.md, phase 3): every vertex shader translated again with last frame position by a separate translator.
# Usage: build_motion_lib.sh <game work folder>/android-shaders <peanuts root> <output folder>
#   <peanuts root> holds peanuts-native (patched) and peanuts-port (toolchain, dotnet, env, spirv-val); motion-native is made beside them once:
#   a copy of peanuts-native with translator.patch, its own dmsh_xlate_bin built from it, its lock and version headers rewritten (its versions are its own:
#   the shader chain of the installed tools and of every other game is untouched). The host reads the result through DM_VK_MOTION_LIB=<output>/v-*/dmsh_vk.lib
set -e
W="$1"; R="$2"; O="$3"; H=$(cd "$(dirname "$0")" && pwd)
[ -d "$W/pkg" ] && [ -d "$R/peanuts-native" ] && [ -n "$O" ] || { echo "usage: build_motion_lib.sh <android-shaders> <peanuts root> <out>"; exit 2; }
export DOTNET_ROOT="$R/peanuts-port/dotnet" PATH="$R/peanuts-port/dotnet:$PATH" DOTNET_CLI_TELEMETRY_OPTOUT=1 MSBuildEnableWorkloadResolver=false
P="$R/peanuts-port/env/bin/python"; M="$R/motion-native"
if [ ! -f "$M/.motion-ready" ]; then
    rm -rf "$M"; cp -a "$R/peanuts-native" "$M"; (cd "$M" && git apply -p1 --whitespace=nowarn "$H/translator.patch")
    (cd "$M/dm/gfx/tools/dmsh_xlate" && dotnet build -c Release -o "$M/xlbin" >/dev/null)
    cp "$M/xlbin/dmsh_xlate.dll" "$M/xlbin/Ryujinx.Graphics.Shader.dll" "$M/xlbin/Ryujinx.Common.dll" "$M/dm/gfx/tools/dmsh_xlate_bin/"
    (cd "$M/dm/gfx/tools" && "$P" tool_lock.py --update-lock && "$P" dmsh_chain.py --header && DM_GAME=0100F2C0115B6000 "$P" vk_android_build.py --header) >/dev/null
    touch "$M/.motion-ready"
fi
awk -F"\t" "\$3==\"vertex\"{print \$4}" "$W/shader_map.tsv" | sort -u > "$O.keys"
mkdir -p "$O" "$O.work"
cd "$M/dm/gfx/tools"
DMSH_XLATE_MOTION_ALL=1 DM_GAME=0100F2C0115B6000 SPIRV_VAL="$R/peanuts-port/bin/spirv-val" DMSH_VK_REQUIRE_ALL=0 J="${J:-8}" WORK="$O.work" DMSH_VK_PROGRESS="$O.progress.json" \
    "$P" vk_android_build.py --target vulkan "$W/pkg" "$O" $(cat "$O.keys")
