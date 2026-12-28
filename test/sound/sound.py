"""The registers of the AY after each interrupt, against the original's player.
usage: sound.py. ORIGINAL names the tape. Needs a Python with SkoolKit."""
import ctypes
import os
import subprocess
import sys
import tempfile
from skoolkit import CSimulator

HERE = os.path.dirname(os.path.abspath(__file__))
TUNE, STEP, EFFECT, END = 0xCA84, 0xCB0C, 0xCD25, 0xBFFE


class Theirs:
    border = ay = 0

    def __init__(self, data):
        m = [0] * 65536
        m[0xC000:0xC000 + 0xD78] = list(data)
        self.s = CSimulator(m, {})
        self.s.set_tracer(self)
        self.regs, self.wrote = [0] * 16, False

    def read_port(self, r, p):
        return 255

    def write_port(self, r, p, v, *x):
        if p & 0xC002 == 0xC000:
            self.ay = v
        elif p & 0xC002 == 0x8000:
            self.regs[self.ay & 15], self.wrote = v, True

    def call(self, pc, a=0):
        r = self.s.registers
        self.s.memory[0xBFEE], self.s.memory[0xBFEF] = END & 255, END >> 8
        r[0], r[12] = a, 0xBFEE
        self.s.trace(pc, END, 0, r[25] + 3000000, 0, None, None, None, None, None)
        assert r[24] == END, 'the original did not come back'


def main():
    tape = open(os.environ.get('ORIGINAL') or sys.exit('ORIGINAL: the path of the tape file'), 'rb').read()
    data = tape[7087 + 0x80:7087 + 0x80 + 0xD78]
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['cc', '-O1', '-Wall', '-fno-common', '-shared', '-fPIC', '-o', d + '/ay.so', HERE + '/../../src/sound/ay.c'], check=True)
        bad = 0
        jobs = [('tune %d' % n, [(0, 'tune', n)], 2600 if not n else 100) for n in range(2)]
        jobs += [('effect %d' % n, [(0, 'tune', 1), (5, 'effect', n)], 150) for n in range(14)]
        # the game has no effects while the tune plays
        jobs += [('many effects', [(0, 'tune', 1)] + [(5 + 7 * i, 'effect', (3, 4, 5, 6, 8, 10, 11, 12, 13)[i * 5 % 9]) for i in range(60)], 500)]
        for i, (name, asks, n) in enumerate(jobs):
            lib = '%s/%d.so' % (d, i)
            subprocess.run(['cp', d + '/ay.so', lib], check=True)
            c, o = ctypes.CDLL(lib), Theirs(data)
            (ctypes.c_uint8 * 0x727).in_dll(c, 'ay_data')[:] = list(data[:0x727])
            regs, first = (ctypes.c_uint8 * 14).in_dll(c, 'ay_regs'), None
            asks = dict(((t, k), v) for t, k, v in asks)
            for t in range(n):
                for (at, k), v in asks.items():
                    if at == t:
                        o.call(TUNE if k == 'tune' else EFFECT, v)
                        (c.ay_tune if k == 'tune' else c.ay_effect)(v)
                o.call(STEP)
                c.ay_step()
                a, b = o.regs[:14], list(regs)
                # what can be heard: a channel's pitch only when it sounds
                for v in range(3):
                    if not a[8 + v] and not b[8 + v]:
                        a[v * 2:v * 2 + 2] = b[v * 2:v * 2 + 2] = 0, 0
                if a[7] & 0x38 == 0x38 == b[7] & 0x38:
                    a[6] = b[6] = 0
                a[6] &= 31
                b[6] &= 31
                if a != b and first is None:
                    first = (t, a, b)
            bad += first is not None
            print(name, 'the same, %d steps' % n if first is None else 'DIFFERENT at step %d\n  %s\n  %s' % first)
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
