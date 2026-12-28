"""The original on a simulated 128K Spectrum, for the tests of the rules.
Needs a Python with SkoolKit. ORIGINAL names the tape file."""
import os
from skoolkit import CSimulator, CCMIOSimulator
from skoolkit.simutils import from_memory
from skoolkit.pagingtracer import Memory

FRAME = 70908
ROWS = ['cZXCV', 'ASDFG', 'QWERT', '12345', '09876', 'POIUY', 'eLKJH', 'sSMNB']
PROGRAM, LEVELS, LEVEL = 7087, (47800, 68768, 89736, 110704, 131672), 0x51DF
START, PASS, LOAD, CONTROLS = 0xCC25, 0xCC74, 0xC9AC, 0xC8F7


def tape():
    name = os.environ.get('ORIGINAL') or raise_('ORIGINAL: the path of the tape file')
    return open(name, 'rb').read()


def raise_(text):
    raise SystemExit(text)


class Original:
    def __init__(self, exact=False):
        self.tape = t = tape()
        banks = [bytearray(16384) for _ in range(8)]
        m = bytearray(65536)
        m[0x4000:0x5B00] = t[150:7062]
        m[0x5E00:0xFD00] = t[PROGRAM:PROGRAM + 0x9F00]
        m[LOAD:LOAD + 3] = 0x37, 0xFB, 0xC9     # the load of a level is `load`, below
        banks[5][:], banks[2][:], banks[0][:] = m[0x4000:0x8000], m[0x8000:0xC000], m[0xC000:]
        self.M = M = Memory(banks, 0x10, '128K')
        M.convert()
        self.kb, self.port, self.ay, self.log = [0] * 8, 0, 0, []
        self.border = 0
        kind = CCMIOSimulator if exact else CSimulator
        self.s = from_memory(kind, M, {'PC': START, 'SP': 0xFFF0}, {'iff': 0, 'im': 1})
        self.s.set_tracer(self)
        self.pc = START

    def read_port(self, r, port):
        if port & 1 == 0:
            high, v = (port >> 8) ^ 255, 0
            for i in range(8):
                if high >> i & 1:
                    v |= self.kb[i]
            return (v | 0x40) ^ 0xFF
        return 0xFF

    def write_port(self, r, port, v, off):
        if port & 0x8002 == 0 and not self.port & 32:
            self.M.out7ffd(v)
            self.port = v
        elif port & 0xC002 == 0xC000:
            self.ay = v
        elif port & 0xC002 == 0x8000:
            self.log.append((self.t, self.ay, v))

    def keys(self, k=''):
        self.kb = [0] * 8
        for c in k:
            for i, row in enumerate(ROWS):
                if c in row:
                    self.kb[i] |= 1 << row.index(c)

    @property
    def t(self):
        return self.s.registers[25]

    def go(self, stop=0x10000, frames=0):
        """runs to an address, or for a time"""
        self.s.trace(self.pc, stop, 0, self.t + int(frames * FRAME), 1, None, None, None, None, None)
        self.pc = self.s.registers[24]
        return self.pc == stop

    def __getitem__(self, a):
        if isinstance(a, slice):
            return bytes(self.M.memory[x >> 14][x & 16383] for x in range(a.start, a.stop))
        return self.M.memory[a >> 14][a & 16383]

    def __setitem__(self, a, v):
        self.M.memory[a >> 14][a & 16383] = v

    def word(self, a):
        return self[a] | self[a + 1] << 8

    def load(self):
        n = self[0xFE1E]
        block = self.tape[LEVELS[n]:LEVELS[n] + LEVEL]
        for i, b in enumerate(block):
            self[0x6C00 + i] = b

    def to_level(self, n):
        """from the start of the program, through the title, to the first pass of a level"""
        self.go(frames=60)
        self.keys('0'); self.go(frames=15); self.keys(); self.go(frames=40)
        for _ in range(n):
            self.keys('P'); self.go(frames=1); self.keys(); self.go(frames=60)
        self[0xFE1E] = n
        self.keys('0')
        if not self.go(LOAD, 400):
            raise_('the original does not ask for a level: at %04X' % self.pc)
        self.load()
        if not self.go(PASS, 600):
            raise_('the original does not start the level: at %04X' % self.pc)
        self.keys()
