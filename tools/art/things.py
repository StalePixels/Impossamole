#!/usr/bin/env python3
"""Paints the pictures of the things: the player, what he takes, and the others.
usage: things.py [GROUP ...]

It reads the shapes from original/, so nothing of them is here. PARTS says what
each part of a picture is made of: first the whole, then boxes (x, y, x, y) over
it. The light comes from the top left. The PNGs go to art/, a sheet of each group
to build/art/. Needs Pillow and numpy."""
import os
import sys
import numpy as np
from PIL import Image
from colours import rgb

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from tables import BIG, COMMON, LEVELS, NAMES, OWN  # noqa: E402

CLEAR = 227
MATERIALS = {
    'fur':    '001 112 223 345 455 566 667 777',
    'suit':   '001 002 013 014 025 036 147 367',
    'cape':   '100 200 300 400 500 610 721 743',
    'glove':  '110 210 320 430 540 650 761 774',
    'nose':   '101 201 312 423 534 645 756 777',
    'steel':  '000 011 122 233 344 455 566 777',
    'gold':   '100 210 320 430 530 641 752 775',
    'smoke':  '111 122 233 344 455 566 677 777',
    'fire':   '200 300 500 610 720 740 761 777',
    'leaf':   '000 010 020 031 141 252 363 575',
    'wood':   '000 100 200 210 321 431 542 653',
    'ice':    '002 013 024 135 246 357 467 777',
    'bone':   '100 111 322 433 544 655 766 777',
    'skin':   '100 210 311 422 532 643 754 765',
    'night':  '000 001 001 012 013 124 235 346',
    'stone':  '000 111 122 222 333 444 555 666',
    'ghost':  '012 023 134 245 356 456 567 777',
    'orange': '100 200 310 420 530 640 751 763',
    'violet': '001 101 202 213 314 425 536 747',
    'cream':  '110 211 322 432 543 654 765 777',
    'mint':   '001 011 022 133 144 255 366 677',
    'plum':   '000 100 101 201 302 412 523 645',
}
FIRST = 8
ORDER = list(MATERIALS)


def index_of(name):
    return FIRST + 8 * ORDER.index(name)


def palette():
    p = [(0, 0, 0)] * 256
    for name in ORDER:
        p[index_of(name):index_of(name) + 8] = [tuple(int(c) for c in v) for v in MATERIALS[name].split()]
    p[CLEAR] = (7, 0, 7)
    return p


def monty(cape, gloves=(), boots=17, snout=20, neck=8, gun=None):
    """his white face, the suit below it, the cape on his back"""
    out = ['fur', (0, neck, 23, 20, 'suit')]
    out += [c + ('cape',) for c in cape] + [g + ('glove',) for g in gloves]
    out += [(0, boots, 23, 20, 'glove'), (snout, 2, 23, 7, 'nose')]
    if gun:
        out += [gun + ('steel',)]
    return out


GUN = (0, 9, 23, 15)
PARTS = {
    'common': {
        0x93D8: monty([(0, 9, 7, 17)], [(16, 8, 23, 13)]),
        0x9456: monty([(0, 8, 8, 18)], [(16, 8, 23, 13)]),
        0x94D4: monty([(3, 8, 8, 17)], [(12, 13, 17, 16)], snout=19),
        0x9552: monty([(1, 8, 10, 18)], [(17, 8, 23, 13)]),
        0x95D0: monty([(0, 9, 12, 18)], [(17, 9, 23, 13)], boots=16),
        0x964E: ['fur', (0, 8, 23, 18, 'cape'), (0, 19, 23, 20, 'glove')],
        0x96CC: monty([(0, 8, 9, 17)], [(19, 8, 23, 14)], boots=18, snout=19),
        0x974A: monty([(0, 8, 9, 16)], [(16, 7, 23, 12)], boots=14, snout=19),
        0x97C8: monty([(0, 2, 6, 7), (0, 8, 6, 14)], [(18, 7, 23, 12)], boots=15, snout=17),
        0x9846: monty([(0, 9, 10, 17)], [(18, 5, 23, 9)], boots=18, snout=18),
        0x98C4: monty([], boots=17, gun=GUN),
        0x9942: monty([], boots=17, gun=GUN),
        0x99C0: monty([], boots=17, gun=(0, 8, 23, 14), snout=19),
        0x9A3E: monty([], boots=17, gun=GUN),
        0x9ABC: monty([], boots=17, gun=GUN),
        0x9B3A: ['fur', (0, 8, 23, 18, 'cape'), (0, 2, 5, 8, 'steel'), (6, 6, 10, 9, 'steel'), (9, 10, 13, 13, 'steel'), (12, 14, 16, 17, 'steel'), (0, 19, 23, 20, 'glove')],
        0x9BB8: monty([], boots=16, gun=(0, 8, 23, 14), snout=19),
        0x9C36: monty([], boots=15, gun=(0, 8, 23, 12), snout=18),
        0x9CB4: ['stone', (0, 0, 23, 8, 'steel'), (4, 9, 20, 20, 'glove')],
        0x9D32: ['fur', (0, 14, 23, 20, 'suit'), (0, 18, 23, 20, 'glove'), (18, 6, 23, 12, 'nose')],
        0x9DB0: ['fur', (0, 15, 23, 20, 'suit'), (0, 18, 23, 20, 'glove'), (18, 7, 23, 13, 'nose')],
        0x9E2E: ['fire', (11, 0, 15, 15, 'ice')], 0x9E6E: ['fire', (10, 0, 15, 15, 'ice')], 0x9EAE: ['fire', (9, 0, 15, 15, 'ice')],
        0x9EEE: ['fire'], 0x9F2E: ['fire'], 0x9F6E: ['fire'],
        0x9FAE: ['steel'], 0x9FEE: ['steel', (7, 9, 15, 15, 'cape')], 0xA02E: ['steel', (7, 7, 15, 15, 'ice')],
        0xA06E: ['cape'], 0xA0AE: ['ice', (0, 0, 15, 3, 'cape')], 0xA0EE: ['gold', (0, 4, 4, 13, 'steel')], 0xA12E: ['glove'],
        0xA16E: ['wood', (4, 4, 12, 12, 'cream')],
        0xA1AE: ['smoke'], 0xA22C: ['smoke'], 0xA2AA: ['smoke'], 0xA328: ['smoke'],
        0xA3A6: ['glove'], 0xA424: ['glove'], 0xA4A2: ['fire'], 0xA520: ['wood'],
    },
    'klondike': {
        0xA59E: ['cape'], 0xA5DE: ['gold'], 0xA61E: ['ice'], 0xA65E: ['wood', (0, 2, 15, 6, 'gold'), (8, 8, 11, 11, 'steel')],
        **{a: ['violet'] for a in (0xA69E, 0xA6DE, 0xA71E)},
        **{a: ['leaf', (0, 9, 15, 15, 'mint')] for a in (0xA75E, 0xA79E, 0xA7DE)},
        **{a: ['cape', (10, 3, 15, 7, 'fur'), (0, 10, 15, 15, 'skin')] for a in (0xA81E, 0xA85E, 0xA89E)},
        0xA8DE: ['steel'],
        **{a: ['steel', (8, 0, 16, 1, 'cape'), (8, 5, 15, 9, 'ice'), (0, 15, 23, 20, 'cape')] for a in (0xA91E, 0xA99C, 0xAA1A)},
        **{a: ['bone'] for a in (0xAA98, 0xAB16, 0xAB94)},
        **{a: ['wood', (0, 0, 16, 3, 'gold'), (3, 4, 13, 7, 'skin'), (0, 8, 14, 15, 'cape'), (0, 16, 14, 20, 'suit'), (15, 7, 23, 20, 'steel')] for a in (0xAC12, 0xAC90, 0xAD0E)},
        **{a: ['plum', (0, 5, 5, 18, 'nose'), (14, 0, 23, 11, 'violet')] for a in (0xAD8C, 0xAE0A, 0xAE88)},
        0xAF06: ['steel', (4, 11, 19, 16, 'wood')], 0xAF84: ['steel', (0, 0, 23, 4, 'gold'), (3, 16, 20, 20, 'wood')],
        0xB002: ['stone'], 0xB080: ['wood'],
        0xB0FE: ['leaf', (6, 0, 16, 7, 'mint'), (0, 13, 23, 20, 'cape')], 0xB17C: ['leaf', (6, 0, 16, 7, 'mint'), (7, 13, 15, 19, 'fire')],
        0xB1FA: ['leaf', (7, 8, 16, 14, 'glove')],
    },
    'orient': {
        0xA59E: ['ice'], 0xA5DE: ['gold'], 0xA61E: ['cape'], 0xA65E: ['cream'], 0xA69E: ['violet'], 0xA6DE: ['violet'],
        **{a: ['wood', (3, 2, 9, 9, 'fire'), (0, 12, 15, 15, 'skin')] for a in (0xA71E, 0xA75E, 0xA79E, 0xA7DE)},
        0xA81E: ['cape', (5, 3, 17, 9, 'skin'), (15, 9, 23, 14, 'skin')],
        0xA89C: ['suit', (4, 0, 17, 7, 'skin')], 0xA91A: ['suit', (13, 1, 21, 9, 'skin')], 0xA998: ['suit', (6, 13, 19, 20, 'skin')], 0xAA16: ['suit', (1, 4, 9, 12, 'skin')],
        **{a: ['night', (5, 2, 10, 5, 'skin'), (14, 6, 23, 11, 'skin'), (0, 11, 13, 12, 'cape')] for a in (0xAA94, 0xAB12)},
        **{a: ['cape', (6, 0, 17, 5, 'skin'), (0, 13, 23, 20, 'night')] for a in (0xAB90, 0xAC0E)},
        0xAC8C: ['ghost'], 0xAD0A: ['wood'],
        **{a: ['cape', (6, 1, 19, 8, 'skin'), (0, 16, 23, 20, 'night')] for a in (0xAD88, 0xAE06)},
        **{a: ['leaf', (2, 0, 21, 4, 'gold'), (5, 4, 15, 7, 'skin'), (0, 16, 23, 20, 'wood')] for a in (0xAE84, 0xAF02)},
        **{a: ['orange', (10, 1, 20, 6, 'skin')] for a in (0xAF80, 0xAFFE)},
        0xB07C: ['leaf', (8, 5, 21, 13, 'cape')], 0xB0FA: ['leaf', (0, 0, 15, 6, 'mint')], 0xB178: ['leaf', (15, 0, 23, 17, 'mint')], 0xB1F6: ['leaf', (4, 6, 11, 11, 'bone')],
    },
    'amazon': {
        0xA59E: ['gold'], 0xA5DE: ['leaf'], 0xA61E: ['violet'], 0xA65E: ['orange'], 0xA69E: ['leaf', (10, 6, 15, 9, 'cape')], 0xA6DE: ['leaf', (10, 6, 15, 11, 'cape')],
        **{a: ['wood', (8, 1, 14, 6, 'skin')] for a in (0xA71E, 0xA75E)},
        0xA79E: ['stone'], 0xA81C: ['orange', (9, 1, 18, 8, 'skin')], 0xA89A: ['orange', (9, 1, 18, 8, 'skin')], 0xA918: ['orange', (5, 9, 15, 18, 'skin')],
        **{a: ['leaf', (10, 0, 23, 10, 'cape'), (0, 5, 7, 13, 'cape')] for a in (0xA996, 0xAA14)},
        0xAA92: ['stone'], 0xAB10: ['leaf', (14, 5, 20, 10, 'glove')], 0xAB8E: ['leaf', (14, 5, 20, 10, 'glove')], 0xAC0C: ['wood'],
        **{a: ['leaf'] for a in (0xAC8A, 0xAD08)}, **{a: ['plum'] for a in (0xAD86, 0xAE04, 0xAE82, 0xAF00)},
        0xAF7E: ['fire', (0, 10, 23, 16, 'cape')], 0xAFFC: ['fire'], 0xB07A: ['fire'], 0xB0F8: ['bone', (2, 3, 21, 15, 'cape')], 0xB176: ['stone'], 0xB1F4: ['stone'],
    },
    'iceland': {
        0xA59E: ['orange', (2, 0, 12, 6, 'nose')], 0xA5DE: ['nose', (6, 11, 10, 15, 'wood')], 0xA61E: ['fur', (0, 0, 10, 3, 'night'), (2, 7, 9, 8, 'cape')], 0xA65E: ['ice'],
        0xA69E: ['fur', (0, 0, 15, 7, 'steel')], 0xA6DE: ['steel', (9, 7, 15, 15, 'fur')],
        **{a: ['night', (4, 6, 11, 15, 'fur'), (9, 1, 15, 5, 'orange')] for a in (0xA71E, 0xA75E)},
        0xA79E: ['mint'], 0xA7DE: ['mint'], 0xA81E: ['ice'],
        **{a: ['wood', (2, 0, 15, 8, 'cape'), (9, 3, 16, 8, 'skin')] for a in (0xA89C, 0xA91A)},
        0xA998: ['cape', (0, 0, 23, 3, 'gold'), (9, 4, 14, 14, 'ice'), (0, 16, 23, 20, 'steel')], 0xAA16: ['cape', (0, 0, 23, 3, 'gold'), (9, 4, 14, 14, 'ice'), (0, 16, 23, 20, 'steel')],
        0xAA94: ['cape', (6, 1, 18, 6, 'fur'), (0, 15, 23, 20, 'steel')],
        **{a: ['suit', (4, 1, 16, 7, 'fur'), (11, 2, 17, 7, 'skin'), (19, 0, 23, 20, 'steel')] for a in (0xAB12, 0xAB90)},
        **{a: ['gold', (4, 1, 18, 6, 'steel'), (0, 17, 23, 20, 'wood')] for a in (0xAC0E, 0xAC8C)},
        0xAD0A: ['ice'], 0xAD88: ['fur'], 0xAE06: ['fur'], 0xAE84: ['ice'], 0xAF02: ['ice'], 0xAF80: ['ice'], 0xAFFE: ['ghost'], 0xB07C: ['ghost'],
        0xB0FA: ['suit', (0, 14, 23, 17, 'glove')], 0xB178: ['steel'], 0xB1F6: ['stone'],
    },
    'bermuda': {
        0xA59E: ['bone'], 0xA5DE: ['fur'], 0xA61E: ['wood', (0, 2, 15, 6, 'gold'), (8, 8, 11, 11, 'steel')], 0xA65E: ['leaf'],
        **{a: ['fur', (8, 0, 15, 12, 'gold')] for a in (0xA69E, 0xA6DE, 0xA71E)}, 0xA75E: ['mint'], 0xA79E: ['mint'], 0xA7DE: ['fire'],
        0xA81E: ['orange'], 0xA89C: ['wood'], 0xA91A: ['wood'], 0xA998: ['wood'], 0xAA16: ['gold', (3, 1, 20, 8, 'night'), (0, 15, 23, 20, 'steel')],
        0xAA94: ['steel', (3, 7, 18, 13, 'wood')], **{a: ['cape', (6, 1, 15, 9, 'steel'), (18, 7, 23, 20, 'gold')] for a in (0xAB12, 0xAB90, 0xAC0E)},
        **{a: ['gold', (6, 0, 15, 6, 'steel'), (9, 2, 13, 5, 'ice'), (0, 17, 23, 20, 'night')] for a in (0xAC8C, 0xAD0A)},
        **{a: ['ghost'] for a in (0xAD88, 0xAE06)}, **{a: ['cream', (9, 1, 18, 9, 'leaf')] for a in (0xAE84, 0xAF02)},
        **{a: ['cape', (2, 0, 15, 4, 'night'), (6, 5, 14, 9, 'skin'), (13, 10, 21, 16, 'steel')] for a in (0xAF80, 0xAFFE)},
        0xB07C: ['gold'], 0xB0FA: ['gold'], 0xB178: ['violet', (2, 0, 20, 7, 'mint')], 0xB1F6: ['violet', (2, 0, 21, 7, 'mint')],
    },
}


def shape(m, at, size):
    """the mask (1 where the thing is) and the set pixels"""
    b = m[at - 0x6C00:at - 0x6C00 + size]
    bits = lambda *n: [v for i in n for v in (b[i] >> s & 1 for s in range(7, -1, -1))]
    if size == BIG:
        rows = range(0, size, 6)
        mask, ink = [bits(r + 2, r + 1, r) for r in rows], [bits(r + 3, r + 5, r + 4) for r in rows]
    else:
        rows = range(0, size, 4)
        mask, ink = [bits(r + 1, r) for r in rows], [bits(r + 3, r + 2) for r in rows]
    ink = np.array(ink, bool)
    return ~np.array(mask, bool) | ink, ink


def move(a, dy, dx):
    out = np.zeros_like(a)
    h, w = a.shape
    out[max(0, -dy):h - max(0, dy), max(0, -dx):w - max(0, dx)] = a[max(0, dy):h - max(0, -dy), max(0, dx):w - max(0, -dx)]
    return out


def paint(parts, body, ink):
    h, w = ink.shape
    what = np.full((h, w), index_of(parts[0]))
    for x0, y0, x1, y1, name in parts[1:]:
        what[y0:y1 + 1, x0:x1 + 1] = index_of(name)
    up, left, down, right = (move(ink, *d) for d in ((-1, 0), (0, -1), (1, 0), (0, 1)))
    tone = np.full((h, w), 5.0)
    tone += np.where(~up, 1.3, 0) + np.where(~left, 0.5, 0) - np.where(~down, 1.2, 0) - np.where(~right, 0.8, 0)
    ys = np.nonzero(body.any(1))[0]
    if len(ys):
        tone += np.interp(np.arange(h), (ys[0], ys[-1]), (0.5, -0.7))[:, None]
    tone = np.clip(np.rint(tone), 2, 7).astype(int)
    # a dark pixel: the outline is the darkest, a line inside is a step lighter,
    # and dither is a middle tone
    around = sum(move(ink, *d).astype(int) for d in ((-1, 0), (0, -1), (1, 0), (0, 1)))
    edge = body & ~ink & ~(move(body, -1, 0) & move(body, 1, 0) & move(body, 0, -1) & move(body, 0, 1))
    dark = np.where(edge, 0, np.where((around >= 3) & (what != index_of('fur')), 3, 1))
    v = what + np.where(ink, tone, dark)
    return np.where(body, v, CLEAR).astype(np.uint8)


def main():
    tape = open(os.path.join(ROOT, 'original', 'IMPOSSAM.TAP'), 'rb').read()
    flat = [v for c in palette() for v in rgb(c)]
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    for group in sys.argv[1:] or ['common'] + list(NAMES):
        level = NAMES.index(group) if group in NAMES else 0
        m = tape[LEVELS[level]:LEVELS[level] + 0x51DF]
        folder = os.path.join(ROOT, 'art', group)
        os.makedirs(folder, exist_ok=True)
        done = []
        for at, n, size in COMMON if group == 'common' else OWN[level]:
            for a in range(at, at + n * size, size):
                if a not in PARTS[group]:
                    raise SystemExit('%s/%04x has no parts' % (group, a))
                body, ink = shape(m, a, size)
                im = Image.fromarray(paint(PARTS[group][a], body, ink))
                im.putpalette(flat)
                im.save(os.path.join(folder, '%04x.png' % a))
                done.append(im)
        sheet = Image.new('P', (12 * 26, (len(done) + 11) // 12 * 23), CLEAR)
        sheet.putpalette(flat[:CLEAR * 3] + [90, 110, 140] + flat[CLEAR * 3 + 3:])
        for i, im in enumerate(done):
            sheet.paste(im, (i % 12 * 26 + 1, i // 12 * 23 + 1))
        sheet.resize((sheet.width * 4, sheet.height * 4), 0).save(os.path.join(ROOT, 'build', 'art', group + '_things.png'))
        print(group, len(done), 'pictures')


if __name__ == '__main__':
    main()
