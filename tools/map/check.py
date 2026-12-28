#!/usr/bin/env python3
"""Decodes the whole tape through the map, and writes tools/map/map.json.
usage: check.py [PLACE OF THE TAPE]

It stops when a table leads to something that is not an item, or when two items
share a byte. It writes the texts to build/map/texts.txt, and at the end the
ranges of the file that are in no item."""
import json
import os
import sys
from tables import BIG, COMMON, LEVELS, LEVEL_AT, LEVEL_SIZE, NAMES, OWN, ROOT, SMALL

PROGRAM, PROGRAM_AT, PROGRAM_SIZE = 7087, 0x5E00, 0x9F00
SUB = 0xF6B5
TEXTS = (0xC7F2, 0xC7FD, 0xC814, 0xC820, 0xC82A, 0xC834, 0xC83C, 0xC849, 0xC85F, 0xC9A7, 0xCD19, 0xCD52, 0xD51E, 0xD52B, 0xD533,
         0xD53B, 0xD543, 0xD54B, 0xD606, 0xD610, 0xD61A, 0xD624, 0xD679, 0xD68A, 0xD69E, 0xD6B2, 0xE8A4, 0xE8B0, 0xE8BC, 0xE8C8,
         0xE8D4, 0xE8E0, 0xE8EC, 0xE8F8, 0xE904, 0xE910)
TABLES = {  # of the program: address: (length, what)
    0xCF5D: (40, 'scores: the last is that of a last monster'), 0xD1AB: (20, 'where a level starts'), 0xD1BF: (2, 'the belts'), 0xD6F1: (24, 'a jump'),
    0xDF2B: (22, 'a throw'), 0xDF41: (6, 'pictures of a kick'), 0xDF47: (24, 'an explosion'), 0xDF5F: (8, 'its pictures'), 0xDF67: (15, 'laser'),
    0xDF76: (15, 'power gun'), 0xE309: (19, 'turns of a shot'), 0xE401: (24, 'steps'), 0xE4EE: (14, 'smoke'), 0xE85F: (60, 'shops'), 0xE89B: (9, 'prices'),
    0xEAF7: (9, 'reach of a kick'), 0xEBF4: (12, 'strength of a shot'), 0xF2D1: (22, 'a press'), 0xF373: (11, 'directions'), 0xF506: (18, 'a bounce'),
    0xF8EC: (8, 'places of the worm'), 0xF99E: (6, 'parts of the dragon'), 0xFA61: (4, 'places of the face'), SUB: (5, 'first numbers of the levels'),
    0xCAA5: (58 * 8, 'font')}
AY = ((0x4CB, 12, 'tunes'), (0x4D7, 73, 'lists of patterns'), (0x520, 30, 'patterns, low'), (0x53E, 22, 'patterns, high'), (0x554, 48, 'chords'), (0x584, 80, 'sounds'),
      (0x5D4, 195, 'effects'), (0x697, 144, 'pitches'), (0, 0x4CB, 'patterns'))


class Map:
    def __init__(self, data):
        self.data, self.items, self.owner = data, [], {}

    def add(self, name, kind, at, length, address=None, **more):
        if at < 0 or at + length > len(self.data):
            sys.exit(name + ' is outside the file')
        for i in range(at, at + length):
            if i in self.owner:
                sys.exit('%s and %s share the byte %d' % (name, self.owner[i], i))
            self.owner[i] = name
        item = {'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': at, 'length': length}]}
        if address is not None:
            item['address'] = '0x%04X' % address
        self.items.append(dict(item, **more))


def word(b, a):
    return b[a] | b[a + 1] << 8


def path_length(b, a):
    """a list of distances with the code that ends it"""
    n = 0
    while b[a + n] < 0xFC:
        n += 1
        if n > 255:
            sys.exit('a path at %04X has no end' % a)
    return n + 1


def level(m, n):
    base = LEVELS[n] - LEVEL_AT
    b = bytes(LEVEL_AT) + m.data[LEVELS[n]:LEVELS[n] + LEVEL_SIZE]
    name = NAMES[n]
    add = lambda what, kind, a, z, **k: m.add('%s/%s' % (name, what), kind, base + a, z, a, **k)
    for what, a, z in (('characters', 0x6C00, 2048), ('colours', 0x7400, 256), ('kinds', 0x7500, 256), ('blocks', 0x7600, 4096), ('map', 0x8A00, 2520)):
        add(what, 'data', a, z)
    pictures = {}
    for at, count, size in COMMON + OWN[n]:
        for a in range(at, at + count * size, size):
            pictures[a] = size
            add('%04x' % a, 'bitmap', a, size, width_bytes=3 if size == BIG else 2, height=21 if size == BIG else 16, masked=True)
    a, last, used = 0x8600, 0, set()
    first = m.data[PROGRAM + SUB - PROGRAM_AT + n]
    while b[a] < 0x10:
        column = b[a] << 8 | b[a + 1]
        if column < last:
            print('%s: a thing that is not in the order of the columns, at %04X' % (name, a))
        last = column
        used.add(b[a + 3] if b[a + 3] < 10 else b[a + 3] - first)
        a += 4
    add('things', 'data', 0x8600, a + 2 - 0x8600)
    a = 0xB282
    while b[a] < 128:
        if b[a] > 1 or word(b, a + 1) >= 420 or word(b, a + 5) > 420 or b[a + 7] > 7:
            sys.exit('%s: a wrong way out at %04X' % (name, a))
        a += 8
    add('ways', 'data', 0xB282, a + 1 - 0xB282)
    if a + 1 < 0xB373:
        add('ways_left_over', 'unused', a + 1, 0xB373 - a - 1)
    add('paths', 'pointers', 0xB373, 68)
    boss = {0: (51, 52, 53, 54), 1: (50, 51, 52, 53), 2: (43, 44), 3: (55, 56), 4: (56, 57)}[n]
    records = max(used | set(boss)) + 1
    add('records', 'data', 0xB3B7, records * 26, count=records)
    for r in sorted(used | set(boss)):
        e = b[0xB3B7 + r * 26:0xB3B7 + r * 26 + 26]
        size = BIG if e[4] & 2 else SMALL
        frames = {0: 1, 2: 2, 3: 3, 4: 3, 0xFE: 3, 0xFC: 1, 0xFD: 1}.get(e[3])
        if frames is None:
            sys.exit('%s: record %d moves in an unknown way' % (name, r))
        for i in range(frames):
            if word(e, 0) + i * size not in pictures:
                sys.exit('%s: record %d has no picture at %04X' % (name, r, word(e, 0) + i * size))
        if e[21] in (2, 4):
            for t in (0xB373, 0xB395):
                p = word(b, t + 2 * e[13])
                if not 0xB3B7 + records * 26 <= p < LEVEL_AT + LEVEL_SIZE:
                    sys.exit('%s: record %d has a path at %04X' % (name, r, p))
    spans = {}
    for i in range(17):
        p, q = word(b, 0xB373 + 2 * i), word(b, 0xB395 + 2 * i)
        if p != 0xFFFF and q != 0xFFFF:
            z = path_length(b, p)
            spans[p] = max(z, spans.get(p, 0))
            spans[q] = max(z - 1 or 1, spans.get(q, 0))
    end = 0
    for p in sorted(spans):
        z = min([spans[p]] + [q - p for q in spans if q > p])
        if p >= end:
            add('path_%04x' % p, 'data', p, z)
            end = p + z
    return len(used), len(pictures)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'original', 'IMPOSSAM.TAP')
    data = open(path, 'rb').read()
    m, at, n = Map(data), 0, 0
    while at < len(data):                       # the blocks of the tape
        z, x = data[at] | data[at + 1] << 8, 0
        for v in data[at + 2:at + 2 + z]:
            x ^= v
        if x:
            sys.exit('the block at %d has a wrong checksum' % at)
        m.add('tape/start%d' % n, 'tape', at, 3)
        m.add('tape/end%d' % n, 'tape', at + 1 + z, 1)
        if z == 19:
            m.add('tape/header%d' % n, 'tape', at + 3, 17)
        elif z < 200:
            m.add('tape/small%d' % n, 'tape', at + 3, z - 2)
        at += 2 + z
        n += 1
    m.add('loading/screen', 'screen', 150, 6912, 0x4000)
    p = lambda a: PROGRAM + a - PROGRAM_AT
    texts = []
    for a in TEXTS:
        z = 1
        while data[p(a) + z - 1] < 128:
            z += 1
        m.add('texts/%04x' % a, 'text', p(a), z, a)
        texts.append('%04X %s' % (a, ''.join(chr(v & 127) for v in data[p(a):p(a) + z])))
    for a, (z, what) in TABLES.items():
        m.add('program/%04x' % a, 'data', p(a), z, a, what=what)
    for a, z, what in AY:
        m.add('sound/%03x' % a, 'data', p(0x5E80) + a, z, 0x5E80 + a, what=what)
    m.add('sound/code', 'code', p(0x5E80 + 0x727), 0xD78 - 0x727, 0x65A7)
    m.add('program/start128', 'code', p(0x5E00), 0x80, 0x5E00)
    m.add('program/first_level', 'unused', p(0x6BF8), 0xB282 - 0x6BF8, 0x6BF8, what='left over from the making of the game: levels load over it')
    m.add('program/first_level2', 'unused', p(0xB282), 0xBDDF - 0xB282, 0xB282, what='the same')
    code = [a for a in range(0xBDDF, 0xFD00) if p(a) not in m.owner]
    run = []
    for a in code + [None]:
        if run and a != run[-1] + 1:
            m.add('program/code_%04x' % run[0], 'code', p(run[0]), len(run), run[0])
            run = []
        run.append(a)
    for i, name in enumerate(NAMES):
        print(name, '%d kinds of thing in use, %d pictures' % level(m, i))
    os.makedirs(os.path.join(ROOT, 'build', 'map'), exist_ok=True)
    with open(os.path.join(ROOT, 'build', 'map', 'texts.txt'), 'w') as f:
        f.write('\n'.join(texts) + '\n')
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in sorted(m.items, key=lambda i: i['pieces'][0]['offset'])) + '\n]\n')
    print(len(m.items), 'items')
    start = None
    for i in range(len(data) + 1):
        free = i < len(data) and i not in m.owner
        if free and start is None:
            start = i
        elif not free and start is not None:
            k = max([k for k in range(5) if LEVELS[k] <= start], default=None)
            zero = not any(data[start:i])
            print('in no item: %d:%d%s%s' % (start, i - start, ', %s %04X' % (NAMES[k], start - LEVELS[k] + LEVEL_AT) if k is not None else '', ', all 0' if zero else ''))
            start = None


if __name__ == '__main__':
    main()
