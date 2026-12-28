#!/usr/bin/env python3
"""The materials of each level, and sheets of its rooms.

usage: scenery.py [SCALE]    writes build/art/roomsPL.png for part P and level L
"""
import os
import sys

from PIL import Image

import colours
from tiles import Tiles, layouts, relief

# For each attribute: the ink and its shade, the paper and its shade. A number is a fill.
LOOKS = {
    (1, 0): {0x07: ('rock', 4, 'rock', 2), 0x47: ('metal', 6, 'metal', 1), 0x45: ('panel', 5, 'panel', 0),
             0x46: ('lamp', 5, 'metal', 1), 0x44: ('led', 5, 'metal', 0), 0x05: ('crystal', 5, 'rock', 0),
             0x04: ('moss', 5, 'rock', 0), 0x06: ('lamp', 4, 'metal', 1)},
    (1, 1): {0x07: ('brick', 4, 'brick', 1), 0x47: ('stone', 6, 'stone', 1), 0x46: ('light', 5, 'night', 0),
             0x41: (1, 0, 'night', 0), 0x45: ('wall', 5, 'wall', 1), 0x05: ('tin', 5, 'brick', 1)},
    (1, 2): {0x47: ('stone', 6, 'stone', 1), 0x07: ('stone', 5, 'steel', 0), 0x05: ('paper', 3, 'paper', 1),
             0x46: ('gold', 5, 'wood', 0), 0x45: ('paper', 5, 'paper', 2), 0x06: ('gold', 4, 'wood', 0),
             0x4F: ('stone', 7, 'night', 2), 0x41: (1, 0, 'night', 0), 0x44: ('green', 5, 'steel', 0), 0x43: ('fire', 5, 'steel', 0)},
    (1, 3): {0x07: ('plaster', 5, 'dark', 1), 0x47: ('white', 6, 'white', 1), 0x45: ('steel', 5, 'steel', 1),
             0x46: ('crate', 5, 'crate', 1), 0x05: ('steel', 4, 'steel', 1), 0x06: ('crate', 4, 'crate', 1), 0x44: ('plant', 5, 'plant', 1)},
    (2, 1): {0x46: ('canvas', 5, 'canvas', 1), 0x07: ('girder', 5, 'girder', 1), 0x41: (1, 0, 'night', 0), 0x06: ('canvas', 4, 'wood', 1),
             0x45: ('paint', 5, 'paint', 1), 0x47: ('girder', 7, 'girder', 1), 0x05: ('paint', 4, 'paint', 1), 0x56: ('canvas', 6, 'red', 4),
             0x42: ('red', 5, 'red', 0), 0x51: ('night', 5, 'red', 4), 0x0E: ('canvas', 5, 'night', 4), 0x44: ('green', 5, 'green', 0),
             0x43: ('pink', 5, 'pink', 0), 0x4E: ('canvas', 6, 'night', 4), 0x0F: ('girder', 7, 'night', 4)},
    (2, 2): {0x42: ('brick', 5, 'brick', 1), 0x41: ('deep', 4, 'deep', 1), 0x07: ('stone', 5, 'stone', 1), 0x45: ('slime', 5, 'deep', 0),
             0x46: ('bone', 5, 'bone', 0), 0x06: ('bomb', 5, 'bomb', 0), 0x44: ('green', 5, 'green', 0), 0x05: ('pipe', 4, 'pipe', 1), 0x47: ('stone', 7, 'stone', 1)},
    (2, 3): {0x07: ('panel', 5, 'panel', 1), 0x45: ('card', 5, 'dark', 1), 0x46: ('gold', 5, 'dark', 1), 0x47: ('teeth', 6, 'dark', 1),
             0x55: ('card', 5, 'lips', 4), 0x05: ('card', 4, 'dark', 1), 0x02: ('lips', 5, 'dark', 0), 0x06: ('gold', 4, 'dark', 1),
             0x42: ('lips', 5, 'dark', 0), 0x44: ('green', 5, 'dark', 1), 0x04: ('green', 4, 'dark', 1)},
}
LOOKS[2, 0] = LOOKS[1, 0]

# An empty tile is a hole or the dark: index 0, or the darkest shade of a ramp.
EMPTY = {(1, 1): 'night', (2, 1): 'night'}


def low_tiles(t, part, n, attrs):
    """The tiles with these attributes that are most often near the floor."""
    where = {}
    for w, h, blocks in layouts(part, n):
        for i, b in enumerate(blocks):
            for k, c in enumerate(t.blocks[b]):
                if t.attr[c] in attrs:
                    where.setdefault(c, []).append(h * 4 - (i // w * 4 + k // 4))
    return {c for c, v in where.items() if sorted(v)[len(v) // 2] <= 4}


def paint(part, n):
    """128 tiles of 8 rows of 8 indexes."""
    t = Tiles(part, n)
    first = colours.firsts(colours.LEVELS[part, n], colours.LEVEL_FIRST)
    sofas = low_tiles(t, part, n, (0x46, 0x06)) if (part, n) == (1, 2) else ()
    out = []
    for c in range(128):
        if not any(map(any, t.bits[c])):
            out.append([[first[EMPTY[part, n]] if (part, n) in EMPTY else 0] * 8] * 8)
            continue
        ink, ink_at, paper, paper_at = LOOKS[part, n].get(t.attr[c], LOOKS[part, n][0x07])
        if c in sofas:
            ink, paper = 'sofa', 'sofa'
        out.append(relief(t, c, first.get(ink, ink), first.get(paper, paper), ink_at, paper_at))
    return t, out


def room_pixels(part, n, t, tiles, w, h, blocks):
    """The room as rows of indexes, with its fills."""
    first = colours.firsts(colours.LEVELS[part, n], colours.LEVEL_FIRST)
    fills = {i: (first[name], a, b) for i, (name, a, b) in colours.FILLS.get((part, n), {}).items()}
    rows = [[0] * (w * 32) for _ in range(h * 32)]
    for i, b in enumerate(blocks):
        for k, c in enumerate(t.blocks[b]):
            x0, y0 = (i % w * 4 + k % 4) * 8, (i // w * 4 + k // 4) * 8
            for y in range(8):
                for x in range(8):
                    v = tiles[c][y][x]
                    if v and v < 8:
                        f, a, b2 = fills[v]
                        v = f + a + (b2 - a) * (y0 + y) // (h * 32)
                    rows[y0 + y][x0 + x] = v
    return rows


def sheet(part, n, scale=1, width=1340):
    t, tiles = paint(part, n)
    pal = [colours.rgb(c) for c in colours.level_palette(part, n)]
    x = y = high = 0
    im = Image.new('RGB', (width, 2400), (60, 60, 60))
    for w, h, blocks in layouts(part, n):
        px = room_pixels(part, n, t, tiles, w, h, blocks)
        if x + w * 32 > width:
            x, y, high = 0, y + high + 6, 0
        room = Image.new('RGB', (w * 32, h * 32))
        room.putdata([pal[v] for row in px for v in row])
        im.paste(room, (x, y))
        x, high = x + w * 32 + 6, max(high, h * 32)
    im = im.crop((0, 0, width, y + high))
    return im.resize((im.width * scale, im.height * scale), 0)


if __name__ == '__main__':
    out = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'build', 'art')
    os.makedirs(out, exist_ok=True)
    for key in colours.LEVELS:
        sheet(*key, scale=int(sys.argv[1]) if len(sys.argv) > 1 else 1).save(os.path.join(out, 'rooms%d%d.png' % key))
