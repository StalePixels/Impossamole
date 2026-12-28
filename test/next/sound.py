#!/usr/bin/env python3
"""The title tune as it goes to the AY on the Next, against the original's player.
Run it after the plan `sound`. ORIGINAL names the tape. Needs SkoolKit."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'sound'))
from sound import STEP, TUNE, Theirs  # noqa: E402


def heard(r):
    """without the pitch of a channel that is silent"""
    r = list(r)
    for v in range(3):
        if not r[8 + v]:
            r[v * 2:v * 2 + 2] = 0, 0
    r[6] = 0 if r[7] & 0x38 == 0x38 else r[6] & 31
    return tuple(r[:11])


def main():
    b = open(os.path.join(HERE, '..', '..', 'build', 'test', 'sound', 'title.bin'), 'rb').read()
    ours = [heard(b[i:i + 14]) for i in range(0, len(b), 14)]
    tape = open(os.environ.get('ORIGINAL') or sys.exit('ORIGINAL: the path of the tape file'), 'rb').read()
    o = Theirs(tape[7087 + 0x80:7087 + 0x80 + 0xD78])
    o.call(TUNE, 0)
    theirs = []
    for _ in range(len(ours) + 100):
        o.call(STEP)
        theirs.append(heard(o.regs))
    # the log starts a step or two before the tune, with an AY that is silent
    first = next(i for i, r in enumerate(ours) if any(r[8:11]))
    start = next(i for i, r in enumerate(theirs) if any(r[8:11]))
    ours, theirs = ours[first:], theirs[start:]
    same = sum(x == y for x, y in zip(ours, theirs))
    print('steps', len(ours), 'the same', same)
    sys.exit(same != len(ours))


if __name__ == '__main__':
    main()
