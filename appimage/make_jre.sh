#!/bin/sh
# The Java runtime the AppImage carries for the mod ports (pn_mods.py port): java.base only (the port's classes need nothing else: jdeps --print-module-deps),
# made with jlink from a JDK 17+ (JAVA_HOME, else ~/.local/jdk/*). About 39 MB on disk, 18 MB compressed. Writes <root>/peanuts-port/jre.
set -e
ROOT="${PEANUTS_ROOT:-$(cd "$(dirname "$0")/../.." && pwd)}"
J="$JAVA_HOME"; [ -n "$J" ] || J=$(ls -d "$HOME"/.local/jdk/*/ 2>/dev/null | sort -r | head -1)
[ -x "$J/bin/jlink" ] || { echo "make_jre: sem JDK (JAVA_HOME ou ~/.local/jdk)"; exit 1; }
O="$ROOT/peanuts-port/jre"; rm -rf "$O"
"$J/bin/jlink" --module-path "$J/jmods" --add-modules java.base --strip-debug --no-header-files --no-man-pages --compress=zip-9 --output "$O"
"$O/bin/java" -version 2>&1 | head -1; du -sh "$O"
