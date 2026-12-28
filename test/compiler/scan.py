#!/usr/bin/env python3
"""scan.py FILE.asm ...: places in zsdcc's code that are a known fault, or may be one.

1. "sub" with "sbc" right after it: the high byte is lost (z88dk peep-414l4). Always a fault.
2. HL has the address of a variable for a compare, and is used again after it with no new
   value (z88dk or-byte-tests-stale-hl). Right when the C reads that same variable or the
   byte after it. So look at each one.
"""
import re
import sys


def main():
    for name in sys.argv[1:]:
        was_sub, holds, compared, source, waits = False, None, False, '', {}
        for n, l in enumerate(open(name), 1):
            if l.startswith(';'):
                source = l.strip('; \n') if '.c:' in l else source
                continue
            t = re.sub(r'\s+', ' ', l.strip())
            if not t or t.startswith('DEF'):
                continue
            if t.startswith('sbc a,') and was_sub and not re.match(r'sbc a, ?a$', t):
                print('%s:%d: high byte lost: %s | %s' % (name, n, t, source))
            was_sub = t.startswith('sub a,')
            if t.endswith(':'):
                if not t.startswith('l_'):
                    holds, waits = None, {}
                elif t[:-1] in waits:           # a jump after a compare comes here
                    holds, compared = waits[t[:-1]], True
                continue
            m = re.match(r'j[rp] (?:n?[zc], ?)?(l_\w+)$', t)
            if m and holds and compared:
                waits[m[1]] = holds
            m = re.match(r'ld hl, ?(_\w+)', t)
            if m:
                holds, compared = m[1], False
            elif re.match(r'(ld hl,|ld h,|ld l,|pop hl|ex |call|jp \(hl|exx|ret$|jp |jr l)', t):
                holds = None
            elif holds and re.match(r'(sub a, ?\(hl\)|cp a?,? ?\(hl\))', t):
                compared = True
            elif holds and compared and re.search(r'\(hl\)|add hl,|inc hl|dec hl|push hl', t):
                print('%s:%d: HL is still %s: %s | %s' % (name, n, holds, t, source))
                holds = None


if __name__ == '__main__':
    main()
