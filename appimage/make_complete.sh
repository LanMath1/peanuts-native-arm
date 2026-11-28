#!/bin/sh
# AppImage COMPLETO (portatil): carrega o pacote de ferramentas dentro dele. Na primeira execucao o app
# extrai as ferramentas em ~/.local/share/peanuts (o AppImage e somente leitura) e abre o builder.
# Nao precisa de internet nem de nenhum arquivo ao lado.
set -e
W=/var/home/armada/Workspace
A=$W/appimage-complete/AppDir
OUT=$W/peanuts-native-complete.AppImage
R=$W/appimage/runtime-aarch64
PKG=$W/peanuts-tools.tar.zst

[ -f "$PKG" ] || { echo "falta $PKG"; exit 1; }

rm -rf "$W/appimage-complete"; mkdir -p "$A/usr/bin" "$A/usr/lib" "$A/usr/share"
cp "$W/peanuts-builder/nxb" "$A/usr/bin/nxb"
for so in /usr/lib64/libSDL2-2.0.so.0 /usr/lib64/libSDL2_ttf-2.0.so.0; do [ -f "$so" ] && cp "$so" "$A/usr/lib/"; done
cp "$PKG" "$A/usr/share/peanuts-tools.tar.zst"

cat > "$A/AppRun" <<'EOF'
#!/bin/sh
# Peanuts Native (completo): as ferramentas vem dentro do AppImage e sao extraidas na primeira execucao.
: "${APPDIR:=$(cd "$(dirname "$0")" && pwd)}"
: "${PEANUTS_ROOT:=${XDG_DATA_HOME:-$HOME/.local/share}/peanuts}"
export NXB_TOOLS_PKG="$APPDIR/usr/share/peanuts-tools.tar.zst"
export LD_LIBRARY_PATH="$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$APPDIR/usr/bin/nxb" "$@"
EOF
chmod +x "$A/AppRun"

echo "--- AppDir:"
du -sh "$A"
echo "--- squashfs (gzip: o runtime antigo nao le zstd) ---"
rm -f "$W/appimage-complete/payload.squashfs"
mksquashfs "$A" "$W/appimage-complete/payload.squashfs" -comp gzip -b 256K -noappend -quiet -processors "$(nproc)"
cat "$R" "$W/appimage-complete/payload.squashfs" > "$OUT"
chmod +x "$OUT"
ls -lh "$OUT"
