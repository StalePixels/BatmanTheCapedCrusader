#!/bin/sh
# replay.sh PART SEED SECONDS: plays on the Next with keys by chance, and checks each pass of
# the compiled rules against the same rules on this computer. Variables as for stage.sh. It
# needs a C compiler. The game starts at 21 seconds.
: "${BATMAN_HARNESS:?the folder of pinesy-harness}"
root=$(cd "$(dirname "$0")/../.." && pwd); t=$root/build/test; name=replay-$1-$2; mkdir -p "$t"; cd "$root" || exit 1
cc -O1 -w -std=gnu99 -o "$t/$name.bin" test/next/replay.c src/rules/*.c || exit 1
"$t/$name.bin" names > "$t/$name.names"
python3 -c "
import sys; sys.path[:0] = ['tools/map', 'tools/art']
import orig, tiles
part = int('$1'); mem = orig.part(part).mem
open('$t/$name.mem', 'wb').write(mem)
ends = sorted([tiles.level(part, n)['map'] for n in range(4)] + [(0x93E4, 0x93EC)[part - 1]])
print(' '.join('%d,%d' % (n, c) for n in range(4) for m in [tiles.level(part, n)['map']] for c in range(ends[ends.index(m) + 1] - m) if mem[m + c] < 0x40))" > "$t/$name.rooms" || exit 1
BATMAN_PROBE=record BATMAN_PART=$1 BATMAN_SEED=$2 BATMAN_NAMES="$t/$name.names" BATMAN_ROOMS=$(cat "$t/$name.rooms") test/next/stage.sh "$name" "" "$3" 20
echo "part $1 seed $2: $("$t/$name.bin" "$t/$name.mem" "$1" "$t/$name.txt" | tail -12)"
