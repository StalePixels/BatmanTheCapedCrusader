#!/bin/sh
# audit.sh [debug|release]: names that are used in another bank, without the calls that go
# through sp_far16. It prints nothing when all is well.
cd "$(dirname "$0")/../.." || exit 1
python3 lib/gitinit2gameshit/tools/sp.py audit 2>&1 | grep -v '^sp.py: error: [0-9]* uses' | while IFS= read -r l; do
    f=${l%%:*}; n=${l#*:}; n=${n%%:*}
    sed -n "${n}p" "$f" 2>/dev/null | grep -q 'VIEW(\|RULES(\|LOAD(' || echo "$l"
done
