#!/usr/bin/env python3
"""original.py [NEX]: looks for bytes of the original in the NEX and in each file that git
would take. It has the disk image and the unpacked memory of both parts, and lists each run
of 16 bytes or more that is in both, when it is not a run of a few values.
"""
import glob
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig                                                             # noqa: E402

LONG = 16


def main():
    os.chdir(ROOT)
    seen = {}
    for name, data in (('disk', orig.data()), ('part 1', orig.part(1).mem[0x5B00:]), ('part 2', orig.part(2).mem[0x5B00:])):
        for i in range(len(data) - LONG):
            row = data[i:i + LONG]
            if len(set(row)) > 5:
                seen.setdefault(row, (name, i))
    files = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], capture_output=True, text=True, check=True).stdout.split('\n')
    files = [f for f in files if f and os.path.isfile(f)] + (sys.argv[1:] or glob.glob('build/release/*.nex'))
    bad = 0
    for f in files:
        data, i = open(f, 'rb').read(), 0
        while i < len(data) - LONG:
            at = seen.get(data[i:i + LONG])
            if at:
                bad += 1
                print('%s: %d has the bytes of %s at %d: %s' % (f, i, *at, data[i:i + LONG].hex(' ')))
                i += LONG
            i += 1
    print(len(files), 'files,', bad, 'places')
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
