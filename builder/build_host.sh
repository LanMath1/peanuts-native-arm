#!/bin/sh
# Builds one nxhost for a game profile:  build_host.sh <titleID> <output binary>
# The host embeds the game's profile (DM_GAME_ID and the game.tsv tables), so each game gets its own binary.
R=/var/home/armada/Workspace/peanuts-native
W=/var/home/armada/Workspace/peanuts-port
TID="$1"; OUT="$2"
[ -n "$TID" ] && [ -n "$OUT" ] || { echo "usage: build_host.sh <titleID> <out>"; exit 2; }
GEN="$W/gen-$TID"
mkdir -p "$GEN" || exit 1
echo "host: perfil $TID"
python3 "$R/dm/games/game.py" header "$TID" "$GEN/game_profile.h" || exit 1
python3 "$R/dm/games/game.py" seed "$TID" "$GEN/vk_prewarm_seed.h" || exit 1
echo "host: compilando (isto demora alguns minutos)"
GEN="$GEN" OUT="$OUT" OBJ="$W/obj-$TID" sh /var/home/armada/Workspace/link7.sh
