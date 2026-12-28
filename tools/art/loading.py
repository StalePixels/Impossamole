#!/usr/bin/env python3
"""Paints the loading screen, art/loading/screen.png. The two lines about the
sides of the tape are not in it. It reads the original's screen from original/.
Needs Pillow and numpy."""
import os
import numpy as np
from PIL import Image
from colours import rgb
from things import MATERIALS, move

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LOGO = 56
SKY = '001 001 001 002 002 002 012 012 013 013 023 024'.split()         # from the top down
GLOW = '100 200 201 302 312 413 523 634'.split()
INKS = {1: 'suit', 2: 'cape', 3: 'violet', 4: 'leaf', 5: 'ice', 6: 'glove', 7: 'fur'}
TAPE_LINES = (62, 168, 190, 188)
CLEAR = 227


def flood(free, seeds):
    """what of `free` can be reached from `seeds`"""
    got = seeds & free
    while True:
        new = got | (free & (move(got, 1, 0) | move(got, -1, 0) | move(got, 0, 1) | move(got, 0, -1)))
        if (new == got).all():
            return got
        got = new


def roomy(free, seeds):
    """the same, but not through a gap of a pixel or two"""
    room = free.copy()
    for y in range(-1, 2):
        for x in range(-1, 2):
            room &= move(free, y, x) | (move(np.ones_like(free), y, x) == 0)
    got = flood(room, seeds)
    for _ in range(2):
        got = got | (free & (move(got, 1, 0) | move(got, -1, 0) | move(got, 0, 1) | move(got, 0, -1)))
    return got


def main():
    b = open(os.path.join(ROOT, 'original', 'IMPOSSAM.TAP'), 'rb').read()[150:7062]
    ink, col = np.zeros((192, 256), bool), np.zeros((192, 256), int)
    for y in range(192):
        for c in range(32):
            v, a = b[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | c], b[6144 + y // 8 * 32 + c]
            for i in range(8):
                ink[y, c * 8 + i] = v >> (7 - i) & 1
                col[y, c * 8 + i] = a
    x0, y0, x1, y1 = TAPE_LINES
    ink[y0:y1, x0:x1] = False
    col[y0:y1, x0:x1] = 7
    pal, at = [(0, 0, 0)], {}

    def ramp(name, colours):
        if name not in at:
            at[name] = len(pal)
            pal.extend(tuple(int(c) for c in v) for v in colours)
        return at[name]

    out = np.zeros((192, 256), int)
    sky, glow = ramp('sky', SKY), ramp('glow', GLOW)
    rows = np.arange(192)[:, None] * np.ones((1, 256), int)
    seen = np.where(col >> 6 & 1, col & 7, col & 7)
    paper = col >> 3 & 7
    # the logo: letters in a red outline, on yellow
    top = rows < LOGO
    red = np.where(ink, seen == 2, paper == 2) & top
    border = np.zeros_like(ink)
    border[0, :] = border[LOGO - 1, :] = border[:LOGO, 0] = border[:LOGO, 255] = True
    outside = roomy(top & ~red, border)
    gold, cape = ramp('glove', MATERIALS['glove'].split()), ramp('cape', MATERIALS['cape'].split())
    out = np.where(outside, glow + np.clip((LOGO - 1 - rows) // 7, 0, 7), out)
    inside = top & ~red & ~outside
    lit = ~move(inside, -1, 0) | ~move(inside, 0, -1)
    out = np.where(inside, gold + np.clip(7 - rows // 9 + lit * 1, 2, 7), out)
    near = move(inside, 1, 0) | move(inside, -1, 0) | move(inside, 0, 1) | move(inside, 0, -1)
    out = np.where(red, cape + np.where(near, 1, np.clip(4 - rows // 16, 1, 4)), out)
    # the picture
    low = ~top
    border[:] = False
    border[LOGO, :] = border[191, :] = border[LOGO:, 0] = border[LOGO:, 255] = True
    air = roomy(low & ~ink & (paper == 0), border)
    out = np.where(air, sky + np.clip((rows - LOGO) // 11, 0, 11), out)
    un = sum((move(ink, *d) != ink).astype(int) for d in ((-1, 0), (1, 0), (0, -1), (0, 1)))
    dither = low & ~air & (un >= 3)
    for c, name in INKS.items():
        r = ramp(name, MATERIALS[name].split())
        here = low & ~air & (seen == c)
        tone = 5 + (~move(ink, -1, 0)).astype(int) - (~move(ink, 1, 0)).astype(int) - (~move(ink, 0, 1)).astype(int)
        if c == 7:
            tone = np.where(col & 64, tone + 1, tone - 1)
        out = np.where(here & ink, r + np.clip(tone, 2, 7), out)
        out = np.where(here & ~ink, ramp('suit', MATERIALS['suit'].split()), out)
        out = np.where(here & dither, r + 3, out)
    for c, name in INKS.items():        # paper of a colour is a thing too
        here = low & ~ink & (paper == c)
        out = np.where(here, ramp(name, MATERIALS[name].split()) + 5 + ~move(here, -1, 0) - ~move(here, 1, 0), out)
    assert len(pal) < CLEAR
    im = Image.fromarray(out.astype(np.uint8))
    im.putpalette([v for c in pal + [(0, 0, 0)] * (256 - len(pal)) for v in rgb(c)])
    os.makedirs(os.path.join(ROOT, 'art', 'loading'), exist_ok=True)
    im.save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))
    print(len(pal), 'colours')


if __name__ == '__main__':
    main()
