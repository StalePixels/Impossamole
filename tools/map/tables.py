#!/usr/bin/env python3
"""Writes gfx/pictures.json: what the program
loads from the tape, and where each picture is.  usage: tables.py

The numbers are facts about the original: docs/map.md explains them."""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LEVELS, LEVEL_AT, LEVEL_SIZE = (47800, 68768, 89736, 110704, 131672), 0x6C00, 0x51DF
NAMES = ('klondike', 'orient', 'amazon', 'iceland', 'bermuda')
BIG, SMALL = 126, 64

# runs of pictures: first address, how many, size
COMMON = ((0x93D8, 21, BIG), (0x9E2E, 14, SMALL), (0xA1AE, 7, BIG), (0xA520, 1, BIG))
OWN = (
    ((0xA59E, 13, SMALL), (0xA8DE, 1, SMALL), (0xA91E, 19, BIG)),
    ((0xA59E, 10, SMALL), (0xA81E, 21, BIG)),
    ((0xA59E, 8, SMALL), (0xA79E, 22, BIG)),
    ((0xA59E, 10, SMALL), (0xA81E, 21, BIG)),
    ((0xA59E, 10, SMALL), (0xA81E, 21, BIG)),
)


def pictures(group, region, runs, sets):
    for at, n, size in runs:
        for i in range(n):
            yield {'id': '%s/%04x' % (group, at + i * size), 'region': region, 'address': '0x%04X' % (at + i * size), 'kind': 'bitmap',
                   'width_bytes': 3 if size == BIG else 2, 'height': 21 if size == BIG else 16, 'masked': True, 'sets': sets}


def main():
    t = {'regions': [], 'groups': [], 'sets': [], 'pictures': [], 'data': []}

    def region(name, page, first, offset, length):
        t['regions'].append({'name': name, 'page': page, 'first': '0x%04X' % first, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]})

    region('common', 48, LEVEL_AT, LEVELS[0], LEVEL_SIZE)
    t['groups'].append({'name': 'common', 'region': 'common', 'page': 57, 'pages': 3, 'pictures': ['common']})
    t['sets'].append({'name': 'common', 'first': 0, 'count': 224})
    t['pictures'] += pictures('common', 'common', COMMON, ['common'])
    for i, name in enumerate(NAMES):
        region(name, 48, LEVEL_AT, LEVELS[i], LEVEL_SIZE)
        t['groups'].append({'name': name, 'region': name, 'page': 51, 'pages': 6, 'pictures': [name + '_ground', name]})
        t['sets'].append({'name': name + '_ground', 'first': 0, 'count': 128})
        for n in (0, 1):
            t['pictures'].append({'id': '%s_ground/half%d' % (name, n + 1), 'region': name, 'address': '0x%04X' % (LEVEL_AT + n * 1024),
                                  'kind': 'bitmap', 'width_bytes': 1, 'height': 1024, 'sets': [name + '_ground']})
        t['pictures'] += pictures(name, name, OWN[i], ['common'])
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write('{\n')
        f.write(',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(x) for x in v)) if v else ' "%s": []' % k for k, v in t.items()))
        f.write('\n}\n')
    print(len(t['pictures']), 'pictures')


if __name__ == '__main__':
    main()
