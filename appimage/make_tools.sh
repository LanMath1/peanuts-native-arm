#!/bin/sh
W=/var/home/armada/Workspace
echo "=== ROMS (dumps disponiveis) ==="
find /var/home/armada/ROMS -maxdepth 2 -name '*.nsp' -o -maxdepth 2 -name '*.xci' -o -maxdepth 2 -name '*.nsz' -o -maxdepth 2 -name '*.xcz' 2>/dev/null | head -12
echo
echo "=== empacotando as ferramentas (AppDir existente) ==="
cd "$W/appimage/AppDir/usr/share/peanuts" || exit 1
du -sh .
date
tar -cf - . | zstd -T0 -6 -o "$W/peanuts-tools.tar.zst" -f
date
ls -lh "$W/peanuts-tools.tar.zst"
