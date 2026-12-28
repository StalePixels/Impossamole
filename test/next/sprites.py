#!/usr/bin/env python3
"""The sprites of the Next against the pictures of tools/art: for each thing that
shows, the pixels in its patterns must be those of the picture that the rules ask
for.  usage: sprites.py LEVEL ... after the plan `sprites` for each. Needs Pillow."""
import glob
import os
import sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from tables import NAMES  # noqa: E402

SIZE, CLEAR = 16 + 128 + 16384, 227


def pictures(level):
    out = {}
    for group in ('common', NAMES[level]):
        for name in glob.glob(os.path.join(ROOT, 'art', group, '*.png')):
            im = Image.open(name)
            b, w, h = im.tobytes(), im.width, im.height
            rows = [b[y * w:y * w + w] + bytes([CLEAR]) * (32 - w) for y in range(h)] + [bytes([CLEAR]) * 32] * (32 - h)
            tile = lambda x, y: b''.join(r[x:x + 16] for r in rows[y:y + 16])
            out[int(os.path.basename(name)[:4], 16)] = [tile(0, 0)] if w == 16 else [tile(0, 0), tile(16, 0), tile(0, 16), tile(16, 16)]
    return out


def main():
    bad = 0
    for level in map(int, sys.argv[1:]):
        b = open(os.path.join(ROOT, 'build', 'test', 'sprites%d' % level, 'sprites.bin'), 'rb').read()
        want, seen, checked, late, wrong = pictures(level), set(), 0, 0, []
        for m in range(0, len(b), SIZE):
            shown, attributes, patterns = b[m:m + 16], b[m + 16:m + 144], b[m + 144:m + SIZE]
            for i in range(8):
                pic, a = shown[i * 2] | shown[i * 2 + 1] << 8, attributes[i * 16:i * 16 + 16]
                if not pic or not a[3] & 128:
                    continue
                if pic not in want:
                    wrong.append('no picture %04X' % pic)
                    continue
                n = a[3] & 63
                got = [patterns[(n + j) * 256:(n + j) * 256 + 256] for j in range(len(want[pic]))]
                if got == want[pic]:
                    checked += 1
                    seen.add(pic)
                elif any(got[:len(v)] == v for v in want.values()):
                    # the rules can be one pass ahead of the picture
                    other = next(k for k, v in want.items() if got[:len(v)] == v)
                    late += 1
                    if abs(other - pic) > 126 * 24:
                        wrong.append('thing %d asks for %04X and shows %04X' % (i, pic, other))
                else:
                    wrong.append('thing %d, picture %04X: other pixels' % (i, pic))
        print('level', level, 'right', checked, 'a pass behind', late, 'pictures', len(seen), 'the same' if not wrong and checked > 60 and len(seen) > 8 and late < checked / 3 else 'DIFFERENT ' + '; '.join(wrong[:5]))
        bad += bool(wrong) or checked <= 60 or len(seen) <= 8 or late >= checked / 3
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
