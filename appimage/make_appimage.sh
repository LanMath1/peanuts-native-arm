#!/bin/sh
# Assembles the AppDir the tools package is made from (make_tools.sh): nxb, the host scripts, the repo and the
# toolchain of <root>/peanuts-port. Also writes a self-extracting AppImage of it (peanuts-native-complete.AppImage).
set -e
. "$(dirname "$0")/common.sh"
A=$STAGE/AppDir
OUT=$OUTDIR/peanuts-native-complete.AppImage

command -v rsync >/dev/null || { echo "sem rsync"; exit 1; }
# the builder compiled here, from these sources: a binary left from before would carry another NXB_VERSION / TOOLS_TAG (v0.2.6's first build did:
# the app said 0.2.5, saw its own release as newer and downloaded it again at every start, and never offered its tools)
( cd "$A_SRC/builder" && sh build.sh ) || { echo "builder/build.sh falhou"; exit 1; }
V=$(sed -n 's/^#define NXB_VERSION "\(.*\)".*/\1/p' "$A_SRC/builder/nxb.c")
grep -aq "$V" "$A_SRC/builder/nxb" || { echo "o nxb compilado nao diz a versao $V"; exit 1; }
echo "nxb $V"
PY="$ROOT/peanuts-port/env/bin/python"
[ -f "$ROOT/peanuts-port/env/own-python" ] || { echo "peanuts-port/env usa o Python do sistema: rode appimage/make_python.sh $ROOT/peanuts-port/env"; exit 1; }
"$PY" -c 'import capstone, lz4, zbic, ssl, sqlite3' || { echo "o Python do pacote nao roda"; exit 1; }
echo "=== runtime aarch64 ==="
get_runtime
ls -l "$RUNTIME"

echo "=== montando o AppDir ==="
rm -rf "$A"; mkdir -p "$A/usr/bin" "$A/usr/lib" "$A/usr/share/peanuts"
cp "$A_SRC/builder/nxb" "$A/usr/bin/nxb"
cp "$A_SRC/host/link7.sh" "$A_SRC/host/build_host.sh" "$A_SRC/host/game_status.py" "$A_SRC/host/pn_mods.py" "$A_SRC/host/pn_dlc.py" "$A_SRC/host/pn_kits.py" "$A_SRC/host/paths.sh" "$A_SRC/host/setup_tools.sh" "$A/usr/share/peanuts/"
mkdir -p "$A/usr/share/peanuts/port" && cp "$A_SRC/host/port/PnPort.java" "$A/usr/share/peanuts/port/"   # pn_mods.py port: the Android app's mod ports run with Java
# the port's classes compiled here (a JDK 17+: JAVA_HOME or ~/.local/jdk), so the AppImage runs them with its own Java runtime (peanuts-port/jre, made by appimage/make_jre.sh)
PEANUTS_ROOT="$ROOT" "$PY" "$A/usr/share/peanuts/pn_mods.py" precompile "$A/usr/share/peanuts/port/classes" || { echo "precompile do mod port falhou (precisa de um JDK 17+)"; exit 1; }
[ -x "$ROOT/peanuts-port/jre/bin/java" ] || { echo "sem peanuts-port/jre: rode appimage/make_jre.sh"; exit 1; }
# the Lexend font inside nxb (builder/ui_font.h) goes with its licence
mkdir -p "$A/usr/share/peanuts" && cp "$A_SRC/builder/LEXEND-OFL.txt" "$A/usr/share/peanuts/"
copy_sdl "$A/usr/lib"

echo "--- repo"
ls "$ROOT"/peanuts-native/games/*.pnk >/dev/null 2>&1 && { echo "ha kits colocados em peanuts-native/games: rode host/pn_kits.py remove <title ID>"; exit 1; }
# without what only the Android app, its Rust library, the repository's tests and its documentation use (the mods' Java sources and app/host's CMake file stay:
# pn_mods.py and the importer read them)
rsync -a --exclude='/.build' --exclude='obj*' --exclude='/.git' --exclude='__pycache__' --exclude='/crates' --exclude='/third_party/rust-vendor' --exclude='/third_party/zerofg' \
  --exclude='/tests' --exclude='/peanuts-docs' --exclude='/release' --exclude='/app/src/main/res' --exclude='/app/src/main/assets' --exclude='/app/src/test' \
  "$ROOT/peanuts-native/" "$A/usr/share/peanuts/peanuts-native/"
# two tables of the documentation are read by games/game.py: a profile with a baseline row (many kits) is refused without them ("baseline 3: outside the epochs 0 to 0")
mkdir -p "$A/usr/share/peanuts/peanuts-native/peanuts-docs/reference" && cp -p "$ROOT"/peanuts-native/peanuts-docs/reference/env_*.tsv "$A/usr/share/peanuts/peanuts-native/peanuts-docs/reference/" || exit 1
# the games' large tables (shader_map, shader_pairs, pso_manifest) are not in the tree but in a store in the clone's .git, named by kits/tables
# (scripts/tables.py): the package carries them in games/<title ID>/, where every tool looks first, and no manifest, so a console needs neither git nor a store
echo "--- tabelas dos jogos"
"$PY" "$ROOT/peanuts-native/scripts/tables.py" get || { echo "scripts/tables.py get falhou"; exit 1; }
"$PY" "$ROOT/peanuts-native/scripts/tables.py" paths > "$STAGE/tables.tsv" || { echo "faltam tabelas dos jogos"; exit 1; }
while IFS="$(printf '\t')" read -r TID NAME FILE; do
  [ -n "$FILE" ] || continue
  cp --reflink=auto "$FILE" "$A/usr/share/peanuts/peanuts-native/games/$TID/$NAME" || exit 1
done < "$STAGE/tables.tsv"
rm -rf "$A/usr/share/peanuts/peanuts-native/kits/tables"
echo "$(wc -l < "$STAGE/tables.tsv") tabelas"
# the Python modules in C (.build/pymod: _nxyaz0, Yaz0 many times faster than its Python loop; _nxaes, Unreal paks), built here (zig, any glibc
# 2.17+, for the package's own Python, whose headers are in env/include)
"$PY" - "$ROOT/peanuts-native/scripts" <<'PY' || { echo "os modulos do Python nao compilaram"; exit 1; }
import os, sys
sys.path.insert(0, sys.argv[1]); sys.dont_write_bytecode = True
cc = os.path.join(sys.argv[1], '../../peanuts-port/bin/cc')   # the toolchain's zig: an old glibc is enough
if os.access(cc, os.X_OK): os.environ['CC'] = os.path.abspath(cc)
import peanuts_build as b
for f in (b.build_nxyaz0, b.build_nxaes):
    d, why = f()
    if not d: sys.exit(why)
PY
# the Oodle worker (.build/ooz/unoodle; third_party/ooz, its sources in the package): the Unreal games and Bayonetta 3 need it, and a console builds it only with the patch
# program, which ArmadaOS does not have. Built again here with the toolchain's zig, whatever compiler made the one there (an old glibc is enough, no libstdc++ of the system's)
rm -rf "$ROOT/peanuts-native/.build/ooz"
CXX=$(cd "$ROOT/peanuts-port/bin" && pwd)/g++ "$PY" - "$ROOT/peanuts-native/scripts" <<'PY' || { echo "o decodificador Oodle nao compilou"; exit 1; }
import sys
sys.path.insert(0, sys.argv[1]); sys.dont_write_bytecode = True
import peanuts_build as b
exe, why = b.build_unoodle()
if not exe: sys.exit(why)
PY
mkdir -p "$A/usr/share/peanuts/peanuts-native/.build/ooz" && cp -p "$ROOT/peanuts-native/.build/ooz/unoodle" "$A/usr/share/peanuts/peanuts-native/.build/ooz/" || exit 1
if [ -d "$ROOT/peanuts-native/.build/pymod" ]; then mkdir -p "$A/usr/share/peanuts/peanuts-native/.build"; cp -a "$ROOT/peanuts-native/.build/pymod" "$A/usr/share/peanuts/peanuts-native/.build/"; fi
# the importer (.build/nximport/nximport_cli), built here when it is missing or older than its sources: it reads the covers and what a DLC file holds, and imports a DLC,
# before any game is installed on that console. Without it the first game's installation built it, and until then a DLC could not go in. Only the program: a console that
# builds it again starts from its own configuration
"$PY" - "$ROOT/peanuts-native/scripts" <<'PY' || { echo "o importador nao compilou"; exit 1; }
import os, sys, types
R = sys.argv[1]; port = os.path.join(R, '../../peanuts-port')
os.environ['PATH'] = os.pathsep.join([os.path.join(port, d) for d in ('bin', 'cmake/bin')] + [os.environ['PATH']])
z = os.path.join(port, 'zlib-install')
if os.path.isdir(z): os.environ.update(CMAKE_PREFIX_PATH=z, ZLIB_ROOT=z)
if os.path.exists(os.path.join(port, 'bin/ninja')): os.environ.setdefault('CMAKE_GENERATOR', 'Ninja')
sys.path.insert(0, R); import peanuts_build as b
b.find_importer(types.SimpleNamespace(importer=None))
PY
mkdir -p "$A/usr/share/peanuts/peanuts-native/.build/nximport" && cp -p "$ROOT/peanuts-native/.build/nximport/nximport_cli" "$A/usr/share/peanuts/peanuts-native/.build/nximport/" || exit 1
echo "--- toolchain"
mkdir -p "$A/usr/share/peanuts/peanuts-port"
for d in env dotnet cmake bin toolchain zlib-install lib third_party jre; do
  [ -d "$ROOT/peanuts-port/$d" ] && rsync -a "$ROOT/peanuts-port/$d" "$A/usr/share/peanuts/peanuts-port/"
done
[ -f "$ROOT/peanuts-port/nxhost" ] && cp "$ROOT/peanuts-port/nxhost" "$A/usr/share/peanuts/peanuts-port/nxhost"
# the generic host (build_host.sh --generic-only, one for every game) built from these sources: a game's host is then a copy from the first start, no compile
if [ -x "$ROOT/peanuts-port/generic/nxhost" ]; then
  mkdir -p "$A/usr/share/peanuts/peanuts-port/generic"
  cp "$ROOT/peanuts-port/generic/nxhost" "$ROOT/peanuts-port/generic/nxhost.stamp" "$A/usr/share/peanuts/peanuts-port/generic/"
  rsync -a "$ROOT/peanuts-port/generic/gen" "$A/usr/share/peanuts/peanuts-port/generic/"
fi
# the compiler wrappers as setup_tools.sh writes them: zig found next to them (the tools land in another folder on every
# console) and the generic ARMv8 target. A port set up long ago may still carry wrappers with its own absolute path
ZD=$(cd "$A/usr/share/peanuts/peanuts-port/toolchain" && ls -d zig-aarch64-linux-* | head -1)
[ -n "$ZD" ] || { echo "sem zig em peanuts-port/toolchain"; exit 1; }
B="$A/usr/share/peanuts/peanuts-port/bin"
for t in cc gcc clang; do printf "#!/bin/sh\nexec \"\$(dirname \"\$0\")/../toolchain/%s/zig\" cc -target aarch64-linux-gnu \"\$@\"\n" "$ZD" > "$B/$t"; done
for t in g++ c++ clang++; do printf "#!/bin/sh\nexec \"\$(dirname \"\$0\")/../toolchain/%s/zig\" c++ -target aarch64-linux-gnu \"\$@\"\n" "$ZD" > "$B/$t"; done
for t in ar ranlib; do printf "#!/bin/sh\nexec \"\$(dirname \"\$0\")/../toolchain/%s/zig\" %s \"\$@\"\n" "$ZD" "$t" > "$B/$t"; done
chmod +x "$B"/cc "$B"/gcc "$B"/clang "$B"/g++ "$B"/c++ "$B"/clang++ "$B"/ar "$B"/ranlib
if grep -rlI -e /home/ -e /var/home/ "$B" "$A/usr/share/peanuts/peanuts-port/env/bin/python"* 2>/dev/null; then echo "caminho absoluto sobrou nos wrappers"; exit 1; fi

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
rm -f "$STAGE/payload.squashfs"
mksquashfs "$A" "$STAGE/payload.squashfs" -comp gzip -b 256K -noappend -quiet
cat "$RUNTIME" "$STAGE/payload.squashfs" > "$OUT"
chmod +x "$OUT"
ls -lh "$OUT"
