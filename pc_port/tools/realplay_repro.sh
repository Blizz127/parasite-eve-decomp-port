#!/usr/bin/env bash
# Reproduce the 2026-11-30 real-play measurement (no aids, pad only).
# Usage: realplay_repro.sh OUTDIR   (BIN/DISC/CARD as in realplay_run.sh)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); OUT=$(realpath -m "$1"); mkdir -p "$OUT"
R="$HERE/realplay_run.sh"
# 1. Continue proof (gate Phase B, no --route-pad): card -> A80663C8 / story 0x5E.
CONT="9300:FFF7,9330:FFFF,9600:BFFF,9630:FFFF,9900:BFFF,9930:FFFF,10200:BFFF,10230:FFFF,10500:BFFF,10530:FFFF"
ROUTE_FLAGS="" SHOT_EVERY=1000 "$R" "$OUT/B" 14000 "$CONT" - PE_PAD_SCRIPT_CLOCK=vblank &
# 2. M5: same pad-only Day-1 route (gate Phase A env), hand-over at 44400, pilot waypoints, plain battle shim.
mkdir -p "$OUT/M5/persist"
HANDOVER=44400 SHOT_EVERY=600 "$R" "$OUT/M5" 52000 "0:FFFF" "$HERE/realplay_waypoints.txt" \
  PE_ROUTE_M34_NO_SHIM=1 PE_PADONLY_FHEAL=0 PE_D3_FIELD_ACTORS=1 PE_D3_PERSIST_DUMP="$OUT/M5/persist" &
# 3. V1/V2/P1: recorded pad-only route (its own sewer/M34 pilots) with hand-over at the Day-2 start (70900).
BASE="PE_ROUTE_PLAY_MOVIES=1 PE_FMV_LOG=1 PE_PADONLY_M34_WFLEE=6 PE_PADONLY_M34_SAFEFIRE=500 PE_PADONLY_M34_FLIPFAR=1300 PE_ROUTE_POS_TRACE=1"
echo "00000000=0,0" > "$OUT/dummy_wp.txt"
mkdir -p "$OUT/P1/persist"
HANDOVER=70900 SHOT_EVERY=600 "$R" "$OUT/P1" 110000 "0:FFFF" "$OUT/dummy_wp.txt" $BASE PE_PADONLY_M34_HEAL_HP=42 PE_D3_PERSIST_DUMP="$OUT/P1/persist" &
wait
