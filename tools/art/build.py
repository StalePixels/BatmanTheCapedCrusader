#!/usr/bin/env python3
"""Paints the small pictures, and writes all masks for the program.

A finished picture has the original's shape, so it is never stored. What is stored is the
picture XOR the original's bits, each bit made to a byte in the same place. The program
makes the same bytes from the player's disk.

Writes data/art.bin, 8K pages: the common ones, those of part 1, those of part 2, and the
palettes; src/load/arts.c, the table of what to make from which bytes; src/view/frames.c,
the places of Batman's pictures; and with --sheets also build/art/small.png.
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'map'))
import colours                                                          # noqa: E402
import figures                                                          # noqa: E402
import orig                                                             # noqa: E402
import scenery                                                          # noqa: E402
from tiles import level                                                 # noqa: E402

PAGE = 8192
CLEAR = colours.CLEAR
LINEAR, PLAIN, TURNED, MASKED, FRAME = range(5)
COMMON, PART = 7, 8             # pages
FIRST = colours.firsts(colours.COMMON, colours.COMMON_FIRST)
HUES = ['grey', 'blue', 'red', 'magenta', 'green', 'cyan', 'gold', 'grey']


def bits_of(mem, kind, at, wide, rows):
    """The original's bits as rows of 0, 1, or None where it is clear."""
    if kind == MASKED:
        return [[None if v == figures.CLEAR else v - 1 for v in r] for r in figures.figure(mem, at, wide, rows)]
    out = []
    for y in range(rows):
        if kind == FRAME:                       # 4 wide from 3 bytes, then two posts
            a = at + y // 2 * 6
            row = ([mem[a], mem[a + 1], mem[a + 1], mem[a + 2]] if not y & 1 else [mem[a + 5], mem[a + 4], mem[a + 4], mem[a + 3]]) if y < 8 else None
        else:
            row = list(mem[at:at + wide])
            at += wide
            if kind == TURNED and y & 1:
                row.reverse()
        out.append([None] * 32 if row is None else [b >> i & 1 for b in row for i in range(7, -1, -1)])
    return out


def relief(px, x, y):
    """-1, 0 or 1: how the light falls on a set pixel."""
    def at(i, j):
        return px[j][i] == 1 if 0 <= j < len(px) and 0 <= i < len(px[0]) else False
    lit, dim = (not at(x, y - 1)) + (not at(x - 1, y)), (not at(x, y + 1)) + (not at(x + 1, y))
    return (lit > dim) - (dim > lit)


def by_attributes(px, attrs, wide):
    """A picture with an attribute for each cell of 8 x 8."""
    out = []
    for y, r in enumerate(px):
        row = []
        for x, v in enumerate(r):
            a = attrs[y // 8 * wide + x // 8]
            ink, paper = a & 7, a >> 3 & 7
            if v:
                row.append(FIRST[HUES[ink]] + (5 if a & 64 else 4) + relief(px, x, y) if ink else FIRST['grey'])
            else:
                row.append(FIRST[HUES[paper]] + 3 + (y % 8 < 3) if paper else 0)
        out.append(row)
    return out


def by_rule(px, rule):
    return [[CLEAR if v is None else rule(x, y, v, relief(px, x, y)) for x, v in enumerate(r)] for y, r in enumerate(px)]


def metal(hue, dark=0, light=5):
    return lambda x, y, v, l: FIRST[hue] + (min(7, light + l) if v else dark)


def penguin(x, y, v, l):
    if y > 20:
        return FIRST['gold'] + (5 + l if v else 1)
    return FIRST['grey'] + (6 + l if v else 0) if y > 7 or v == 0 else FIRST['blue'] + 5 + l


def robin(x, y, v, l):
    """He hangs in ropes. The last box that has the pixel counts."""
    skin = colours.firsts(colours.SPRITES, colours.SPRITE_FIRST)['skin']
    ramp = FIRST['grey']
    for x0, y0, x1, y1, to in ((3, 4, 27, 23, skin), (6, 14, 21, 23, FIRST['red']), (10, 4, 19, 7, FIRST['grey']), (10, 7, 19, 13, skin),
                               (6, 24, 22, 25, FIRST['gold']), (6, 26, 21, 31, FIRST['green']), (6, 32, 21, 41, skin), (4, 42, 24, 47, FIRST['green']),
                               (22, 24, 27, 47, FIRST['gold'])):
        if x0 <= x <= x1 and y0 <= y <= y1:
            ramp = to
    return ramp + (5 + l if v else 0)


def tv(x, y, v, l):
    if x < 3 or x > 20 or y < 3 or y > 13:
        return FIRST['grey'] + (5 + l if v else 0)
    return FIRST['cyan'] + (6 if v else 1 + (y & 1))


class Pages:
    """8K pages of finished pictures and the same bytes made from the original's bits."""

    def __init__(self, count):
        self.done = [bytearray([CLEAR] * PAGE) for _ in range(count)]
        self.bits = [bytearray(PAGE) for _ in range(count)]
        self.table, self.at = [], [0] * count

    def linear(self, page, mem, src, count, rows):
        """count bytes of 8 pixels, one after the other."""
        off = self.at[page]
        flat = [v for r in rows for v in r]
        assert len(flat) == count * 8 and off + len(flat) <= PAGE, (page, off, len(flat))
        self.done[page][off:off + len(flat)] = bytes(flat)
        for i in range(count):
            for b in range(8):
                self.bits[page][off + i * 8 + b] = 255 if mem[src + i] >> (7 - b) & 1 else 0
        self.table.append((page, off, LINEAR, src, count & 255, count >> 8, 0))
        self.at[page] += len(flat)
        return off

    def tiles(self, page, mem, kind, src, wide, rows, painted, across=None, down=None):
        """A picture in tiles of 16 x 16, for the pattern memory. Returns its offset."""
        across, down = across or (wide + 1) // 2, down or (rows + 15) // 16
        off = self.at[page]
        assert off + across * down * 256 <= PAGE, (page, off)
        px = bits_of(mem, kind, src, wide, rows)
        for y, r in enumerate(px):
            for x, v in enumerate(r):
                a = off + (y // 16 * across + x // 16) * 256 + y % 16 * 16 + x % 16
                self.done[page][a] = painted[y][x]
                self.bits[page][a] = 0x55 if v is None and kind == MASKED else 255 if v else 0
        self.table.append((page, off, kind, src, wide, rows, across))
        self.at[page] += across * down * 256
        return off

    def masks(self):
        return b''.join(bytes(a ^ b for a, b in zip(d, o)) for d, o in zip(self.done, self.bits))


def icon(mem, at):
    return by_attributes(bits_of(mem, PLAIN, at, 2, 16), mem[at + 32:at + 36], 2)


ICONS = range(0xE0A2, 0xE22E, 36)


def common_pages():
    mem, p, places = orig.part(1).mem, Pages(COMMON), {}
    man, _ = figures.frames(1)
    for i, (a, rows) in enumerate(sorted(man.items())):
        wide, high = figures.SIZES.get(a, (4, 48))
        places[a] = i // 5, p.tiles(i // 5, mem, MASKED, a, wide, high, rows, 2, 3)
    for a in ICONS:
        p.tiles(5, mem, PLAIN, a, 2, 16, icon(mem, a))
    for i in range(4):
        a = 0xDC40 + 0x20 * i
        p.tiles(5, mem, MASKED, a, 2, 8, by_rule(bits_of(mem, MASKED, a, 2, 8), metal('cyan')))
    p.tiles(5, mem, MASKED, 0xE366, 3, 16, by_rule(bits_of(mem, MASKED, 0xE366, 3, 16), metal('gold', 1)))
    door = by_rule(bits_of(mem, FRAME, 0xE22E, 4, 48), metal('gold'))
    for y in range(8, 48):                      # its two posts are all ours
        for x0 in (1, 25):
            for i, tone in enumerate((0, 3, 6, 5, 3, 0)):
                door[y][x0 + i] = FIRST['gold'] + tone - (tone > 1 and y % 8 == 7)
    p.tiles(5, mem, FRAME, 0xE22E, 4, 48, door)
    px = bits_of(mem, PLAIN, 0x8B08, 19, 40)
    p.linear(6, mem, 0x8B08, 19 * 40, [[0 if not v else FIRST['gold'] + 3 + (39 - y) // 9 + (relief(px, x, y) > 0)
             if x < 146 and y < 33 or y < 8 else FIRST['blue'] + 3 for x, v in enumerate(r)] for y, r in enumerate(px)])
    return p, places


def part_pages(part):
    mem, p = orig.part(part).mem, Pages(PART)
    for n in range(4):
        _, tiles = scenery.paint(part, n)
        p.linear(n, mem, level(part, n)['chars'], 1024, [r for t in tiles for r in t])
    _, foes = figures.frames(part)
    for i, (a, rows) in enumerate(sorted(foes.items())):
        p.tiles(4 + i // 5, mem, MASKED, a, 4, 48, rows)
    for i in range(24):                         # the things
        a = 0xDEF2 + 18 * i
        p.tiles(6, mem, PLAIN, a, 2, 8, by_attributes(bits_of(mem, PLAIN, a, 2, 8), mem[a + 16:a + 18], 2))
    for a in (0xE640, 0xE670):
        p.tiles(6, mem, TURNED, a, 3, 16, by_rule(bits_of(mem, TURNED, a, 3, 16), tv))
    if part == 1:
        for a in range(0xE840, 0xEA80, 0x90):
            p.tiles(7, mem, MASKED, a, 3, 24, by_rule(bits_of(mem, MASKED, a, 3, 24), penguin))
        for a in (0xE4E6, 0xE516):
            p.tiles(7, mem, TURNED, a, 3, 16, by_rule(bits_of(mem, TURNED, a, 3, 16), tv))
    else:
        for i, a in enumerate(range(0xE840, 0xEA80, 0x48)):
            p.tiles(7, mem, MASKED, a, 3, 12, by_rule(bits_of(mem, MASKED, a, 3, 12), metal('green') if i > 3 else metal('grey', 1)))
        for a in (0x78F6, 0x791A):              # a bomb, and one that is out
            p.tiles(7, mem, PLAIN, a, 2, 16, icon(mem, a))
        for a in (0x5CF8, 0x5FE0):              # its light in the room
            p.tiles(6, mem, PLAIN, a, 1, 8, by_rule(bits_of(mem, PLAIN, a, 1, 8), metal('red', 0, 6)))
        for a in (0x7776, 0x7836):              # Robin in his ropes
            p.tiles(7, mem, PLAIN, a, 4, 48, by_rule(bits_of(mem, PLAIN, a, 4, 48), robin))
    return p


def nxp(palette):
    return bytes(b for r, g, bl in palette for b in (r << 5 | g << 2 | bl >> 1, bl & 1))


def c_table(name, p):
    out = ['const art_t %s[] = {' % name]
    out += ['    { %d, %d, %d, 0x%04X, %d, %d, %d },' % e for e in p.table]
    return out + ['    { 0xFF }', '};']


def main():
    common, places = common_pages()
    parts = [part_pages(1), part_pages(2)]
    data = common.masks() + parts[0].masks() + parts[1].masks()
    pals = b''.join(nxp(colours.level_palette(p, n)) for p in (1, 2) for n in range(4))
    pals += b''.join(nxp(colours.sprite_palette(p)) for p in (1, 2))
    fills = bytearray()
    for p in (1, 2):                            # each level: 7 fills of first index, top, bottom
        for n in range(4):
            first = colours.firsts(colours.LEVELS[p, n], colours.LEVEL_FIRST)
            f = colours.FILLS.get((p, n), {})
            for i in range(8):
                fills += bytes((first[f[i][0]], f[i][1], f[i][2], 0)) if i in f else bytes(4)
    last = pals + fills
    with open(os.path.join(ROOT, 'data', 'art.bin'), 'wb') as f:
        f.write(data + last + bytes(PAGE - len(last)))
    head = ['/* Written by tools/art/build.py. Do not edit. */', '#include "%s"', '']
    lines = [head[0], head[1] % '../view/arts.h', '']
    lines += c_table('arts_common', common) + [''] + c_table('arts_part1', parts[0]) + [''] + c_table('arts_part2', parts[1]) + ['']
    with open(os.path.join(ROOT, 'src', 'load', 'arts.c'), 'w') as f:
        f.write('\n'.join(lines))
    lines = [head[0], head[1] % 'arts.h', '']
    lines += ['/* Where the frames of Batman are, by their address. */', 'const frame_t man_frames[] = {']
    lines += ['    { 0x%04X, %d, %d },' % (a, pg, o) for a, (pg, o) in sorted(places.items())] + ['};', '']
    with open(os.path.join(ROOT, 'src', 'view', 'frames.c'), 'w') as f:
        f.write('\n'.join(lines))
    print('art.bin', len(data) + PAGE, 'common', common.at, 'part 1', parts[0].at, 'part 2', parts[1].at)
    if '--sheets' in sys.argv:
        pages = [(common, 5, 1), (parts[0], 6, 1), (parts[0], 7, 1), (parts[1], 6, 2), (parts[1], 7, 2)]
        im = Image.new('RGB', (32 * 18 * 2, len(pages) * 36 * 2), (70, 78, 84))
        for j, (p, n, k) in enumerate(pages):
            pal = [colours.rgb(c) for c in colours.sprite_palette(k)]
            pal[CLEAR] = (70, 78, 84)
            for i in range(32):
                t = Image.new('RGB', (16, 16))
                t.putdata([pal[v] for v in p.done[n][i * 256:i * 256 + 256]])
                im.paste(t.resize((34, 34), 0), (i * 36, j * 72))
        logo = Image.new('RGB', (152, 40))
        pal = [colours.rgb(c) for c in colours.level_palette(1, 0)]
        logo.putdata([pal[v] for v in common.done[6][:152 * 40]])
        im.paste(logo, (700, 0))
        im.save(os.path.join(ROOT, 'build', 'art', 'small.png'))


if __name__ == '__main__':
    main()
