#!/bin/sh
# where.sh ADDRESS ...: the routine of the link map that each address is in.
cd "$(dirname "$0")/../.." || exit 1
for a in "$@"; do
    awk -v a="$a" 'function hex(s, i, v) { v = 0; s = toupper(s); for (i = 1; i <= length(s); ++i) v = v * 16 + index("0123456789ABCDEF", substr(s, i, 1)) - 1; return v }
        /addr/ && $3 ~ /^\$/ && $1 ~ /^_/ { v = hex(substr($3, 2)); if (v <= hex(a) && (v > best || !n)) { best = v; n = $1 " + " hex(a) - v " " $7 } } END { print a, n }' build/${BATMAN_BUILD:-debug}/tmp/BatmanTheCapedCrusader.map
done
