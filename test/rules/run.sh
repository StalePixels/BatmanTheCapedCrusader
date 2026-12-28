#!/bin/sh
# run.sh [SEEDS] [PASSES]: builds compare and runs it for both parts with seeds 1 to SEEDS,
# some at once. Each run plays PASSES passes. `run.sh lines` also lists the lines of the rules
# that no run has reached.
cd "$(dirname "$0")/../.." || exit 1
t=build/test/rules; mkdir -p $t; lines=; [ "$1" = lines ] && { lines=1; shift; }
python3 -c "
import sys; sys.path.insert(0, 'tools/map')
import orig
for n in 1, 2: open('$t/part%d.bin' % n, 'wb').write(orig.part(n).mem)" || exit 1
flags=-O2; [ "$lines" ] && flags="-O1 -fprofile-instr-generate -fcoverage-mapping"
cc $flags -w -std=gnu99 -o $t/compare test/rules/compare.c src/rules/*.c || exit 1
[ "$lines" ] && export LLVM_PROFILE_FILE="$t/%p.profraw"
for s in $(seq 1 "${1:-8}"); do echo "1 $s"; echo "2 $s"; done |
    xargs -P 8 -L 1 sh -c "$t/compare $t/part\$0.bin \$0 \$1 ${2:-6000} > $t/\$0-\$1.txt 2>&1; echo \"part \$0 seed \$1: \$(tail -1 $t/\$0-\$1.txt)\""
[ "$lines" ] || exit 0
cov="llvm-cov"; prof="llvm-profdata"; command -v llvm-cov > /dev/null || { cov="xcrun llvm-cov"; prof="xcrun llvm-profdata"; }
$prof merge -o $t/all.profdata $t/*.profraw && $cov show $t/compare -instr-profile=$t/all.profdata src/rules/*.c |
    awk -F'|' '/\.c:$/ { print } $2 ~ /^ *0$/ { print $1 $3 }'
