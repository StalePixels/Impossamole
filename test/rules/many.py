"""Many runs of rules.py at the same time.  usage: many.py SEEDS PASSES [ways [LEVEL]]
With `ways` each run starts with one of the ways out of a level."""
import sys
from concurrent.futures import ProcessPoolExecutor
from rules import play


def one(job):
    level, seed, passes, at = job
    return (level, seed, at) + play(level, seed, passes, at)


if __name__ == '__main__':
    seeds, passes = int(sys.argv[1]), int(sys.argv[2])
    levels = [int(sys.argv[4])] if len(sys.argv) > 4 else range(5)
    ways = range(30) if len(sys.argv) > 3 else (None,)
    jobs = [(l, s, passes, w) for s in range(seeds) for l in levels for w in ways]
    total, bad, seen = 0, 0, set()
    with ProcessPoolExecutor(4) as pool:
        for level, seed, at, wrong, n, new in pool.map(one, jobs):
            total += n
            seen |= {(level,) + x for x in new}
            if wrong:
                bad += 1
                print('level', level, 'seed', seed, 'way', at, 'DIFFERENT', wrong)
    print('runs', len(jobs), 'passes', total, 'different', bad)
    for l in range(5):
        print('level', l, 'kinds', ' '.join('%X' % k for q, w, k in sorted(seen) if q == l and w == 'kind'))
    sys.exit(bad > 0)
