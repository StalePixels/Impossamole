"""The rules beside the original's own code, pass by pass, with the same controls
and the same random numbers.  usage: rules.py LEVEL SEED PASSES [WAY]
WAY, a number, sends the player through that way out of the level first, and
keeps energy and money up. ORIGINAL names the tape."""
import ctypes
import os
import random
import subprocess
import sys
import tempfile
from original import Original, PASS, tape, raise_

HERE = os.path.dirname(os.path.abspath(__file__))
THING = {'x': (0, 2), 'y': (2, 1), 'pic': (3, 2), 'flags': (5, 1), 'frame': (6, 1), 'anim': (7, 1), 'kind': (8, 1), 'colour': (9, 1),
         'w': (10, 1), 'h': (11, 1), 'hp': (12, 1), 'score': (13, 1), 'flash': (14, 1), 'a': (15, 1), 'b': (16, 1), 'back': (17, 1),
         'now': (18, 1), 'dx': (19, 1), 'dy': (20, 1), 'dir': (21, 1), 'sub': (22, 1), 'move': (23, 1), 'opt': (24, 1), 'zx': (25, 1),
         'zy': (26, 1), 'zw': (27, 1), 'zh': (28, 1), 'pause': (0x30, 1), 'shoot': (0x31, 1)}
STATE = {'pos': (0xFE01, 2), 'limit': (0xFE03, 2), 'money': (0xFE06, 1), 'gun': (0xFE0A, 1), 'energy': (0xFE0B, 1),
         'energy_max': (0xFE0C, 1), 'level': (0xFE1E, 1), 'life': (0xFE20, 1), 'bomb': (0xFE21, 1), 'jump': (0xFE27, 1),
         'state': (0xFE28, 1), 'knock': (0xFE39, 1), 'special_time': (0xFE3A, 2), 'special': (0xFE3C, 1), 'firing': (0xFE3D, 1),
         'rate': (0xFE41, 1), 'count': (0xFE42, 1), 'stun': (0xFE45, 1), 'shop': (0xFE46, 1), 'clock': (0xFE51, 1),
         'next_thing': (0xFE52, 2), 'boss': (0xFE54, 1), 'boss_hp': (0xFE55, 1), 'boss_safe': (0xFE56, 1), 'boss_dead': (0xFE57, 1),
         'seed0': (0xD11B, 2), 'seed1': (0xD11D, 2), 'seed2': (0xD11F, 2)}
THINGS, THING_SIZE, SEED, SCORE, WON = 0xBEB4, 50, 0xD11B, 0xCF57, 0xFE22


class Field(ctypes.Structure):
    _fields_ = [('name', ctypes.c_char_p), ('at', ctypes.c_int), ('size', ctypes.c_int)]


class Ours:
    folder = None

    def __init__(self, level):
        new = Ours.folder is None
        if new:
            Ours.folder = tempfile.TemporaryDirectory()
        lib = os.path.join(Ours.folder.name, 'rules.so')
        if new:
            self.build(lib)
        self.open(lib, level)

    @staticmethod
    def build(lib):
        subprocess.run(['cc', '-DHOST', '-O1', '-Wall', '-fno-common', '-shared', '-fPIC', '-std=c99', '-o', lib, HERE + '/host.c',
                        HERE + '/../../src/rules/rules.c', HERE + '/../../src/rules/state.c', HERE + '/../../src/rules/tables.c'], check=True)

    def open(self, lib, level):
        self.lib = c = ctypes.CDLL(lib)
        t = tape()
        self.memory = (ctypes.c_uint8 * 65536).in_dll(c, 'memory')
        self.memory[0x5E00:0xFD00] = t[7087:7087 + 0x9F00]
        c.rules_tables()
        c.rules_under(ctypes.byref(self.memory, 0x5FD0))
        from original import LEVELS, LEVEL
        self.memory[0x6C00:0x6C00 + LEVEL] = t[LEVELS[level]:LEVELS[level] + LEVEL]
        self.size = c.thing_size()
        self.fields = {k: self.read(k) for k in ('thing_fields', 'state_fields')}
        self.things = (ctypes.c_uint8 * (8 * self.size)).in_dll(c, 'things')
        self.st = (ctypes.c_uint8 * 200).in_dll(c, 'st')
        self.cells = (ctypes.c_uint8 * 1408).in_dll(c, 'cells')

    def read(self, name):
        f, out = (Field * 64).in_dll(self.lib, name), {}
        for x in f:
            if not x.name:
                return out
            out[x.name.decode()] = (x.at, x.size)

    def thing(self, i, name):
        at, n = self.fields['thing_fields'][name]
        return int.from_bytes(bytes(self.things[i * self.size + at:i * self.size + at + n]), 'little')

    def state(self, name):
        at, n = self.fields['state_fields'][name]
        return int.from_bytes(bytes(self.st[at:at + n]), 'little')

    def put(self, name, v):
        at, n = self.fields['state_fields'][name]
        self.st[at:at + n] = list(v.to_bytes(n, 'little'))

    # every field by its C layout on this computer, for test/next/same.py
    @staticmethod
    def host(kind):
        sys.path.insert(0, os.path.join(HERE, '..', 'next'))
        from layout import layouts
        at, out = 0, {}
        for k, (_, size, n) in layouts()[kind][0].items():
            at += -at % size
            for i in range(n):
                out[k if n == 1 else '%s[%d]' % (k, i)] = (at, size)
                at += size
        return out

    def poke(self, where, fields, k, v, base=0):
        at, n = fields[k]
        where[base + at:base + at + n] = list(v.to_bytes(n, 'little'))

    def peek(self, where, fields, k, base=0):
        at, n = fields[k]
        return int.from_bytes(bytes(where[base + at:base + at + n]), 'little')

    def var(self, name, v=None):
        x = ctypes.c_uint8.in_dll(self.lib, name)
        if v is not None:
            x.value = v
        return x.value


def get(o, a, n):
    return o[a] if n == 1 else o.word(a)


def score_of(o):
    return int(''.join(str(o[SCORE + i]) for i in range(6)))


def compare(o, u):
    bad = []
    for i in range(8):
        on = o[THINGS + i * THING_SIZE + 5] & 1
        for k, (at, n) in THING.items():
            a, b = get(o, THINGS + i * THING_SIZE + at, n), u.thing(i, k)
            if not i and k == 'opt':            # the original keeps it there
                b = u.state('on_lift')
            if a != b and (on or k == 'flags'):
                bad.append('thing %d %s %X, ours %X' % (i, k, a, b))
    for k, (at, n) in STATE.items():
        a, b = get(o, at, n), u.state(k)
        if a != b:
            bad.append('%s %X, ours %X' % (k, a, b))
    if score_of(o) != u.state('score'):
        bad.append('score %d, ours %d' % (score_of(o), u.state('score')))
    for row in range(4, 28):            # columns 0 to 3 are not of the map
        c, d = o[0x5B04 + row * 44:0x5B2C + row * 44], bytes(u.cells[row * 44 + 4:row * 44 + 44])
        if c != d:
            i = next(i for i in range(40) if c[i] != d[i])
            bad.append('cell row %d column %d is %X, ours %X' % (row, i + 4, c[i], d[i]))
            break
    return bad


class Player:
    """keys at random that go on for some passes, mostly to the right"""
    def __init__(self, seed):
        self.r, self.left, self.keys = random.Random(seed), 0, 0

    def __call__(self):
        if not self.left:
            r = self.r
            self.left = r.choice((2, 5, 12, 30))
            self.keys = r.choice((1, 1, 1, 2, 0)) | r.choice((0, 0, 8, 8, 4)) | r.choice((0, 0, 16))
        self.left -= 1
        return self.keys


def play(level, seed, passes, at=None, say=print):
    o = Original()
    o.to_level(level)
    u = Ours(level)
    o[0xFF21] = 0xC9                    # no wait for the interrupts
    for i, b in enumerate(random.Random(seed).randbytes(6)):
        o[SEED + i] = b
    u.lib.rules_new_game()
    for k in ('seed0', 'seed1', 'seed2'):
        u.put(k, get(o, *STATE[k]))
    u.put('level', level)
    u.lib.rules_level()
    bad, player, seen, n = compare(o, u), Player(seed), set(), 0
    if bad:
        return 'at the start: ' + '; '.join(bad[:6]), 0, seen
    if at is not None:
        r = 0xB282 + 8 * at
        if any(o[0xB282 + 8 * i] & 0x80 for i in range(at + 1)):
            return None, 0, seen
        column = o.word(r + 1) * 4
        pos = max(0, column - 12)
        x, y = (column - pos) * 8 + 0x16 + 8, 0xE1 if o[r] else 2
        for a, v in ((0xFE01, pos), (0xFE03, pos), (THINGS, x)):
            o[a], o[a + 1] = v & 255, v >> 8
        o[THINGS + 2] = y
        u.put('pos', pos)
        u.put('limit', pos)
        u.things[0:3] = [x & 255, x >> 8, y]
    for n in range(passes):
        for _ in range(3):
            v = (o.word(0xD11D) + 1) & 0xFFFF
            o[0xD11D], o[0xD11E] = v & 255, v >> 8
            if not v:
                w = (o.word(0xD11F) + 1) & 0xFFFF
                o[0xD11F], o[0xD120] = w & 255, w >> 8
            u.lib.rules_tick()
        keys = player()
        smart = player.r.random() < 0.002
        if at is not None and n % 40 == 0:      # energy for a long run
            o[0xFE0B] = o[0xFE0C]
            u.put('energy', u.state('energy_max'))
            o[0xFE06] = 200
            u.put('money', 200)
        if at is not None and n % 60 == 30:     # each weapon, at each strength
            w, g = player.r.randrange(4), player.r.randrange(1, 4)
            if not o[0xFE3D]:
                o[0xFE3C], o[0xFE0A], o[0xFE3A], o[0xFE3B] = w, g, 200, 0
                for k, v in (('special', w), ('gun', g), ('special_time', 200)):
                    u.put(k, v)
        o[0xC8F7] = keys
        o.keys()
        o.kb[7] = 1 if smart else 0
        u.var('controls', keys)
        u.var('smart_key', int(smart))
        o.s.trace(o.pc, 0x10000, 1, 0, 0, None, None, None, None, None)
        o.pc = o.s.registers[24]
        o.s.trace(o.pc, PASS, 0, o.t + 20 * 70908, 0, None, None, None, None, None)
        o.pc = o.s.registers[24]
        u.lib.rules_pass()
        events = u.var('events')
        seen |= {('kind', u.thing(i, 'kind')) for i in range(2, 8) if u.thing(i, 'flags') & 1} | {('events', events)}
        if o.pc != PASS:
            if events & 0x18:
                return None, n, seen
            return 'pass %d: the original is at %04X, our events %02X' % (n, o.pc, events), n, seen
        if events & 0x18:
            return 'pass %d: only ours ends, %02X' % (n, events), n, seen
        bad = compare(o, u)
        if bad:
            return 'pass %d, keys %02X, state %d, pos %d: %s' % (n, keys, o[0xFE28], o.word(0xFE01), '; '.join(bad[:8])), n, seen
    return None, n + 1, seen


if __name__ == '__main__':
    level, seed, passes = (int(x) for x in sys.argv[1:4])
    bad, n, seen = play(level, seed, passes, int(sys.argv[4]) if len(sys.argv) > 4 else None)
    print('level', level, 'seed', seed, 'passes', n, 'the same' if not bad else 'DIFFERENT', bad or '')
    sys.exit(bool(bad))
