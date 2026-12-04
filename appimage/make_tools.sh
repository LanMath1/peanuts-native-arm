#!/bin/sh
# peanuts-tools.tar.zst: the tools the lite AppImage installs on first run (made from make_appimage.sh's AppDir).
set -e
. "$(dirname "$0")/common.sh"
cd "$STAGE/AppDir/usr/share/peanuts" || { echo "falta o AppDir: rode make_appimage.sh antes"; exit 1; }
echo "=== empacotando as ferramentas ==="
du -sh .
tar -cf - . | zstd -T0 -6 -o "$OUTDIR/peanuts-tools.tar.zst" -f
ls -lh "$OUTDIR/peanuts-tools.tar.zst"
