#!/usr/bin/env python3
"""Checks map.json against the disk, and decodes its pictures to build/map/.

It stops at an item outside the file or with bytes that are not those of its address, at
two items in one place, at a pose with a picture that is no item, at a block or a tile that
is outside its table, and at a tune or a sound that does not end inside its item. Then it
lists the ranges of each part's memory that are in no item.
"""
import json
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'art'))
import figures                                                          # noqa: E402
import orig                                                             # noqa: E402
import tiles                                                            # noqa: E402

GREY = [(20, 90, 60), (0, 0, 0), (255, 255, 255)]


def fail(text):
    sys.exit('map: ' + text)


def spans(numbers):
    out = []
    for n in numbers:
        if out and out[-1][1] == n:
            out[-1][1] += 1
        else:
            out.append([n, n + 1])
    return out


def poses(number, known):
    mem = orig.part(number).mem
    for n in range(40):
        a = 0x8F00 + 6 * n
        at, flags, steps = tiles.word(mem, a + 2), mem[a + 4], mem[a + 5]
        if n in (28, 29):                       # the batarang and the pointer have tables of 4
            continue
        for i in range(8):
            p = at + tiles.word(mem, 0x9000 + steps + 2 * i)
            # the last kick and the foot sweep start inside a picture, some rows down
            if not any(k <= p < k + v for k, v in known.items()):
                fail('part %d: pose %d has a picture at %04x' % (number, n, p))
            if flags & 0x3F not in (0x10, 0x14, 0x18):
                fail('part %d: pose %d has %d rows' % (number, n, flags & 0x3F))


def rooms(number):
    mem, count = orig.part(number).mem, 0
    for n in range(4):
        l = tiles.level(number, n)
        for w, h, blocks in tiles.layouts(number, n):
            count += 1
            if not (2 <= w <= 7 and 1 <= h <= 4):
                fail('part %d level %d has a room of %d x %d' % (number, n, w, h))
            for b in blocks:
                if any(c > 127 for c in mem[l['blocks'] + 16 * b:l['blocks'] + 16 * b + 16]):
                    fail('part %d level %d: block %d has a tile above 127' % (number, n, b))
    return count


def tune(number, item):
    mem, at = orig.part(number).mem, int(item['address'], 16)
    end = at + item['length']
    for i, name in enumerate(('voice 1', 'voice 2', 'drums')):
        p = at + (0, 0x3C, 0x72)[i]
        while tiles.word(mem, p):
            q = tiles.word(mem, p)
            while mem[q] != 0x80:
                q += 2 if q + 2 <= end else fail('part %d: %s does not end' % (number, name))
            p += 2
        if tiles.word(mem, p + 2) < at:
            fail('part %d: %s starts again at %04x' % (number, name, tiles.word(mem, p + 2)))


def sounds(number):
    mem = orig.part(number).mem
    base = (0x91C4, 0x965A)[number - 1]
    for n in range(1, 11):
        at = tiles.word(mem, base + 2 * n)
        if 0xFF not in mem[at:at + 24]:
            fail('part %d: sound %d does not end' % (number, n))


def main():
    disk = orig.data()
    items = json.load(open(os.path.join(HERE, 'map.json')))
    owner, file_owner = {1: {}, 2: {}}, {}
    for t in items:
        for p in t['pieces']:
            if p['offset'] < 0 or p['length'] < 1 or p['offset'] + p['length'] > len(disk):
                fail('%s is outside the file' % t['id'])
            if t['kind'] == 'disk':
                for o in range(p['offset'], p['offset'] + p['length']):
                    if o in file_owner:
                        fail('%s and %s are at the same place' % (t['id'], file_owner[o]))
                    file_owner[o] = t['id']
        if 'address' not in t:
            continue
        number, at = int(t['id'][4]), int(t['address'], 16)
        part = orig.part(number)
        places = {o for p in t['pieces'] for o in range(p['offset'], p['offset'] + p['length'])}
        for a in range(at, at + t['length']):
            if a in owner[number]:
                fail('%s and %s are at the same place' % (t['id'], owner[number][a]))
            owner[number][a] = t['id']
            if part.src[a] >= 0 and (part.src[a] not in places or disk[part.src[a]] != part.mem[a]):
                fail('%s: the byte at %04x is not in its pieces' % (t['id'], a))
    for o in range(len(disk)):
        if o not in file_owner:
            fail('byte %d of the disk is in no item' % o)
    for number in (1, 2):
        known = {int(t['address'], 16): t['length'] for t in items if t['id'].startswith(('part%d-batman' % number, 'part%d-foes' % number))}
        poses(number, known)
        print('part %d: %d rooms' % (number, rooms(number)))
        tune(number, next(t for t in items if t['id'] == 'part%d-sound/tune' % number))
        sounds(number)
        for t in items:
            if t.get('masked') and t['id'].startswith('part%d' % number):
                px = figures.figure(orig.part(number).mem, int(t['address'], 16), t['width_bytes'], t['height'])
                im = Image.new('RGB', (len(px[0]), len(px)))
                im.putdata([GREY[v] for r in px for v in r])
                path = os.path.join(orig.OUT, t['id'] + '.png')
                os.makedirs(os.path.dirname(path), exist_ok=True)
                im.save(path)
        rest = [a for a in range(0x5B00, 0xF980) if a not in owner[number]]
        print('  in no item, %d bytes: %s' % (len(rest), ' '.join('%04x-%04x' % (a, b - 1) for a, b in spans(rest))))


if __name__ == '__main__':
    main()
