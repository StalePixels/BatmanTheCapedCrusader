#!/usr/bin/env python3
"""late.py FILE ...: from the log of stage.sh, the frames that showed no new picture, for each room.
The frames that a room takes to open are apart."""
import collections
import re
import sys

for name in sys.argv[1:]:
    late, all_, opens, last, new = collections.Counter(), collections.Counter(), collections.Counter(), None, False
    for l in open(name):
        m = re.match(r'log \S+ passes (\d+) pictures (\d+) room (\S+)', l)
        if not m:
            continue
        n, room = int(m[2]), m[3]
        if last and last[1] != room:
            new = True
        elif last and new and n == last[0]:
            opens[room] += 1
        elif last:
            new = False
            all_[room] += 1
            late[room] += n == last[0]
        last = n, room
    print(name, sum(late.values()), 'late of', sum(all_.values()), {r: '%d/%d' % (c, all_[r]) for r, c in late.items() if c}, 'to open:', dict(opens))
