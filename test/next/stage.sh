#!/bin/sh
# stage.sh NAME "STEPS" SECONDS TIME ...: runs the NEX with the steps of stage.lua, and
# saves a picture at each TIME to build/test/NAME.png, and what it logs to build/test/NAME.txt.
# A step "go 1" or "go 2" at the start stands for the keys to the game in that part, which
# then starts at 21 seconds.
# BATMAN_PROBE=sound also logs each change of the AY.
# BATMAN_TIMEOUT is the longest time that a run may take on this computer, in seconds.
# BATMAN_HARNESS is the folder of pinesy-harness, BATMAN_BUILD the build: release (the default) or debug.
: "${BATMAN_HARNESS:?the folder of pinesy-harness}"
root=$(cd "$(dirname "$0")/../.." && pwd); build=${BATMAN_BUILD:-release}; name=$1; steps=$2; seconds=$3; shift 3
case $steps in "go "*) n=${steps#go }; n=${n%%;*}; steps="12.2 tap A;13.2 tap $n;19 tap A;20 tap 1;${steps#*;}";; esac
g=BatmanTheCapedCrusader; o="Batman The Caped Crusader.dsk"
mkdir -p "$root/build/test"; [ -f "$root/build/test/disk.dsk" ] || cp "$root/original/$o" "$root/build/test/disk.dsk"
scn="$root/build/test/$name.scn"
cat > "$scn" <<EOF
put $root/build/$build/$g.nex /batman/batman.nex
put $root/build/test/disk.dsk /batman/disk.dsk
autostart .cd "/batman"
autostart MOVE "disk.dsk" TO "$o"
autostart .nexload batman.nex
no-network
mame -nothrottle
snap $*
seconds $seconds
timeout ${BATMAN_TIMEOUT:-110}
EOF
runs="${PINESY_HARNESS_RUNS:-$root/build/test/runs}"
BATMAN_MAP="$root/build/$build/tmp/$g.map" BATMAN_STAGE="$steps" BATMAN_STEPS="$root/test/next/stage.lua" PINESY_HARNESS_PROBE="$root/test/next/${BATMAN_PROBE:-stage}.lua" PINESY_HARNESS_RUNS="$runs" \
    python3 "$BATMAN_HARNESS/run.py" "$scn" > "$root/build/test/$name.log" 2>&1
grep '^exit\|FAIL\|rror' "$root/build/test/$name.log"
grep 'harness: stage\|harness: log' "$runs/$name/latest/mame.log" | sed 's/harness: //' > "$root/build/test/$name.txt"
cp "$runs/$name/latest/montage.png" "$root/build/test/$name.png" 2>/dev/null
