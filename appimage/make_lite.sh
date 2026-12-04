#!/bin/sh
# AppImage LEVE: so o app (nxb). Na primeira execucao o proprio app baixa/instala as ferramentas
# (peanuts-tools.tar.zst) em ~/.local/share/peanuts, com tela de progresso.
set -e
. "$(dirname "$0")/common.sh"
A=$STAGE/lite/AppDir
OUT=$OUTDIR/peanuts-native-lite.AppImage
[ -x "$A_SRC/builder/nxb" ] || { echo "falta $A_SRC/builder/nxb (builder/build.sh)"; exit 1; }
get_runtime

rm -rf "$STAGE/lite"; mkdir -p "$A/usr/bin" "$A/usr/lib"
cp "$A_SRC/builder/nxb" "$A/usr/bin/nxb"
copy_sdl "$A/usr/lib"

cat > "$A/AppRun" <<'EOF'
#!/bin/sh
# Peanuts Native (leve): o nxb baixa e instala as ferramentas na primeira execucao.
: "${APPDIR:=$(cd "$(dirname "$0")" && pwd)}"
: "${PEANUTS_ROOT:=${XDG_DATA_HOME:-$HOME/.local/share}/peanuts}"
export PEANUTS_ROOT
export LD_LIBRARY_PATH="$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$APPDIR/usr/bin/nxb" "$@"
EOF
chmod +x "$A/AppRun"

echo "--- AppDir:"
du -sh "$A"
echo "--- squashfs (gzip: o runtime antigo nao le zstd) ---"
rm -f "$STAGE/lite/payload.squashfs"
mksquashfs "$A" "$STAGE/lite/payload.squashfs" -comp gzip -b 256K -noappend -quiet
cat "$RUNTIME" "$STAGE/lite/payload.squashfs" > "$OUT"
chmod +x "$OUT"
ls -lh "$OUT"
