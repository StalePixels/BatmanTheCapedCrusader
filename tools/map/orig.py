"""The memory of the original's two parts, from the disk image.

part(1) and part(2) return a Part:
  mem    65536 bytes, as they are when the game starts at 0x8000
  src    for each address the offset of its byte in the file, or -1
  runs   the addresses that the unpacker fills from one byte of the file
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
DISK = os.path.join(ROOT, 'original', 'Batman The Caped Crusader.dsk')
OUT = os.path.join(ROOT, 'build', 'map')

# The loader's catalogue: number, first track, first sector, sectors. The
# sectors have 1024 bytes, and 5 are on a track.
CATALOGUE = {4: (3, 1, 7), 1: (17, 2, 8), 2: (4, 3, 32), 3: (10, 5, 32), 5: (18, 5, 7), 6: (20, 2, 7)}
FILES = {1: (3, 6), 2: (2, 5)}
MENU, LOADING = 4, 1

LOADED = 0x5DC0             # where the loader puts a part
MOVED = 0x34A               # and how far up it then moves it
UNPACK, UNPACKER = 0x6153, 0x610A
TOP = 0xFA0A                # the last byte of the move
START = 0x8000
SHIFT = 0x6180 - 0x5B00     # the unpacked program moves down by this


def data():
    with open(DISK, 'rb') as f:
        return f.read()


def track_places(disk):
    """{(track, sector id): offset}"""
    places, at = {}, 256
    for track in range(disk[0x30] * disk[0x31]):
        size = disk[0x34 + track] * 256
        if not size:
            continue
        head, p = disk[at:at + 256], at + 256
        for i in range(head[0x15]):
            info = head[0x18 + 8 * i:0x20 + 8 * i]
            places[track, info[2]] = p
            p += info[6] | info[7] << 8
        at += size
    return places


def pieces(number, length=None):
    """The place of a file of the catalogue: [[offset, length], ...]"""
    places = track_places(data())
    track, sector, count = CATALOGUE[number]
    out = []
    for _ in range(count):
        at = places[track, sector]
        if out and sum(out[-1]) == at:
            out[-1][1] += 1024
        else:
            out.append([at, 1024])
        sector += 1
        if sector == 6:
            track, sector = track + 1, 1
    if length is not None:
        for piece in out:
            piece[1] = min(piece[1], length)
            length -= piece[1]
        out = [p for p in out if p[1]]
    return out


class Part:
    def __init__(self, number):
        disk = data()
        self.number = number
        mem, src = bytearray(65536), [-1] * 65536
        first, second = FILES[number]
        at = LOADED + MOVED
        self.pieces = pieces(first) + pieces(second)
        for offset, length in self.pieces:
            for i in range(length):
                if at + i <= TOP:
                    mem[at + i], src[at + i] = disk[offset + i], offset + i
            at += length
        size = mem[0x6112] | mem[0x6113] << 8
        self.packed = size
        runs = set()
        hl, bc = UNPACK + size, size
        de = mem[hl] << 8 | mem[hl - 1]
        second_mark, mark = mem[hl - 2], mem[hl - 3]
        self.marks = mark, second_mark
        hl, bc = hl - 4, bc - 4
        # It works down from the top of memory, over its own input.
        while bc:
            if mem[hl] == mark and mem[hl - 1] == second_mark:
                value, vsrc, count = mem[hl - 2], src[hl - 2], mem[hl - 3] or 256
                hl -= 4
                for _ in range(count):
                    mem[de], src[de] = value, vsrc
                    runs.add(de)
                    de -= 1
                bc -= 4
            else:
                mem[de], src[de] = mem[hl], src[hl]
                runs.discard(de)
                hl, de, bc = hl - 1, de - 1, bc - 1
        self.low = de + 1
        for a in range(0x5B00, 0x5B00 + 0x9E80):
            mem[a], src[a] = mem[a + SHIFT], src[a + SHIFT]
            (runs.add if a + SHIFT in runs else runs.discard)(a)
        for a in range(0x5B00):
            mem[a], src[a] = 0, -1
        mem[0x80DF] = mem[0x80E0] = 0           # the start clears two bytes of its own code
        src[0x80DF] = src[0x80E0] = -1
        self.mem, self.src, self.runs = bytes(mem), src, runs


_parts = {}


def part(number):
    if number not in _parts:
        _parts[number] = Part(number)
    return _parts[number]
