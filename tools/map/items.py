#!/usr/bin/env python3
"""Writes map.json: what each byte of the disk is.

The parts are packed, so an item of a part has its address in memory, and `pieces` has the
places in the file that its bytes come from. A run is one place for many addresses.
"""
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'art'))
import orig                                                             # noqa: E402
import tiles                                                            # noqa: E402

# Tables of both parts: id, kind, (address, length) in part 1 and in part 2, what uses it.
TABLES = [
    ('sound/pitches', 'table', (0x8003, 0x2F), (0x8003, 0x37), 'the tune: loops for a wave, from note 1 on'),
    ('keys/actions', 'code', (0x8064, 12), (0x8064, 12), 'the five choices of the menu'),
    ('keys/names', 'table', (0x8070, 40), (0x8070, 40), 'the letter of each key'),
    ('keys/sets', 'table', (0x8098, 0x33), (0x8098, 0x33), 'half row and mask: own keys, cursor, Sinclair, numbers'),
    ('sound/tune', 'music', (0x854B, 0x26E), (0x8553, 0x26E), 'three voices: lists, then parts'),
    ('title/logo', 'bitmap', (0x8B08, 760), (0x8B08, 760), '19 bytes wide, 40 rows'),
    ('state/system', 'variables', (0x8E00, 0x80), (0x8E00, 0x80), 'random numbers, the panel, Batman'),
    ('text/steps', 'table', (0x8E70, 16), (0x8E70, 16), 'the way to the next letter'),
    ('text/codes', 'table', (0x8E80, 44), (0x8E80, 44), 'handlers of the text codes'),
    ('rules/states', 'table', (0x8EAC, 20), (0x8EAC, 20), 'handlers of what Batman does'),
    ('rules/keys', 'table', (0x8EC0, 64), (0x8EC0, 64), 'handlers for each set of keys when he stands'),
    ('figures/poses', 'table', (0x8F00, 240), (0x8F00, 240), '6 bytes: x, y, picture, rows and mirror, steps'),
    ('state/game', 'variables', (0x8FF0, 0x65), (0x8FF0, 0x63), 'the game, the foes, the things here, the shots'),
    ('rules/foes', 'table', (0x9055, 22), (0x9053, 22), 'handlers of the large foes, then of the small ones'),
    ('rules/pointer', 'table', (0x906B, 32), (0x9069, 32), 'steps of the pointer'),
    ('figures/steps', 'table', (0x908B, 0x43), (0x9089, 0x43), 'the picture of a pose for each x'),
    ('rules/turns', 'table', (0x90CE, 16), (0x90CC, 16), 'the side for each direction'),
    ('rules/scores', 'table', (0x90DE, 24), (0x90DC, 24), 'percent for each thing'),
    ('status/places', 'table', (0x9100, 0x2A), (0x9100, 0x2A), 'x and y of 7 pictures and 10 pockets'),
    ('status/pictures', 'table', (0x912A, 0x34), (0x912A, 0x34), 'their bytes'),
    ('rooms/levels', 'table', (0x915E, 96), (0x915E, 112), 'step, blocks with a meaning, and the tables of a level'),
    ('sound/list', 'table', (0x91C4, 22), (0x965A, 22), 'the sounds'),
    ('rules/jump', 'table', (0x91D9, 9), (0x91D5, 9), 'heights of a jump'),
    ('rules/doors', 'table', (0x92AA, 12), (0x929C, 12), 'where foes come in'),
    ('rules/exits', 'table', (0x928A, 32), (0x927C, 32), 'the way through the map'),
    ('rules/links', 'table', (0x92D6, 28), (0x92A8, 80), 'from a level to another: level, cell, x, y'),
    ('rules/hunter', 'table', (0x92F2, 8), (0x93EC, 8), 'its ways: exit bit, exit'),
    ('rooms/maps', 'table', (0x9300, 0xE6), (0x9300, 0xEC), 'the maps of the levels'),
    ('rules/hits', 'table', (0x93E6, 12), (0x90F4, 12), 'pose and reach of each blow'),
    ('text/small', 'font', (0x9400, 210), (0x9400, 210), '42 letters of 5 rows. A clear bit is ink'),
    ('text/small-widths', 'table', (0x94D2, 42), (0x94D2, 42), ''),
    ('rules/things', 'table', (0x9500, 48), (0x9500, 48), 'handlers of the things'),
    ('rules/moves', 'table', (0x9530, 46), (0x9530, 46), 'poses of a blow, a throw and a kick'),
    ('sound/effects', 'sound', (0x955E, 64), (0xE800, 64), 'a byte for each frame, FF at the end'),
    ('text/names', 'text', (0x959E, 0x80), (0x955E, 0x7E), 'the names of the things'),
    ('rules/places', 'table', (0x961E, 96), (0x95DC, 96), 'the things at the start: level, cell, x, y'),
    ('sound/plays', 'sound', (0x967E, 0x1D), (0x9670, 0x0F), 'the trumpet; the mouth organ'),
    ('rooms/records', 'table', (0x96BE, 0x9B68 - 0x96BE), (0x96A9, 0x9B0E - 0x96A9), 'exits, place, time, blocks, caption'),
    ('status/icons', 'bitmap', (0xE0A2, 396), (0xE0A2, 396), '11 of 16 x 16, each with 4 attributes'),
    ('things/pictures', 'bitmap', (0xDEF2, 432), (0xDEF2, 432), '24 of 16 x 8, each with 2 attributes'),
    ('things/shelf', 'bitmap', (0xE22E, 24), (0xE22E, 24), '4 wide, 8 rows'),
    ('screens/fades', 'table', (0xE246, 288), (0xE246, 288), '6 steps of 24 rows of 16 bits'),
    ('figures/pointer', 'bitmap', (0xE366, 384), (0xE366, 384), '4 copies of 24 x 16, each 2 pixels on'),
    ('figures/batarang', 'bitmap', (0xDC40, 128), (0xDC40, 128), '4 of 16 x 8'),
    ('things/screen', 'bitmap', (0xE640, 96), (0xE640, 96), 'a television, 2 of 24 x 16'),
    ('things/small-foes', 'bitmap', (0xE840, 576), (0xE840, 576), 'part 1: 4 of 24 x 24. Part 2: 8 of 24 x 12'),
]
ONLY = {
    1: [('things/tape', 'bitmap', 0xE4E6, 96, 'the television with the tape in it'), ('rooms/captions', 'text', 0x969B, 0x23, 'two captions that a thing puts in')],
    2: [('status/bombs', 'bitmap', 0x78F6, 72, 'a bomb, and one that is out'), ('screens/robin', 'bitmap', 0x7776, 384, '2 of 32 x 48'),
        ('rules/handlers', 'table', 0x91DE, 0x9E, 'handlers of the pictures, of the ends of a rope and of the blocks'),
        ('state/small', 'variables', 0x91CE, 7, 'the small foes'), ('figures/order', 'table', 0x963C, 30, 'cells of a figure that go under black'),
        ('screens/photo', 'table', 0x969D, 12, 'three figures: place and picture'), ('rules/bombs', 'table', 0x967F, 30, 'the cells with a bomb, then their places on the screen')],
}
MAN = [(0xBC00 + 0x180 * i, 4, 48) for i in range(12)] + [(0xCE00, 4, 48), (0xCF80, 4, 40), (0xD0C0, 4, 32)] + \
      [(0xD1C0 + 0x180 * i, 4, 48) for i in range(4)] + [(0xD7C0 + 0x120 * i, 3, 48) for i in range(4)] + [(0xDCC0, 4, 48)]
FOES = [(0xEA80, 4, 48), (0xEC00, 4, 48)] + [(a + 0x180 * i, 4, 48) for a in (0xED80, 0xF380) for i in range(4)]


def pieces(part, at, length):
    """The places in the file of the bytes from an address on."""
    offsets = sorted({part.src[a] for a in range(at, at + length)} - {-1})
    out = []
    for o in offsets:
        if out and sum(out[-1]) == o:
            out[-1][1] += 1
        else:
            out.append([o, 1])
    return [{'file': 1, 'offset': o, 'length': n} for o, n in out]


def disk_items():
    disk = orig.data()
    out = [('disk/header', 'disk', 0, 256, '42 tracks, one side')]
    at = 256
    where = {4: 'disk/menu', 1: 'disk/loading', 2: 'disk/part2', 3: 'disk/part1', 5: 'disk/part2', 6: 'disk/part1'}
    owner = {}
    for n, name in where.items():
        for o, l in orig.pieces(n):
            for i in range(o, o + l, 1024):
                owner[i] = name
    for t in range(disk[0x30]):
        size = disk[0x34 + t] * 256
        if not size:
            continue
        head, p = disk[at:at + 256], at + 256
        out.append(('disk/track%d' % t, 'disk', at, 256, 'the head of a track: its sectors'))
        for i in range(head[0x15]):
            info = head[0x18 + 8 * i:0x20 + 8 * i]
            n = info[6] | info[7] << 8
            name = owner.get(p)
            if not name:
                name = 'disk/boot' if (t, info[2]) == (0, 1) else 'disk/weak' if (t, info[2]) == (0, 2) else 'disk/catalogue' if (t, info[2]) == (0, 9) \
                    else 'disk/loader' if t == 0 else 'disk/unused'
            out.append(('%s-t%ds%d' % (name, t, info[2]), 'disk', p, n, ''))
            p += n
        at += size
    return [{'id': i, 'kind': k, 'pieces': [{'file': 1, 'offset': o, 'length': n}], 'used_by': u} for i, k, o, n, u in out]


def code_ranges(number):
    """[(first, length)] of the code that dis.py finds."""
    subprocess.run([sys.executable, os.path.join(HERE, 'dis.py'), str(number)], check=True, stdout=subprocess.DEVNULL)
    spans, name = [], None
    for l in open(os.path.join(orig.OUT, 'code%d.lst' % number)):
        if l.startswith('; references'):
            break
        if l.startswith('L'):
            name = True
        elif l.startswith('  '):
            a, n = int(l[2:6], 16), len(l[8:].split()[0]) // 2
            if spans and spans[-1][0] + spans[-1][1] == a and not name:
                spans[-1][1] += n
            else:
                spans.append([a, n])
            name = None
    return spans


def part_items(number):
    p, out, taken = orig.part(number), [], {}

    def add(name, kind, at, length, use='', **more):
        clash = {taken[a] for a in range(at, at + length) if a in taken}
        if clash:
            sys.exit('map: %s and %s are at the same place' % (name, sorted(clash)))
        for a in range(at, at + length):
            taken[a] = name
        out.append({'id': 'part%d-%s' % (number, name), 'kind': kind, 'pieces': pieces(p, at, length), 'address': '0x%04X' % at,
                    'length': length, 'used_by': use, **more})

    for n in range(4):
        l = tiles.level(number, n)
        blocks = max(max(b) for _, _, b in tiles.layouts(number, n)) + 1
        add('level%d/colours' % n, 'attributes', l['attrs'], 128, 'the attribute of each tile')
        add('level%d/tiles' % n, 'bitmap', l['chars'], 1024, '128 of 8 x 8')
        add('level%d/blocks' % n, 'table', l['blocks'], 16 * blocks, '4 x 4 tiles each')
    for a, w, h in MAN:
        add('batman/%04x' % a, 'bitmap', a, w * h * 2, 'its poses in figures/poses', width_bytes=w, height=h, masked=True)
    for a, w, h in FOES:
        add('foes/%04x' % a, 'bitmap', a, w * h * 2, 'its poses in figures/poses', width_bytes=w, height=h, masked=True)
    for name, kind, one, both, use in TABLES:
        at, length = (one, both)[number - 1]
        length = next((i for i in range(length) if at + i in taken), length)
        add(name, kind, at, length, use)
    for name, kind, at, length, use in ONLY[number]:
        length = next((i for i in range(length) if at + i in taken), length)
        add(name, kind, at, length, use)
    done = set()
    for n in range(4):                          # the blocks of the rooms
        l, mem = tiles.level(number, n), p.mem
        at = l['rooms']
        for i, (w, h, _) in enumerate(tiles.layouts(number, n)):
            lay = tiles.word(mem, at + 4 + (mem[at] >> 5 & 1))
            if lay not in done:
                done.add(lay)
                add('level%d/room-%04x' % (n, lay), 'table', lay, 1 + w * h, 'width and height, then the blocks')
            while mem[at] != 0xFF or mem[at + 1] != 0xFF:
                at += 1
            at += 2
    for at, length in code_ranges(number):
        a = at
        while a < at + length:
            if a in taken:
                a += 1
                continue
            b = a
            while b < at + length and b not in taken:
                b += 1
            add('code/%04x' % a, 'code', a, b - a, 'texts that a routine prints are inside its item')
            a = b
    return out, taken


def main():
    os.makedirs(orig.OUT, exist_ok=True)
    items = disk_items() + part_items(1)[0] + part_items(2)[0]
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


if __name__ == '__main__':
    main()
