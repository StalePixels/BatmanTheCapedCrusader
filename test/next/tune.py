#!/usr/bin/env python3
"""tune.py PART FILE: compares the title tune in a log of BATMAN_PROBE=sound with the
original's lists: for each voice, the notes with their pitch and the frames between them."""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'map'))
import orig                                                             # noqa: E402


def notes(mem, voice, at, frames):
    """[(frame, AY period)] of a voice."""
    def w(a):
        return mem[a] | mem[a + 1] << 8
    p, t, out = at, 0, []
    while t < frames:
        if not w(p):
            p = w(p + 2)
        q = w(p)
        p += 2
        while mem[q] != 0x80:
            c, n = mem[q], mem[q + 1]
            q += 2
            if c & 0x80:
                if c == 0x82:
                    continue
            else:                               # 180 T-states of 3.5 MHz, on an AY of 1.7734 MHz
                out.append((t, mem[0x8002 + c] * 180 * 1773400 / 16 / 3500000))
            t += n
    return [n for n in out if n[0] < frames]


def main():
    part, name = int(sys.argv[1]), sys.argv[2]
    mem, base = orig.part(part).mem, (0x854B, 0x8553)[part - 1]
    regs, played, start, end = {}, ([], []), None, 0
    for l in open(name):
        w = l.split()
        if w[:2] != ['log', 'ay']:
            continue
        t, r, v = float(w[2]), int(w[3]), int(w[4])
        if r == 7 and v == 0x1C:
            start = start or t
        if start is None or r == 7 and v != 0x1C:
            continue
        regs[r] = v
        end = t
        if r in (8, 9) and v == 13:
            i = r - 8
            played[i].append(((t - start) * 1e6 / 20224, regs.get(2 * i, 0) + 256 * regs.get(2 * i + 1, 0)))
    bad = 0
    for i in (0, 1):
        want = [n for n in notes(mem, i, base + (0, 0x3C)[i], 1500)]
        first = played[i][0][0] - want[0][0]
        k = 0
        for (t, p), (wt, wp) in zip(played[i], want):
            k += 1
            if abs(t - first - wt) > 1.5 or abs(p - wp) > 1 + wp * 0.01:
                bad += 1
                if bad < 6:
                    print('voice %d note %d: at %.1f with %d, the original at %d with %.1f' % (i + 1, k, t - first, p, wt, wp))
        print('voice %d: %d notes compared' % (i + 1, k))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
