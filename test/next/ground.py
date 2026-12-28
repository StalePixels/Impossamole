#!/usr/bin/env python3
"""Layer 2 on the Next, pixel by pixel, against the characters that tools/art made.
usage: ground.py LEVEL ... after the plan `ground` for each. Needs Pillow and
original/ (the kinds of the characters)."""
import glob
import os
import sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from tables import LEVELS, NAMES  # noqa: E402


def main():
    bad = 0
    tape = open(os.path.join(ROOT, 'original', 'IMPOSSAM.TAP'), 'rb').read()
    for level in map(int, sys.argv[1:]):
        halves = [Image.open(os.path.join(ROOT, 'art', NAMES[level] + '_ground', 'half%d.png' % h)).tobytes() for h in (1, 2)]
        chars, kinds = halves[0] + halves[1], tape[LEVELS[level] + 0x900:LEVELS[level] + 0xA00]
        belts = {0x73, 0x74} if level not in (2, 3) else set()
        for name in sorted(glob.glob(os.path.join(ROOT, 'build', 'test', 'ground%d' % level, 'ground*.bin'))):
            b = open(name, 'rb').read()
            cells, l2, x0, wrong = b[4:1412], b[1412:], b[1], []
            for row in range(1, 24):
                for col in range(32):
                    c = cells[(row + 4) * 44 + 4 + col]
                    if c in belts:
                        continue
                    front = kinds[c] & 128
                    for y in range(8):
                        for x in range(8):
                            got = l2[(row * 8 + y) * 256 + (x0 + col * 8 + x) % 256]
                            if got != chars[c * 64 + y * 8 + x] | front:
                                wrong.append((row, col))
            print('level', level, os.path.basename(name), 'column', b[2] | b[3] << 8, 'offset', x0, 'the same' if not wrong else 'DIFFERENT in %d cells, first %s' % (len(set(wrong)), wrong[0]))
            bad += bool(wrong)
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
