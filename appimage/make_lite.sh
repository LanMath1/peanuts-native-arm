#!/bin/sh
# AppImage LEVE: so o app (nxb). Na primeira execucao o proprio app baixa/instala as ferramentas
# (peanuts-tools.tar.zst) em ~/.local/share/peanuts, com tela de progresso.
set -e
W=/var/home/armada/Workspace
A=$W/appimage-lite/AppDir
OUT=$W/peanuts-native-lite.AppImage
R=$W/appimage/runtime-aarch64

rm -rf "$W/appimage-lite"; mkdir -p "$A/usr/bin" "$A/usr/lib"
cp "$W/peanuts-builder/nxb" "$A/usr/bin/nxb"
for so in /usr/lib64/libSDL2-2.0.so.0 /usr/lib64/libSDL2_ttf-2.0.so.0; do [ -f "$so" ] && cp "$so" "$A/usr/lib/"; done

cat > "$A/AppRun" <<'EOF'
#!/bin/sh
# Peanuts Native (leve): o nxb baixa e instala as ferramentas na primeira execucao.
: "${APPDIR:=$(cd "$(dirname "$0")" && pwd)}"
: "${PEANUTS_ROOT:=${XDG_DATA_HOME:-$HOME/.local/share}/peanuts}"
export LD_LIBRARY_PATH="$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$APPDIR/usr/bin/nxb" "$@"
EOF
chmod +x "$A/AppRun"

echo "--- AppDir:"
du -sh "$A"
echo "--- squashfs (gzip: o runtime antigo nao le zstd) ---"
rm -f "$W/appimage-lite/payload.squashfs"
mksquashfs "$A" "$W/appimage-lite/payload.squashfs" -comp gzip -b 256K -noappend -quiet
cat "$R" "$W/appimage-lite/payload.squashfs" > "$OUT"
chmod +x "$OUT"
ls -lh "$OUT"
