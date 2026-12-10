#!/bin/sh
# AppImage COMPLETO (portatil): carrega o pacote de ferramentas dentro dele. Na primeira execucao o app
# extrai as ferramentas em ~/.local/share/peanuts (o AppImage e somente leitura) e abre o builder.
# Nao precisa de internet nem de nenhum arquivo ao lado.
set -e
. "$(dirname "$0")/common.sh"
A=$STAGE/complete/AppDir
OUT=$OUTDIR/peanuts-native-complete.AppImage
PKG=$OUTDIR/peanuts-tools.tar.zst
[ -f "$PKG" ] || { echo "falta $PKG (make_appimage.sh e make_tools.sh)"; exit 1; }
[ -x "$A_SRC/builder/nxb" ] || { echo "falta $A_SRC/builder/nxb (builder/build.sh)"; exit 1; }
get_runtime

rm -rf "$STAGE/complete"; mkdir -p "$A/usr/bin" "$A/usr/lib" "$A/usr/share"
cp "$A_SRC/builder/nxb" "$A/usr/bin/nxb"
copy_sdl "$A/usr/lib"
cp "$PKG" "$A/usr/share/peanuts-tools.tar.zst"
# the Lexend font inside nxb (builder/ui_font.h) goes with its licence
mkdir -p "$A/usr/share/doc/peanuts-native" && cp "$A_SRC/builder/LEXEND-OFL.txt" "$A/usr/share/doc/peanuts-native/"

cat > "$A/AppRun" <<'EOF'
#!/bin/sh
# Peanuts Native (completo): as ferramentas vem dentro do AppImage e sao extraidas na primeira execucao.
: "${APPDIR:=$(cd "$(dirname "$0")" && pwd)}"
: "${PEANUTS_ROOT:=${XDG_DATA_HOME:-$HOME/.local/share}/peanuts}"
export PEANUTS_ROOT
export NXB_TOOLS_PKG="$APPDIR/usr/share/peanuts-tools.tar.zst"
export LD_LIBRARY_PATH="$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$APPDIR/usr/bin/nxb" "$@"
EOF
chmod +x "$A/AppRun"

echo "--- AppDir:"
du -sh "$A"
echo "--- squashfs (gzip: o runtime antigo nao le zstd) ---"
rm -f "$STAGE/complete/payload.squashfs"
mksquashfs "$A" "$STAGE/complete/payload.squashfs" -comp gzip -b 256K -noappend -quiet -processors "$(nproc)"
cat "$RUNTIME" "$STAGE/complete/payload.squashfs" > "$OUT"
chmod +x "$OUT"
ls -lh "$OUT"
