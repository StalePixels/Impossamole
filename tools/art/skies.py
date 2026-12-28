#!/usr/bin/env python3
"""Writes src/view/skies.h: the colour of the sky of each level, from the panel
down, one for each 8 lines. The copper puts them in index 1 of the ground."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SKIES = (
    ('klondike', '000 000 001 001 001 101 101 102 102 112 112 112 112 112 102 102 101 101 101 001 001 001 000'),
    ('orient',   '024 024 025 025 035 035 036 046 046 146 146 156 156 256 256 356 366 467 467 567 577 577 677'),
    ('amazon',   '000 001 001 001 002 002 102 102 102 112 202 202 202 212 212 212 202 202 201 201 101 101 001'),
    ('iceland',  '012 013 013 014 024 024 025 035 035 135 136 146 146 246 256 256 356 356 456 467 467 567 577'),
    ('bermuda',  '024 025 025 035 036 036 046 046 047 147 157 157 257 257 267 367 367 467 477 036 035 025 024'),
)


def main():
    with open(os.path.join(ROOT, 'src', 'view', 'skies.h'), 'w') as f:
        f.write('/* Written by tools/art/skies.py. RRRGGGBB, then the low bit of blue. */\n')
        f.write('static const uint8_t skies[5][23][2] = {\n')
        for name, colours in SKIES:
            c = [tuple(int(d) for d in v) for v in colours.split()]
            assert len(c) == 23, name
            f.write('    /* %s */\n    { %s },\n' % (name, ', '.join('{ 0x%02X, %d }' % (r << 5 | g << 2 | b >> 1, b & 1) for r, g, b in c)))
        f.write('};\n')


if __name__ == '__main__':
    main()
