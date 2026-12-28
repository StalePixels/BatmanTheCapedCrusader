#!/usr/bin/env python3
"""Paints the loading screen in art/loading/screen.png: a ramp for each of the Spectrum's
colours, light from the left and above, and a middle shade where the original has a mesh.
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'map'))
import colours                                                          # noqa: E402
import orig                                                             # noqa: E402

R = colours.ramp
# Dark to light, for each colour: as paper and as ink, bright or not.
RAMPS = [
    R((0, 0, 0), (1, 1, 2)), R((0, 0, 2), (0, 1, 5), (2, 4, 7)), R((2, 0, 0), (6, 0, 0), (7, 3, 2)), R((2, 0, 2), (6, 1, 5), (7, 4, 7)),
    R((0, 2, 0), (0, 5, 1), (4, 7, 3)), R((0, 2, 3), (0, 4, 6), (3, 7, 7)), R((3, 1, 0), (7, 5, 0), (7, 7, 3)), R((2, 2, 2), (5, 5, 5), (7, 7, 7)),
]


def main():
    disk = orig.data()
    scr = b''.join(disk[o:o + n] for o, n in orig.pieces(orig.LOADING, 6912))
    bit = [[scr[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(192)]
    attr = [[scr[6144 + y * 32 + x] for x in range(32)] for y in range(24)]

    def hue(x, y):
        a = attr[y >> 3][x >> 3]
        return (a & 7 if bit[y][x] else a >> 3 & 7), a >> 6 & 1

    out = []
    for y in range(192):
        for x in range(256):
            h, bright = hue(x, y)
            if h == 0:
                near = [hue(i, j)[0] for i, j in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if 0 <= i < 256 and 0 <= j < 192]
                mesh = [n for n in near if n]
                if len(mesh) == len(near):      # one dark pixel in a mesh
                    out.append(1 + max(set(mesh), key=mesh.count) * 8 + 2)
                else:
                    out.append(1 + (1 if mesh and near[0] else 0))
                continue

            def same(i, j):
                return not (0 <= i < 256 and 0 <= j < 192) or hue(i, j)[0] != 0
            up, left, down, right = same(x, y - 1), same(x - 1, y), same(x, y + 1), same(x + 1, y)
            tone = 5 + bright
            if not (up or left or down or right):
                tone = 3 + bright
            else:
                tone += ((not up) + (not left) > (not down) + (not right)) - ((not down) + (not right) > (not up) + (not left))
                tone -= up and left and down and right and (y // 3 + x // 5) % 7 == 0
            out.append(1 + h * 8 + max(1, min(7, tone)))
    im = Image.new('P', (256, 192))
    pal = [(0, 0, 0)] * 256
    for i, r in enumerate(RAMPS):
        pal[1 + i * 8:9 + i * 8] = r
    im.putpalette([v for c in pal for v in colours.rgb(c)])
    im.putdata(out)
    path = os.path.join(ROOT, 'art', 'loading', 'screen.png')
    im.save(path)
    im.convert('RGB').resize((768, 576), 0).save(os.path.join(ROOT, 'build', 'art', 'loading.png'))


if __name__ == '__main__':
    main()
