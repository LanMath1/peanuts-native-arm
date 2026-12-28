#!/bin/sh
# The tools' own Python (<out>, the port's env/): Python 3.14 for aarch64 with capstone, lz4 and zbic, that runs from any folder and needs nothing of the console's.
# The env used to be a venv over /usr/bin/python3: ArmadaOS went from Python 3.14 to 3.15 in an update and every module of the tools was gone with it.
#   make_python.sh <out folder>     runs on any Linux with internet, curl, tar and python3's pip (x86_64 or aarch64)
# From conda-forge (packages that carry their own libraries, found beside the program), its CA certificates for the kits' downloads, and the wheels from PyPI.
set -e
OUT=${1:?out folder}; V=${PY_VERSION:-3.14}; M=${MICROMAMBA:-2.3.3-0}
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
case $(uname -m) in aarch64) S=linux-aarch64;; *) S=linux-64;; esac
curl -fsSL -o "$W/mm.tar.bz2" "https://conda.anaconda.org/conda-forge/$S/micromamba-$M.tar.bz2"
mkdir "$W/x" && tar xjf "$W/mm.tar.bz2" -C "$W/x" bin/micromamba
MAMBA_ROOT_PREFIX="$W/root" "$W/x/bin/micromamba" create -y -q --platform linux-aarch64 --override-channels -c conda-forge -p "$W/py" --no-pyc "python=$V" >/dev/null
P="$W/py"; L="$P/lib/python$V"
# what the tools never use: Tk, the terminal's tables, the linker, tests, static libraries, pip
rm -rf "$P/aarch64-conda-linux-gnu" "$P/etc" "$P/share" "$P/bin.d" "$L/test" "$L/idlelib" "$L/tkinter" "$L/turtledemo" "$L/ensurepip" "$L"/config-* "$P"/lib/tcl* "$P"/lib/tk* "$P"/lib/libtcl* "$P"/lib/libtk* \
       "$P"/lib/itcl* "$P"/lib/thread* "$P"/lib/pkgconfig "$P"/lib/cmake "$P"/lib/terminfo "$P"/lib/engines-3 "$P"/lib/ossl-modules "$L"/lib-dynload/_tkinter* "$L"/site-packages/pip* "$L"/turtle.py
rm -f "$P"/lib/libpython* "$P"/lib/libitm* "$P"/lib/libform* "$P"/lib/libmenu* "$P"/lib/libpanel* "$P"/lib/libhistory* "$L"/site-packages/conda-site.pth   # the program holds the interpreter itself
find "$P/lib" -name '*.a' -delete; find "$P" -name '__pycache__' -type d -prune -exec rm -rf {} +
find "$P/include" -mindepth 1 -maxdepth 1 ! -name 'python*' -exec rm -rf {} +
python3 -m pip install -q --no-deps --no-compile --target "$L/site-packages" --platform manylinux2014_aarch64 --platform manylinux_2_28_aarch64 --platform any --python-version "$V" --implementation cp --only-binary=:all: \
    capstone==5.0.9 lz4==4.4.5 zbic==1.0.1.post1
rm -rf "$L/site-packages/bin"
# the CA certificates: this Python's OpenSSL looks in the folder it was built in, which is not on the console
cat > "$L/site-packages/sitecustomize.py" <<'PY'
import os, sys
_c = os.path.join(sys.prefix, 'ssl', 'cacert.pem')
if os.path.isfile(_c): os.environ.setdefault('SSL_CERT_FILE', _c)
PY
# the licences of what is inside
mkdir -p "$P/licenses"
for j in "$P"/conda-meta/*.json; do n=$(basename "$j" .json); d="$W/root/pkgs/$n/info/licenses"; [ -d "$d" ] && cp -r "$d" "$P/licenses/$n"; done
rm -rf "$P/conda-meta" "$P/licenses"/ld_impl* "$P/licenses"/tk-* "$P/licenses"/pip-*
mkdir "$W/env"; mkdir "$W/env/bin"; cp -p "$P/bin/python$V" "$W/env/bin/"; ln -s "python$V" "$W/env/bin/python3"; ln -s python3 "$W/env/bin/python"
for d in lib include ssl licenses; do cp -a "$P/$d" "$W/env/"; done
printf 'python %s\n' "$V" > "$W/env/own-python"   # pn_python and the packager: a whole Python, not a venv over the system's
rm -rf "$OUT"; mkdir -p "$(dirname "$OUT")"; cp -a "$W/env" "$OUT"
du -sh "$OUT"
