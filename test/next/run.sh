#!/bin/sh
# run.sh PLAN [SECONDS]: runs a plan of this folder on the emulated Next, with the newest build.
# NO_TAPE=1 leaves the original off the card, and LIVE=1 allows the network, at real speed.
# HARNESS is the folder of pinesy-harness. NEX and MAP choose another build than the debug one.
: "${HARNESS:?the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
name=TheRockyHorrorShow
: "${NEX:=$root/build/debug/$name.nex}"
: "${MAP:=$root/build/debug/tmp/$name.map}"
work="$root/build/test/next/$1"; mkdir -p "$work"
cc -Wno-pragma-pack -I"$root/src" -o "$work/offsets" "$here/offsets.c" && "$work/offsets" > "$work/offsets.lua"
cat > "$work/$1.scn" <<S
autostart .nexload /home/rocky/$name.nex
put $NEX /home/rocky/$name.nex
${NO_TAPE:+#}put $root/original/RHS128.TAP /home/rocky/RHS128.TAP
${LIVE:+live cdn.nextbestnetwork.com}
$([ -n "$LIVE" ] || echo no-network)
${LIVE:+#}mame -nothrottle -frameskip 10
seconds ${2:-120}
timeout ${LIMIT:-110}
S
PINESY_HARNESS_IMAGES=${ROCKY_IMAGES:-} ; [ -n "$PINESY_HARNESS_IMAGES" ] && export PINESY_HARNESS_IMAGES || unset PINESY_HARNESS_IMAGES
export PINESY_HARNESS_RUNS="$root/build/test/runs" SDL_AUDIODRIVER=dummy
ROCKY_PLAN="$here/$1.lua" ROCKY_MAP="$MAP" ROCKY_OFFSETS="$work/offsets.lua" ROCKY_OUT="$work/log" ROCKY_WORK="$work" \
PINESY_HARNESS_PROBE="$here/drive.lua" python3 -B "$HARNESS/run.py" "$work/$1.scn" > "$work/harness" 2>&1
cat "$work/log"
