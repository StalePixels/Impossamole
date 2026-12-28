#!/usr/bin/env python3
"""Paints the characters of the ground of every level.  usage: ground.py [LEVEL ...]

It reads the original's characters from original/, so nothing of them is here. It
paints on the whole map of a level, where it can see what is open air, what is a
wall and what is only dither, and then takes for each character what most of its
places say. The PNGs go to art/, and a view of the map to build/art/.
Needs Pillow and numpy."""
import os
import sys
import numpy as np
from PIL import Image
from colours import ramp, rgb

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NAMES = ('klondike', 'orient', 'amazon', 'iceland', 'bermuda')
LEVELS = (47800, 68768, 89736, 110704, 131672)
COLUMNS = 420
BLACK, BLUE, RED, PINK, GREEN, CYAN, YELLOW, WHITE = range(8)
SKY = 1
INSIDE = 2                      # the dark of a room, where a level has the sky outside

# (ink, paper, bright) of the original: the ramp of the ink and, when the paper is
# a thing too, that of the paper. '=' is one ramp for both, light and dark.
LOOK = (
    {(GREEN, BLACK, 0): 'moss', (GREEN, BLACK, 1): 'grass', (YELLOW, BLACK, 1): 'wood', (YELLOW, BLACK, 0): 'wood',
     (WHITE, BLACK, 1): 'steel', (WHITE, BLACK, 0): 'steel', (PINK, BLACK, 1): 'slime', (CYAN, BLACK, 1): 'ice', (CYAN, BLACK, 0): 'ice',
     (YELLOW, RED, 0): ('gold', 'red'), (YELLOW, RED, 1): ('gold', 'red'), (GREEN, RED, 0): ('grass', 'red'), (RED, BLACK, 0): 'red'},
    {(YELLOW, RED, 1): '=sand', (YELLOW, BLUE, 1): 'sand', (GREEN, BLACK, 1): 'leaf', (WHITE, BLUE, 1): 'cloud', (GREEN, BLUE, 1): 'bamboo',
     (WHITE, BLACK, 1): '=plaster', (WHITE, CYAN, 1): ('cloud', 'water'), (RED, BLACK, 1): 'bark', (GREEN, RED, 1): ('leaf', 'sand'),
     (YELLOW, BLACK, 1): 'gold', (YELLOW, CYAN, 1): ('sand', 'water'), (WHITE, YELLOW, 1): ('plaster', 'gold'), (YELLOW, GREEN, 1): ('gold', 'tile'),
     (RED, BLUE, 1): 'bark', (CYAN, BLUE, 1): 'water', (CYAN, BLACK, 1): 'water', (PINK, BLACK, 1): 'red', (WHITE, GREEN, 1): ('plaster', 'tile'),
     (BLACK, BLUE, 1): 'bark'},
    {(WHITE, BLACK, 1): 'stone', (WHITE, BLACK, 0): 'stone', (YELLOW, BLACK, 1): 'gold', (YELLOW, BLACK, 0): 'jungle', (GREEN, BLACK, 1): 'grass',
     (GREEN, BLACK, 0): 'leaf', (BLUE, BLACK, 1): 'dusk', (CYAN, BLUE, 1): '=water', (CYAN, BLACK, 0): 'ice', (CYAN, BLACK, 1): 'ice',
     (RED, BLACK, 1): 'red', (GREEN, BLUE, 1): ('grass', 'water')},
    {(WHITE, BLUE, 1): 'snow', (CYAN, BLUE, 1): '=cube', (YELLOW, RED, 1): '=log', (WHITE, RED, 1): ('snow', 'log'), (BLACK, BLUE, 1): 'iron',
     (GREEN, BLUE, 1): 'pine', (WHITE, BLACK, 1): 'snow', (RED, BLACK, 1): 'red', (YELLOW, BLUE, 1): 'gold', (BLACK, WHITE, 1): ('iron', 'snow')},
    {(WHITE, BLUE, 1): 'cloud', (YELLOW, RED, 1): '=sand', (WHITE, BLACK, 1): 'marble', (CYAN, BLUE, 1): 'sea', (RED, BLACK, 1): 'red',
     (YELLOW, BLUE, 1): 'rope', (YELLOW, RED, 0): '=brick', (BLACK, RED, 1): ('iron', 'red'), (RED, BLUE, 1): 'red', (WHITE, PINK, 1): ('cloud', 'pink'),
     (WHITE, RED, 1): ('cloud', 'red'), (WHITE, PINK, 0): ('cloud', 'pink'), (CYAN, RED, 1): ('sea', 'red'), (WHITE, BLACK, 0): 'marble',
     (GREEN, BLUE, 1): 'grass', (PINK, BLUE, 1): 'pink', (RED, BLACK, 0): 'red', (WHITE, CYAN, 1): ('cloud', 'sea')},
)
# how many pixels the air goes into the gaps of a wall
SEEP = (9, 6, 3, 3, 3)
AIR = ((BLACK,), (BLUE,), (BLACK,), (BLUE,), (BLUE, BLACK))     # papers that can be open air


def shift(a, dy, dx, fill=0):
    """a, moved so that out[y, x] is a[y + dy, x + dx]"""
    out = np.full_like(a, fill)
    h, w = a.shape
    out[max(0, -dy):h - max(0, dy), max(0, -dx):w - max(0, dx)] = a[max(0, dy):h - max(0, -dy), max(0, dx):w - max(0, -dx)]
    return out


def box(a, r):
    s = np.zeros(a.shape, float)
    for y in range(-r, r + 1):
        for x in range(-r, r + 1):
            s += shift(a.astype(float), y, x, 0)
    return s / (2 * r + 1) ** 2


def level_map(m):
    """for each pixel of the map: ink, colours, and its character"""
    base = 0x6C00
    get = lambda a, n: np.frombuffer(m[a - base:a - base + n], np.uint8)
    chars = np.unpackbits(get(0x6C00, 2048).reshape(256, 8), axis=1).reshape(256, 8, 8)
    colours = get(0x7400, 256)
    blocks = get(0x7600, 4096).reshape(256, 4, 4)
    grid = get(0x8A00, COLUMNS * 6).reshape(COLUMNS, 6)
    where = np.zeros((24, COLUMNS * 4), int)
    for c in range(COLUMNS):
        for r in range(6):
            where[r * 4:r * 4 + 4, c * 4:c * 4 + 4] = blocks[grid[c, r]]
    ink = chars[where].transpose(0, 2, 1, 3).reshape(192, COLUMNS * 32).astype(bool)
    return chars, colours, where, ink


def paint(n, tape):
    m = tape[LEVELS[n]:LEVELS[n] + 0x51DF]
    chars, colours, where, ink = level_map(m)
    big = np.repeat(np.repeat(colours[where], 8, 0), 8, 1)
    paper = big >> 3 & 7
    airy = np.isin(paper, AIR[n])
    clear = ~ink & airy
    # open air: a clear square of 5x5, and the clear pixels near it
    core = box(clear, 2) > 0.99
    air = np.zeros_like(clear)
    for y in range(-2, 3):
        for x in range(-2, 3):
            air |= shift(core, y, x)
    for _ in range(SEEP[n]):
        air |= clear & (shift(air, 1, 0) | shift(air, -1, 0) | shift(air, 0, 1) | shift(air, 0, -1))
    # dither: a pixel unlike its four neighbours and like its diagonals
    un = sum((shift(ink, y, x) != ink).astype(int) for y, x in ((1, 0), (-1, 0), (0, 1), (0, -1)))
    like = sum((shift(ink, y, x) == ink).astype(int) for y, x in ((1, 1), (-1, 1), (1, -1), (-1, -1)))
    seed = (un >= 3) & (like >= 3)
    dither = seed & (box(seed, 1) > 0.4)
    near = box(ink, 1)
    solid = ink | (~air)
    tone = np.where(ink, 4.6, 1.2)
    tone += np.where(ink, (near - 0.6) * 1.6, near * 1.4)
    tone += np.where(ink & shift(air, -1, 0), 1.7, 0) + np.where(ink & shift(air, 0, -1), 0.6, 0)
    tone += np.where(ink & ~shift(ink, -1, 0) & ~shift(air, -1, 0), 0.8, 0)
    tone -= np.where(ink & shift(air, 1, 0), 1.3, 0) + np.where(ink & shift(air, 0, 1), 0.7, 0)
    tone -= np.where(ink & ~shift(ink, 1, 0) & ~shift(air, 1, 0), 0.5, 0)
    tone = np.where(dither, 2.2 + box(ink, 2) * 2.4, tone)
    names, index = [], {}

    def ramp_at(name):
        if name not in index:
            index[name] = 8 + 8 * len(names)
            names.append(name)
        return index[name]

    out = np.zeros((256, 8, 8), np.uint8)
    for c in range(256):
        a = int(colours[c])
        look = LOOK[n].get((a & 7, a >> 3 & 7, a >> 6 & 1))
        ys, xs = np.nonzero(where == c)
        if look is None:
            if len(ys):
                print(NAMES[n], 'has no look for', a & 7, a >> 3 & 7, a >> 6 & 1, 'character %02X' % c)
            look = 'steel'
        if len(ys):
            pick = np.arange(len(ys))[:400]
            t = np.mean([tone[ys[i] * 8:ys[i] * 8 + 8, xs[i] * 8:xs[i] * 8 + 8] for i in pick], 0)
            sky = np.mean([air[ys[i] * 8:ys[i] * 8 + 8, xs[i] * 8:xs[i] * 8 + 8] for i in pick], 0) > 0.5
        else:                                   # a rule puts it there
            t = np.where(chars[c], 4.6, 1.2)
            sky = np.zeros((8, 8), bool)
        t = np.clip(np.rint(t), 0, 7).astype(int)
        on = chars[c].astype(bool)
        if isinstance(look, tuple):
            v = np.where(on, ramp_at(look[0]) + np.maximum(t, 3), ramp_at(look[1]) + np.clip(t + 2, 2, 5))
        elif look[0] == '=':
            v = ramp_at(look[1:]) + np.where(on, t, np.clip(t + 1, 1, 4))
        else:
            v = ramp_at(look) + np.where(on, np.maximum(t, 2), np.minimum(t, 2))
        out[c] = np.where(sky, INSIDE if n == 4 and not a >> 3 & 7 else SKY, v)
    if len(names) > 15:
        raise SystemExit('%s has %d ramps' % (NAMES[n], len(names)))
    return out, names, where


def palette_of(names, sky):
    p = [(0, 0, 0)] * 256
    p[SKY] = sky
    p[INSIDE] = (1, 0, 0)
    for i, name in enumerate(names):
        p[8 + 8 * i:16 + 8 * i] = ramp(name)
    return p


SKIES = ((0, 0, 1), (1, 3, 6), (1, 0, 2), (1, 3, 5), (1, 4, 7))


def main():
    tape = open(os.path.join(ROOT, 'original', 'IMPOSSAM.TAP'), 'rb').read()
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    for n in [NAMES.index(x) for x in sys.argv[1:]] or range(5):
        out, names, where = paint(n, tape)
        pal = palette_of(names, SKIES[n])
        flat = [v for c in pal for v in rgb(c)]
        folder = os.path.join(ROOT, 'art', NAMES[n] + '_ground')
        os.makedirs(folder, exist_ok=True)
        rows = out.reshape(2048, 8)
        for half in (0, 1):
            im = Image.fromarray(rows[half * 1024:half * 1024 + 1024].copy())
            im.putpalette(flat)
            im.save(os.path.join(folder, 'half%d.png' % (half + 1)))
        whole = out[where].transpose(0, 2, 1, 3).reshape(192, COLUMNS * 32)
        view = Image.new('P', (2048, 7 * 200))
        view.putpalette(flat)
        for i in range(7):
            view.paste(Image.fromarray(whole[:, i * 2048:i * 2048 + 2048].copy()), (0, i * 200))
        view.save(os.path.join(ROOT, 'build', 'art', NAMES[n] + '.png'))
        print(NAMES[n], len(names), 'ramps:', ' '.join(names))


if __name__ == '__main__':
    main()
