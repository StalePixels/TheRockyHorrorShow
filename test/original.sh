#!/bin/sh
# original.sh LOG SECONDS LUA: runs the original in MAME's 128K Spectrum, with a Lua file that watches it.
# PINESY is the emulator, ROCKY_ROMS the folder of its ROM sets, with spec128.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
roms=$(dirname "$PINESY")/../Resources/roms
[ -d "$roms" ] && : "${ROCKY_ROMS:=$roms}"
: "${ROCKY_ROMS:?the folder that has the spec128 ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd); root=$here/..
mkdir -p "$root/build/test"; w=$(mktemp -d "$root/build/test/run.XXXXXX")
ROCKY_TAPE="$root/original/RHS128.TAP" ROCKY_LOG=$1 ROCKY_DO=$3 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
timeout -k 5 "${ROCKY_TIME:-110}" "$PINESY" -- spec128 -rompath "$ROCKY_ROMS" -video none -sound none -nothrottle -frameskip 10 \
 -seconds_to_run "$2" -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 \
 -cfg_directory "$w" -nvram_directory "$w" -snapshot_directory "$w" > "$w/out" 2>&1
grep -i -E 'error|lua|cannot' "$w/out" | head -5; rm -r "$w"
