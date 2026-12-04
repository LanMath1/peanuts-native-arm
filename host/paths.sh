# Sourced by the scripts beside it. Finds every path at run time, so the same scripts work on any distribution
# (armadaOS / Fedora, Pocknix / Arch, ...) and for any user.
#
#   pn_root <script>  the Peanuts root, the folder that holds peanuts-native/ and peanuts-port/:
#                     $PEANUTS_ROOT, else the first folder above <script> that holds peanuts-native/,
#                     else $XDG_DATA_HOME/peanuts (~/.local/share/peanuts, where the AppImage installs the tools)
#   pn_zig <port>     the zig the toolchain carries (<port>/toolchain/zig-*/zig), else <port>/zig.path, else PATH
#   pn_python <port>  the toolchain's python (<port>/env/bin/python), else PEANUTS_PYTHON, else python3 on PATH

pn_root() {
    if [ -n "${PEANUTS_ROOT:-}" ]; then printf '%s\n' "$PEANUTS_ROOT"; return 0; fi
    _d=$(cd "$(dirname "$1")" && pwd)
    _i=0
    while [ "$_i" -lt 4 ] && [ "$_d" != "/" ]; do
        if [ -f "$_d/peanuts-native/peanuts/scripts/peanuts_build.py" ]; then printf '%s\n' "$_d"; return 0; fi
        _d=$(dirname "$_d"); _i=$((_i + 1))
    done
    printf '%s\n' "${XDG_DATA_HOME:-$HOME/.local/share}/peanuts"
}

pn_zig() {
    for _z in "$1"/toolchain/zig-*/zig; do
        if [ -x "$_z" ]; then printf '%s\n' "$_z"; return 0; fi
    done
    if [ -f "$1/zig.path" ]; then
        _z=$(cat "$1/zig.path")
        if [ -x "$_z" ]; then printf '%s\n' "$_z"; return 0; fi
    fi
    command -v zig
}

pn_python() {
    if [ -x "$1/env/bin/python" ]; then printf '%s\n' "$1/env/bin/python"; return 0; fi
    if [ -n "${PEANUTS_PYTHON:-}" ] && [ -x "$PEANUTS_PYTHON" ]; then printf '%s\n' "$PEANUTS_PYTHON"; return 0; fi
    command -v python3.14 || command -v python3
}
