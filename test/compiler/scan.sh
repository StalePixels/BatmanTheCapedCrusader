#!/bin/sh
# scan.sh [debug|release]: compiles each of the game's C files to assembly, all at once, and
# lists the places that are a known fault of zsdcc, or may be one: scan.py says which.
cd "$(dirname "$0")/../.." || exit 1
out=build/test/asm; mkdir -p $out; [ "$1" = release ] && deep=--max-allocs-per-node200000
flags=$(make -n V=1 2>/dev/null | grep -o -- '-SO3[^$]*' | head -1 | grep -o -- '--opt-code-size')
docker run --rm -v "$PWD:/w" -w /w z88dk/z88dk:latest sh -c '
    for f in src/main.c src/tune.c src/rules/*.c src/view/[mstv]*.c src/load/load.c; do
        zcc +zxn -vn -startup=1 -clib=sdcc_iy --c-code-in-asm -SO3 '"$flags $deep"' -Isrc -Ilib/gitinit2gameshit/src -a "$f" -o '$out'/$(echo "$f" | tr / _).asm &
    done; wait'
python3 test/compiler/scan.py $out/*.asm
