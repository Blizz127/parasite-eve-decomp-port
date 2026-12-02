#!/usr/bin/env bash
# Real-play measurement runner (no aids): cold boot the released binary with the
# Day-1 gate card, pad-only. Usage: [HANDOVER=N] [ROUTE_FLAGS=""] realplay_run.sh RUNDIR MAXFRAMES PADSCRIPT [WAYPOINT_FILE|-] [extra env K=V ...]
# Env: BIN, DISC, CARD (copied to RUNDIR; never committed). Aids: none
# (PE_ROUTE_AIDS_PAD_ONLY=1 makes the pilot's battle shim skip its HP lock;
# no PE_CHEAT_KEYS / PE_ROUTE_MAXHP / PE_ONE_HIT_KILLS / warps).
set -euo pipefail
RUN=$(realpath -m "$1"); FR=$2; PAD=$3; WP=${4:--}; shift 4 || true
BIN="${BIN:?set BIN to the released parasite-eve-port binary}"
DISC="${DISC:?set DISC to the Disc 1 .bin dump}"
CARD0="${CARD:?set CARD to the Day-1 route save card (memcard image, never committed)}"
mkdir -p "$RUN"/{cwd,tmp,home,data,config,state,cache,shots}
[ -f "$RUN/memcard1.mcd" ] || cp "$CARD0" "$RUN/memcard1.mcd"
WPS=""
if [ "$WP" != "-" ]; then WPS=$(grep -v '^#' "$WP" | grep -v '^[[:space:]]*$' | tr -d '\r' | paste -sd'|'); fi
echo "start $(date -u +%FT%TZ) frames=$FR bin_sha256=$(sha256sum "$BIN"|cut -c1-12)" > "$RUN/cmd.txt"
cd "$RUN/cwd"
exec nice -n 10 ionice -c 3 env -i PATH=/usr/bin:/bin HOME="$RUN/home" TMPDIR="$RUN/tmp" XDG_DATA_HOME="$RUN/data" \
  XDG_CONFIG_HOME="$RUN/config" XDG_STATE_HOME="$RUN/state" XDG_CACHE_HOME="$RUN/cache" \
  PE_MEMCARD1="$RUN/memcard1.mcd" PE_SHOT_DIR="$RUN/shots" PE_SHOT_EVERY=${SHOT_EVERY:-600} PE_ROUTE_SHOTS=1 \
  PE_ROUTE_AIDS_PAD_ONLY=1 PE_PAD_SCRIPT="$PAD" PE_ROUTE_WAYPOINTS="$WPS" PE_DEV_MENU=0 "$@" \
  "$BIN" --headless ${ROUTE_FLAGS---route-pad --hand-over-at ${HANDOVER:-1}} --max-frames "$FR" --disc-image "$DISC" \
  --screenshot "$RUN/final.ppm" > "$RUN/stdout.log" 2> "$RUN/run.log"
