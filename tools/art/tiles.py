"""Paints the tiles of the rooms: 8 x 8 pixels, for each level of each part.

A tile's colours come from its attribute: the ink and the paper each stand for a material,
which is a ramp of 8 shades. Its light comes from above and from the left: the edge of a
raised part is lighter there and darker on the other side. The pixels around a tile are
those that it most often has in the blocks.
"""
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'map'))
import orig                                                             # noqa: E402

LEVELS = 0x9300
HANDLERS = {1: 6, 2: 8}


def word(mem, at):
    return mem[at] | mem[at + 1] << 8


def level(part, n):
    """The record of a level: attrs, chars, blocks, map, rooms."""
    mem = orig.part(part).mem
    at = 0x9100 | mem[LEVELS + n]
    at += 2 + 2 * HANDLERS[part]
    return dict(zip(('attrs', 'chars', 'blocks', 'map', 'rooms'), (word(mem, at + 2 * i) for i in range(5))))


def layouts(part, n):
    """The rooms of a level: [(width, height, blocks)] in blocks of 32 x 32 pixels."""
    mem, l = orig.part(part).mem, level(part, n)
    ends = sorted([level(part, i)['map'] for i in range(4)] + [0x93E4 if part == 1 else 0x93EC])
    end = ends[ends.index(l['map']) + 1]
    count = max(c for c in mem[l['map']:end] if c < 0x40) + 1
    at, out = l['rooms'], []
    for i in range(count):
        a = at + 1 + (mem[at] >> 5 & 1)
        lay = word(mem, a + 3)
        w, h = mem[lay] >> 2 & 7, (mem[lay] & 3) + 1
        out.append((w, h, list(mem[lay + 1:lay + 1 + w * h])))
        if i + 1 < count:
            while mem[at] != 0xFF or mem[at + 1] != 0xFF:
                at += 1
            at += 2
    return out


class Tiles:
    """The tiles of a level: bits[c][y][x], attr[c], around[c][(dx, dy)] and used."""

    def __init__(self, part, n):
        mem, l = orig.part(part).mem, level(part, n)
        self.bits = [[[mem[l['chars'] + c * 8 + y] >> (7 - x) & 1 for x in range(8)] for y in range(8)] for c in range(256)]
        self.attr = [mem[l['attrs'] + c] for c in range(256)]
        self.blocks = {}
        near = [{} for _ in range(256)]
        self.used = Counter()
        for w, h, blocks in layouts(part, n):
            grid = {}
            for i, b in enumerate(blocks):
                self.blocks[b] = [mem[l['blocks'] + 16 * b + k] for k in range(16)]
                for k, c in enumerate(self.blocks[b]):
                    grid[i % w * 4 + k % 4, i // w * 4 + k // 4] = c
            for (x, y), c in grid.items():
                self.used[c] += 1
                for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, 1), (-1, 1), (1, -1)):
                    if (x + dx, y + dy) in grid:
                        near[c].setdefault((dx, dy), Counter())[grid[x + dx, y + dy]] += 1
        self.near = [{d: k.most_common(1)[0][0] for d, k in n.items()} for n in near]

    def at(self, c, x, y):
        """The bit at (x, y) of tile c, also just outside of it."""
        dx, dy = (x > 7) - (x < 0), (y > 7) - (y < 0)
        if dx or dy:
            c = self.near[c].get((dx, dy), c)
        return self.bits[c][y & 7][x & 7]

    def attr_at(self, c, x, y):
        dx, dy = (x > 7) - (x < 0), (y > 7) - (y < 0)
        return self.attr[self.near[c].get((dx, dy), c) if dx or dy else c]


def relief(t, c, ink, paper, ink_at=5, paper_at=1, depth=1):
    """8 rows of palette indexes. ink and paper are the first index of a ramp, or an int
    below 8: a fill that the program makes, such as a sky."""
    out = []
    for y in range(8):
        row = []
        for x in range(8):
            v = t.at(c, x, y)
            up, left = t.at(c, x, y - 1), t.at(c, x - 1, y)
            down, right = t.at(c, x, y + 1), t.at(c, x + 1, y)
            ramp, tone = (ink, ink_at) if v else (paper, paper_at)
            if ramp < 8:
                row.append(ramp)
                continue
            if v:
                tone += depth * ((not up) + (not left) - (not down) - (not right) > 0)
                tone -= depth * ((not down) + (not right) - (not up) - (not left) > 0)
                if up and left and down and right:
                    tone -= 1 if (x + y) & 1 and ink_at < 6 and not t.at(c, x + 1, y + 1) else 0
            else:
                tone -= depth * (up or left)
                tone += depth * ((down or right) and not (up or left))
            row.append(ramp + max(0, min(7, tone)))
        out.append(row)
    return out
