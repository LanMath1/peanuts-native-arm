#!/bin/sh
# Builds one nxhost for a game:  build_host.sh <titleID> <output binary>
# The generic host (the default): one binary for every game, compiled once per version of the host sources into <port>/generic/nxhost (GENERIC=1
# link7.sh: DM_RUNTIME_PROFILE, the Android app's generic host), and copied to <output>; beside it go the game's profile, <output>.profile
# (engine/peanuts/profile/gen_runtime_profile.py profile: the DM_GAME_* values the per-game host had compiled in), and <output>.seed (its vk_prewarm.bin, may
# be empty), which run.sh hands the host (DM_PROFILE_PATH, DM_PROFILE_SEED). A game's host update is then a copy and a profile of a second, not a
# compile of a minute or more per game; and every game's host has the same thread slot offset.
# NXB_PER_GAME_HOST=1: the old per-game host (the profile compiled in, <port>/gen-<titleID> and obj-<titleID>), which needs neither file.
H=$(cd "$(dirname "$0")" && pwd)
. "$H/paths.sh"
ROOT=$(pn_root "$0"); R="$ROOT/peanuts-native"; W="$ROOT/peanuts-port"
TID="$1"; OUT="$2"
# build_host.sh --generic-only: only the generic host, compiled when the sources changed (the builder runs it at its start, so a game's host update is a copy)
GONLY=0; [ "$TID" = "--generic-only" ] && { GONLY=1; TID=generic; OUT=/dev/null; }
[ -n "$TID" ] && [ -n "$OUT" ] || { echo "usage: build_host.sh <titleID> <out> | --generic-only"; exit 2; }
[ -d "$R" ] || { echo "host: no peanuts-native in $ROOT (set PEANUTS_ROOT)"; exit 1; }
PY=$(pn_python "$W")
[ -n "$PY" ] || { echo "host: no python3"; exit 1; }
DIR=$(dirname "$OUT")

# Built beside the target and moved over it when complete: a host in use (a game running) is replaced by rename, never written into. Then its stamp
# (game_status.py: what it was compiled from), which the builder compares with the tools to tell an out-of-date host
stamp() { PEANUTS_ROOT="$ROOT" "$PY" "$H/game_status.py" stamp "$TID" > "$OUT.stamp.tmp" && mv -f "$OUT.stamp.tmp" "$DIR/nxhost.stamp"; }

if [ "${NXB_PER_GAME_HOST:-0}" != 1 ]; then
  G="$W/generic"; GH="$G/nxhost"
  mkdir -p "$G" || exit 1
  WANT=$(PEANUTS_ROOT="$ROOT" "$PY" "$H/game_status.py" stamp-generic) || exit 1
  # one build at a time (two games updating together wait for the same binary); a lock left by a killed build is taken after 15 minutes
  LOCK="$G/.lock"; n=0
  while ! mkdir "$LOCK" 2>/dev/null; do
    n=$((n + 1)); [ "$n" -gt 900 ] && { rm -rf "$LOCK"; continue; }
    [ "$n" = 1 ] && echo "host: waiting for the generic host another build is compiling"
    sleep 1
  done
  trap 'rmdir "$LOCK" 2>/dev/null' EXIT INT TERM
  if [ ! -x "$GH" ] || [ "$(cat "$GH.stamp" 2>/dev/null)" != "$WANT" ]; then
    echo "host: compilando o host genérico, uma vez para todos os jogos (isto demora um pouco)"
    GG="$G/gen"; mkdir -p "$GG" || exit 1
    printf '#include "game_profile_generic.h"\n' > "$GG/game_profile.h"
    printf '#include "vk_prewarm_seed_generic.h"\n' > "$GG/vk_prewarm_seed.h"
    "$PY" "$R/engine/peanuts/profile/gen_runtime_profile.py" schema-stamp "$GG/schema_stamp.h" || exit 1
    rm -f "$GH.build"
    PEANUTS_ROOT="$ROOT" GEN="$GG" OUT="$GH.build" OBJ="$G/obj" GENERIC=1 sh "$H/link7.sh"
    RC=$?
    [ "$RC" = 0 ] && [ -x "$GH.build" ] || { rm -f "$GH.build"; exit "${RC:-1}"; }
    mv -f "$GH.build" "$GH" && printf '%s\n' "$WANT" > "$GH.stamp" || exit 1
    rm -rf "$G/mods"   # the mod libraries go with the host they were built for
  else
    echo "host: o host genérico já está compilado para estas ferramentas"
  fi
  # The mod libraries (engine/mods/<name>/*.c: libpn_mod_<name>.so, as app/host/CMakeLists.txt makes them): the host code a game's mod needs that the mod's own
  # code cannot do here (CTGP Deluxe's extra cups and HUD on Mario Kart 8 Deluxe 4.0.1, engine/mods/ctgp). The host opens one only when the game's code names one of
  # its gates (hle_mod.c), from DM_MOD_LIBS, which run.sh makes from the game folder's lib/libpn_mod_*.so
  if [ ! -f "$G/mods/.done" ]; then
    mkdir -p "$G/mods" && rm -f "$G/mods"/*.so
    MBAD=0
    ZIG=$(pn_zig "$W")
    for M in "$R"/engine/mods/*/; do
      [ -d "$M" ] || continue; N=$(basename "$M")
      # shellcheck disable=SC2086
      "$ZIG" cc -target aarch64-linux-gnu -O1 -shared -fPIC -fvisibility=hidden -D_GNU_SOURCE -I"$R/engine/host" -o "$G/mods/libpn_mod_$N.so" "$M"*.c -lm 2>"$G/mods/$N.log" \
        && echo "host: mod library $N" || { echo "host: [RED] mod library $N did not build ($G/mods/$N.log)"; MBAD=1; }
    done
    [ "$MBAD" = 0 ] && touch "$G/mods/.done"   # one that failed (a full disk, a stopped build) is tried again at the next host, not left out for good
  fi
  [ "$GONLY" = 1 ] && exit 0
  echo "host: perfil $TID"
  "$PY" "$R/engine/peanuts/profile/gen_runtime_profile.py" profile "$TID" "$OUT.profile.tmp" || exit 1
  "$PY" "$R/engine/peanuts/profile/gen_runtime_profile.py" seed "$TID" "$OUT.seed.tmp" || exit 1
  cp -f "$GH" "$OUT.build" || exit 1
  mv -f "$OUT.profile.tmp" "$OUT.profile" && mv -f "$OUT.seed.tmp" "$OUT.seed" && mv -f "$OUT.build" "$OUT" || exit 1
  mkdir -p "$DIR/lib" && rm -f "$DIR/lib"/libpn_mod_*.so && for F in "$G/mods"/libpn_mod_*.so; do [ -f "$F" ] && cp -f "$F" "$DIR/lib/"; done
  stamp
  exit 0
fi

GEN="$W/gen-$TID"
mkdir -p "$GEN" || exit 1
echo "host: perfil $TID (root $ROOT)"
"$PY" "$R/games/game.py" header "$TID" "$GEN/game_profile.h" || exit 1
"$PY" "$R/games/game.py" seed "$TID" "$GEN/vk_prewarm_seed.h" || exit 1
echo "host: compilando (isto demora alguns minutos)"
TMP="$OUT.build"; rm -f "$TMP"
PEANUTS_ROOT="$ROOT" GEN="$GEN" OUT="$TMP" OBJ="$W/obj-$TID" sh "$H/link7.sh"
RC=$?
[ "$RC" = 0 ] && [ -x "$TMP" ] || { rm -f "$TMP"; exit "${RC:-1}"; }
mv -f "$TMP" "$OUT" || exit 1
rm -f "$OUT.profile" "$OUT.seed"   # a per-game host takes no profile file: one left from a generic host would be read by nothing, but say what this host is
stamp
exit 0
