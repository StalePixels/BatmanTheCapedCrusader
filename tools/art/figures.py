#!/usr/bin/env python3
"""Paints the figures: Batman, and the foes of each part.

The original's figure is black and white with a mask. Each pixel gets a material from the
boxes of its frame, and a shade: white is light and black is dark, with light from the left
and above. A black area that is thick is cloth, such as the cape, and has folds.
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'map'))
import colours                                                          # noqa: E402
import orig                                                             # noqa: E402

CLEAR, BLACK, WHITE = 0, 1, 2


def figure(mem, at, wide, rows):
    """Rows of CLEAR, BLACK and WHITE. Each byte has its mask before it, and every second
    row goes from right to left."""
    out = []
    for y in range(rows):
        cells = [(mem[at + 2 * i], mem[at + 2 * i + 1]) for i in range(wide)]
        at += 2 * wide
        if y & 1:
            cells.reverse()
        out.append([WHITE if d >> b & 1 else CLEAR if m >> b & 1 else BLACK for m, d in cells for b in range(7, -1, -1)])
    return out


# Boxes: (x0, y0, x1, y1, material of white, material of black). The last one that has the
# pixel counts. Coordinates include both ends.
def man_side(cx, top=0, belt=27, boots=41, fists=(), low=48):
    return ([(0, 0, 31, 47, 'suit', 'suit'), (0, 0, 31, top + 15, 'cape', 'cape'),
             (cx - 5, top + 10, cx - 1, top + 15, 'skin', 'skin'), (cx - 4, belt, cx + 5, belt + 1, 'belt', 'suit'),
             (0, boots, 31, low, 'cape', 'cape')] + [(*f, 'cape', 'cape') for f in fists])


MAN = {
    0xBC00: man_side(9, fists=[(0, 20, 6, 27)]), 0xBD80: man_side(13, fists=[(5, 21, 11, 29)]),
    0xBF00: man_side(9, 1, fists=[(0, 22, 5, 29)]), 0xC080: man_side(13, 2, 28, 41, [(4, 16, 9, 24)]),
    0xC200: man_side(9, 1, fists=[(0, 21, 6, 28)]), 0xC380: man_side(13, fists=[(5, 20, 11, 28)]),
    0xC500: man_side(9, fists=[(0, 20, 7, 26)]), 0xC680: man_side(12, 2, 28, 41, [(4, 19, 11, 26)]),
    0xC800: [(0, 0, 31, 47, 'suit', 'suit'), (8, 0, 22, 47, 'cape', 'cape'), (0, 23, 7, 31, 'cape', 'cape'),
             (23, 23, 31, 31, 'cape', 'cape'), (0, 40, 31, 47, 'cape', 'cape')],
    0xC980: [(0, 0, 31, 47, 'suit', 'suit'), (9, 0, 31, 47, 'cape', 'cape'), (0, 22, 7, 31, 'cape', 'cape'), (0, 40, 31, 47, 'cape', 'cape')],
    0xCB00: [(0, 0, 31, 47, 'suit', 'suit'), (8, 0, 22, 11, 'cape', 'cape'), (11, 8, 17, 12, 'skin', 'skin'), (9, 18, 17, 21, 'belt', 'cape'),
             (8, 24, 19, 25, 'belt', 'suit'), (2, 22, 6, 30, 'cape', 'cape'), (21, 24, 27, 31, 'cape', 'cape'), (0, 38, 31, 47, 'cape', 'cape')],
    0xCC80: [(0, 0, 31, 47, 'suit', 'suit'), (8, 0, 22, 11, 'cape', 'cape'), (12, 8, 18, 12, 'skin', 'skin'), (11, 18, 20, 21, 'belt', 'cape'),
             (10, 24, 21, 25, 'belt', 'suit'), (2, 22, 7, 31, 'cape', 'cape'), (23, 22, 29, 31, 'cape', 'cape'), (0, 38, 31, 47, 'cape', 'cape')],
    0xCE00: man_side(15, 5, 31, 42, [(9, 23, 19, 28)]), 0xCF80: man_side(14, 1, 25, 34, [(8, 16, 18, 21)]),
    0xD0C0: [(0, 0, 31, 47, 'suit', 'suit'), (18, 0, 31, 9, 'cape', 'cape'), (16, 7, 21, 11, 'skin', 'skin'), (12, 6, 17, 12, 'cape', 'cape'),
             (0, 15, 9, 22, 'cape', 'cape'), (17, 24, 27, 25, 'belt', 'suit')],
    0xD1C0: man_side(16, 1, 27, 41, [(10, 19, 16, 25)]),
    0xD340: [(0, 0, 31, 47, 'suit', 'suit'), (11, 0, 24, 47, 'cape', 'cape'), (3, 15, 10, 21, 'cape', 'cape'), (24, 9, 31, 20, 'cape', 'cape'), (0, 38, 12, 47, 'cape', 'cape')],
    0xD4C0: man_side(16, 1, 28, 41, [(0, 11, 6, 17)]),
    0xD640: [(0, 0, 31, 47, 'suit', 'suit'), (6, 0, 18, 12, 'cape', 'cape'), (9, 9, 14, 13, 'skin', 'skin'), (6, 19, 17, 23, 'cape', 'cape'),
             (8, 28, 19, 29, 'belt', 'suit'), (0, 38, 31, 47, 'cape', 'cape')],
    0xD7C0: [(0, 0, 23, 47, 'suit', 'suit'), (12, 0, 23, 9, 'cape', 'cape'), (11, 7, 14, 11, 'skin', 'skin'), (0, 2, 7, 9, 'cape', 'cape'),
             (0, 19, 6, 25, 'cape', 'cape'), (8, 21, 14, 22, 'belt', 'suit'), (0, 37, 12, 47, 'cape', 'cape')],
    0xDCC0: [(0, 0, 31, 47, 'suit', 'suit'), (8, 0, 22, 9, 'cape', 'cape'), (11, 7, 17, 11, 'skin', 'skin'), (0, 0, 6, 10, 'cape', 'cape'),
             (10, 18, 18, 21, 'belt', 'cape'), (9, 25, 20, 26, 'belt', 'suit'), (24, 24, 31, 31, 'cape', 'cape'), (0, 40, 31, 47, 'cape', 'cape')],
}
for _i, _hand in enumerate(((0, 8, 8, 14), (0, 3, 6, 11), (0, 7, 7, 14))):
    MAN[0xD8E0 + 0x120 * _i] = [b if b[:4] != (0, 2, 7, 9) else (*_hand, 'cape', 'cape') for b in MAN[0xD7C0]]

GUNMAN = [(0, 0, 31, 47, 'khaki', 'khaki'), (0, 0, 31, 13, 'face', 'boot'), (0, 26, 31, 47, 'steel', 'coat'),
          (0, 15, 14, 18, 'steel', 'steel'), (0, 19, 11, 25, 'face', 'boot'), (0, 39, 31, 47, 'boot', 'boot')]
PENGUIN = [(0, 0, 31, 47, 'white', 'coat'), (0, 0, 31, 8, 'violet', 'coat'), (0, 9, 31, 15, 'face', 'coat'), (0, 14, 13, 18, 'beak', 'boot'),
           (0, 41, 31, 47, 'beak', 'boot')]
JOKER = [(0, 0, 31, 47, 'white', 'violet'), (0, 0, 31, 6, 'khaki', 'khaki'), (0, 7, 31, 14, 'face', 'boot'), (11, 11, 31, 14, 'khaki', 'khaki'),
         (0, 16, 31, 27, 'coat', 'coat'), (0, 20, 10, 27, 'white', 'steel'), (0, 28, 31, 42, 'violet', 'coat'), (0, 43, 31, 47, 'white', 'steel')]
CLOWN = [(0, 0, 31, 47, 'white', 'steel'), (0, 0, 20, 5, 'beak', 'boot'), (0, 6, 20, 13, 'face', 'boot'), (0, 4, 8, 9, 'boot', 'boot'),
         (12, 3, 19, 12, 'khaki', 'khaki'), (0, 18, 12, 23, 'steel', 'steel'), (0, 25, 24, 39, 'beak', 'coat'), (21, 14, 31, 27, 'face', 'boot'), (20, 0, 31, 13, 'boot', 'boot'),
         (0, 40, 31, 47, 'boot', 'boot'), (22, 32, 31, 47, 'boot', 'boot')]


def _all(first, rest, frames, shooter):
    return {shooter: rest if first is None else first, **{f: rest for f in frames}}


WALK_A = [0xEC00] + [0xED80 + 0x180 * i for i in range(4)]
WALK_B = [0xF380 + 0x180 * i for i in range(4)]
FOES = {
    1: {**{f: GUNMAN for f in WALK_A}, **{f: PENGUIN for f in WALK_B}, 0xEA80: PENGUIN},
    2: {**{f: CLOWN for f in WALK_A}, **{f: JOKER for f in WALK_B}, 0xEA80: JOKER},
}
SIZES = {0xCF80: (4, 40), 0xD0C0: (4, 32), **{0xD7C0 + 0x120 * i: (3, 48) for i in range(4)}}


def paint(px, boxes, first, cloth=('cape', 'coat', 'violet', 'khaki')):
    """Rows of indexes, CLEAR where the figure is not."""
    h, w = len(px), len(px[0])

    def at(x, y):
        return px[y][x] if 0 <= x < w and 0 <= y < h else CLEAR

    core = [[all(at(x + i, y + j) == BLACK for i in (-1, 0, 1) for j in (-1, 0, 1)) for x in range(w)] for y in range(h)]

    def thick(x, y, far):
        return any(core[j][i] for j in range(max(0, y - far), min(h, y + far + 1)) for i in range(max(0, x - far), min(w, x + far + 1)))

    out = []
    for y in range(h):
        row = []
        for x in range(w):
            v = px[y][x]
            if v == CLEAR:
                row.append(colours.CLEAR)
                continue
            white = black = 'suit'
            for x0, y0, x1, y1, a, b in boxes:
                if x0 <= x <= x1 and y0 <= y <= y1:
                    white, black = a, b
            if v == BLACK:
                edge = any(at(x + i, y + j) == CLEAR for i, j in ((-1, 0), (1, 0), (0, -1), (0, 1)))
                if thick(x, y, 1) and not edge:
                    if black == 'suit':
                        black = 'cape'
                    tone = 2 + ((x * 2 + y // 5) % 7 == 0) - ((x * 2 + y // 5) % 7 == 3)
                else:
                    tone = 0
                row.append(first[black] + tone)
                continue
            if white == 'suit' and thick(x, y, 2) and not any(at(x + i, y) == WHITE for i in (-1, 1)):
                white = 'cape'                  # a fold of the cape
            lit = (at(x, y - 1) != WHITE) + (at(x - 1, y) != WHITE)
            dim = (at(x, y + 1) != WHITE) + (at(x + 1, y) != WHITE)
            tone = 5 + (lit > dim) - (dim > lit) + (lit == 0 and dim == 0)
            row.append(first[white] + min(7, tone))
        out.append(row)
    return out


def frames(part):
    """{address: painted rows} for Batman and for the foes of a part."""
    mem = orig.part(part).mem
    first = {**colours.firsts(colours.SPRITES, colours.SPRITE_FIRST), **colours.firsts(colours.FOES[part], colours.SPRITE_FIRST + 32),
             }
    man = {a: paint(figure(mem, a, *SIZES.get(a, (4, 48))), b, first) for a, b in MAN.items()}
    foes = {a: paint(figure(mem, a, 4, 48), b, first) for a, b in FOES[part].items()}
    return man, foes


def sheet(part, scale=4, columns=9):
    man, foes = frames(part)
    pal = [colours.rgb(c) for c in colours.sprite_palette(part)]
    pal[colours.CLEAR] = (70, 78, 84)
    all_ = sorted(man.items()) + sorted(foes.items())
    im = Image.new('RGB', (columns * 34 * scale, (len(all_) + columns - 1) // columns * 50 * scale), (70, 78, 84))
    for i, (_, px) in enumerate(all_):
        one = Image.new('RGB', (len(px[0]), len(px)))
        one.putdata([pal[v] for r in px for v in r])
        im.paste(one.resize((one.width * scale, one.height * scale), 0), (i % columns * 34 * scale, i // columns * 50 * scale))
    return im


if __name__ == '__main__':
    out = os.path.join(os.path.dirname(os.path.dirname(HERE)), 'build', 'art')
    os.makedirs(out, exist_ok=True)
    for p in (1, 2):
        sheet(p).save(os.path.join(out, 'figures%d.png' % p))
