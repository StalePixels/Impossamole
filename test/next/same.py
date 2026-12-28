#!/usr/bin/env python3
"""The rules in the program on the Next against the same rules on this computer.
usage: same.py LEVEL ... after the plan `same` for each. ORIGINAL names the tape.
The Next gives the controls and the random numbers of each pass."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'rules'))
from layout import layouts  # noqa: E402
from rules import Ours  # noqa: E402

SKIP = {'seed0', 'seed1', 'seed2', 'lx', 'ly', 'adx', 'ady', 'sx', 'sy', 'err'}


def fields(kind, b, at=0):
    out = {}
    for k, (o, size, n) in layouts()[kind][0].items():
        for i in range(n):
            out[k if n == 1 else '%s[%d]' % (k, i)] = int.from_bytes(b[at + o + i * size:at + o + i * size + size], 'little')
    return out


def main():
    bad = 0
    for level in map(int, sys.argv[1:]):
        b = open(os.path.join(HERE, '..', '..', 'build', 'test', 'same%d' % level, 'same.bin'), 'rb').read()
        s, t = layouts()['state_t'][1], layouts()['thing_t'][1]
        u, at = Ours(level), s + 8 * t + 1408
        # the Next starts in the middle of play: both begin with its state
        host_state, host_thing = u.host('state_t'), u.host('thing_t')
        for k, v in fields('state_t', b).items():
            u.poke(u.st, host_state, k, v)
        for i in range(8):
            for k, v in fields('thing_t', b, s + i * t).items():
                u.poke(u.things, host_thing, k, v, i * u.size)
        for i in range(1408):
            u.cells[i] = b[s + 8 * t + i]
        n, wrong = 0, None
        while at + 8 + s + 8 * t <= len(b) and not wrong:
            u.var('controls', b[at])
            u.var('smart_key', b[at + 1])
            for i, k in enumerate(('seed0', 'seed1', 'seed2')):
                u.poke(u.st, host_state, k, b[at + 2 + 2 * i] | b[at + 3 + 2 * i] << 8)
            u.lib.rules_pass()
            want = fields('state_t', b, at + 8)
            wrong = ['%s: Next %X, here %X' % (k, v, u.peek(u.st, host_state, k)) for k, v in want.items() if k not in SKIP and u.peek(u.st, host_state, k) != v]
            for i in range(8):
                for k, v in fields('thing_t', b, at + 8 + s + i * t).items():
                    h = u.peek(u.things, host_thing, k, i * u.size)
                    if v != h and k not in SKIP and (want and (fields('thing_t', b, at + 8 + s + i * t)['flags'] & 1)):
                        wrong.append('thing %d %s: Next %X, here %X' % (i, k, v, h))
            at += 8 + s + 8 * t
            n += 1
        print('level', level, 'passes', n, 'the same' if not wrong else 'DIFFERENT ' + '; '.join(wrong[:6]))
        bad += bool(wrong)
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
