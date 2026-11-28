#!/bin/sh
set -e
W=/var/home/armada/Workspace
A=$W/appimage/AppDir
OUT=$W/peanuts-native-complete.AppImage

command -v rsync >/dev/null || { echo "sem rsync"; exit 1; }
echo "=== baixando runtime aarch64 ==="
mkdir -p "$W/appimage"
R=$W/appimage/runtime-aarch64
if [ ! -s "$R" ]; then
  curl -L --fail -o "$R" https://github.com/AppImage/AppImageKit/releases/download/continuous/runtime-aarch64
fi
chmod +x "$R"
ls -l "$R"

echo "=== montando o AppDir ==="
rm -rf "$W/appimage/AppDir"; mkdir -p "$A/usr/bin" "$A/usr/lib" "$A/usr/share/peanuts"
cp "$W/peanuts-builder/nxb" "$A/usr/bin/nxb"
cp "$W/link7.sh" "$W/build_host.sh" "$A/usr/share/peanuts/"
for so in /usr/lib64/libSDL2-2.0.so.0 /usr/lib64/libSDL2_ttf-2.0.so.0; do [ -f "$so" ] && cp "$so" "$A/usr/lib/"; done

echo "--- repo"
rsync -a --exclude='.build' --exclude='obj*' --exclude='.git' "$W/peanuts-native/" "$A/usr/share/peanuts/peanuts-native/"
echo "--- toolchain"
mkdir -p "$A/usr/share/peanuts/peanuts-port"
for d in env dotnet cmake bin toolchain zlib-install lib; do
  [ -d "$W/peanuts-port/$d" ] && rsync -a "$W/peanuts-port/$d" "$A/usr/share/peanuts/peanuts-port/"
done
cp "$W/peanuts-port/nxhost" "$A/usr/share/peanuts/peanuts-port/nxhost"
cp "$W/peanuts-port/zig.path" "$A/usr/share/peanuts/peanuts-port/zig.path" 2>/dev/null || true

cat > "$A/AppRun" <<'EOF'
#!/bin/sh
RT="${XDG_DATA_HOME:-$HOME/.local/share}/peanuts"
if [ ! -f "$RT/.ready" ]; then
  mkdir -p "$RT"
  echo "Peanuts Native: extraindo as ferramentas para $RT (primeira vez, ~2 GB)..."
  cp -a "$APPDIR/usr/share/peanuts/." "$RT/" || exit 1
  touch "$RT/.ready"
fi
export PEANUTS_ROOT="$RT"
export LD_LIBRARY_PATH="$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$APPDIR/usr/bin/nxb" "$@"
EOF
chmod +x "$A/AppRun"

echo "=== tamanho do AppDir ==="
du -sh "$A"
echo "=== squashfs ==="
rm -f "$W/appimage/payload.squashfs"
mksquashfs "$A" "$W/appimage/payload.squashfs" -comp zstd -b 1M -noappend -quiet
ls -lh "$W/appimage/payload.squashfs"
echo "=== juntando runtime + payload ==="
cat "$R" "$W/appimage/payload.squashfs" > "$OUT"
chmod +x "$OUT"
ls -lh "$OUT"
