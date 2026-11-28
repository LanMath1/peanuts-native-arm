#!/bin/sh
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
# Peanuts Native (leve): instala as ferramentas na primeira vez e roda o builder.
RT="${XDG_DATA_HOME:-$HOME/.local/share}/peanuts"

installed() { [ -d "$RT/peanuts-port/toolchain" ] && [ -d "$RT/peanuts-native" ]; }

if ! installed; then
  here="$(dirname "${APPIMAGE:-$0}")"
  PKG=""
  for c in "$here/peanuts-tools.tar.zst" "$HOME/peanuts-tools.tar.zst" \
           "$HOME/Downloads/peanuts-tools.tar.zst" "$HOME/Área de Trabalho/peanuts-tools.tar.zst" \
           /var/home/armada/Workspace/peanuts-tools.tar.zst /run/media/*/*/peanuts-tools.tar.zst; do
    [ -f "$c" ] && { PKG="$c"; break; }
  done
  if [ -z "$PKG" ] && [ -n "$PEANUTS_TOOLS_URL" ]; then
    mkdir -p "$RT"
    echo "Baixando as ferramentas de $PEANUTS_TOOLS_URL ..."
    if curl -L --fail -o "$RT/tools.part" "$PEANUTS_TOOLS_URL"; then
      mv -f "$RT/tools.part" "$RT/tools.tar.zst"; PKG="$RT/tools.tar.zst"
    else
      echo "Falhou o download."; rm -f "$RT/tools.part"
    fi
  fi
  if [ -n "$PKG" ]; then
    echo "Instalando as ferramentas em $RT (isto leva ~1 minuto)..."
    mkdir -p "$RT"
    tar --zstd -xf "$PKG" -C "$RT" && touch "$RT/.ready" && echo "Ferramentas instaladas."
  else
    echo "Ferramentas nao encontradas."
    echo "Coloque peanuts-tools.tar.zst ao lado do AppImage (ou no SD card) e abra de novo,"
    echo "ou rode com PEANUTS_TOOLS_URL=<link> para baixar."
  fi
fi

export PEANUTS_ROOT="$RT"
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
