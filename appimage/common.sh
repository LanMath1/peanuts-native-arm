# Sourced by the make_*.sh beside it: the paths of an AppImage build, found on any distribution.
#   A_SRC   this checkout (builder/, host/, appimage/)
#   ROOT    the Peanuts root (peanuts-native/, peanuts-port/): PEANUTS_ROOT or the workspace above the checkout
#   OUTDIR  where the AppImages and peanuts-tools.tar.zst go: OUTDIR, else ROOT
#   STAGE   scratch folders of the AppImage builds: <OUTDIR>/appimage-build
A_SRC=$(cd "$(dirname "$0")/.." && pwd)
. "$A_SRC/host/paths.sh"
ROOT=$(pn_root "$A_SRC/host/paths.sh")
OUTDIR=${OUTDIR:-$ROOT}
STAGE="$OUTDIR/appimage-build"
RUNTIME="$STAGE/runtime-aarch64"

# copies SDL2 and SDL2_ttf from wherever this distribution keeps them (/usr/lib64 on Fedora, /usr/lib on Arch)
copy_sdl() {
    for so in libSDL2-2.0.so.0 libSDL2_ttf-2.0.so.0; do
        p=$(ldconfig -p 2>/dev/null | awk -v n="$so" '$1 == n && /AArch64|aarch64/ {print $NF; exit}')
        [ -n "$p" ] || p=$(ldconfig -p 2>/dev/null | awk -v n="$so" '$1 == n {print $NF; exit}')
        if [ -n "$p" ] && [ -f "$p" ]; then cp -L "$p" "$1/$so"; else echo "aviso: $so nao encontrado (o AppImage usara o do sistema)"; fi
    done
}

get_runtime() {
    mkdir -p "$STAGE"
    if [ ! -s "$RUNTIME" ]; then
        curl -L --fail -o "$RUNTIME" https://github.com/AppImage/AppImageKit/releases/download/continuous/runtime-aarch64
    fi
    chmod +x "$RUNTIME"
}
