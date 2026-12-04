#!/bin/sh
# Builds one nxhost for a game profile:  build_host.sh <titleID> <output binary>
# The host embeds the game's profile (DM_GAME_ID and the game.tsv tables), so each game gets its own binary.
H=$(cd "$(dirname "$0")" && pwd)
. "$H/paths.sh"
ROOT=$(pn_root "$0"); R="$ROOT/peanuts-native"; W="$ROOT/peanuts-port"
TID="$1"; OUT="$2"
[ -n "$TID" ] && [ -n "$OUT" ] || { echo "usage: build_host.sh <titleID> <out>"; exit 2; }
[ -d "$R" ] || { echo "host: no peanuts-native in $ROOT (set PEANUTS_ROOT)"; exit 1; }
PY=$(pn_python "$W")
[ -n "$PY" ] || { echo "host: no python3"; exit 1; }
GEN="$W/gen-$TID"
mkdir -p "$GEN" || exit 1
echo "host: perfil $TID (root $ROOT)"
"$PY" "$R/dm/games/game.py" header "$TID" "$GEN/game_profile.h" || exit 1
"$PY" "$R/dm/games/game.py" seed "$TID" "$GEN/vk_prewarm_seed.h" || exit 1
echo "host: compilando (isto demora alguns minutos)"
PEANUTS_ROOT="$ROOT" GEN="$GEN" OUT="$OUT" OBJ="$W/obj-$TID" sh "$H/link7.sh"
exit $?
