#!/usr/bin/env python3
"""Runs a plan on the Next: the program starts from NextZXOS in Pinesy, and the
plan presses keys and reads its variables.  usage: next.py PLAN[:LEVEL] ...

PINESY_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder
for the copies of the SD card. MOLE_BUILD is `release` or `debug`."""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from layout import for_lua

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')


def run(plan, seconds=60, build=None, lines='', name=None, env=None, tape=True):
    """Returns the lines that the plan printed, and the folder of its files."""
    name = name or plan
    harness = os.environ.get('PINESY_HARNESS') or sys.exit('PINESY_HARNESS: the folder of pinesy-harness')
    if not os.environ.get('PINESY_HARNESS_IMAGES'):
        sys.exit('PINESY_HARNESS_IMAGES: a folder for the copies of the SD card')
    build = os.path.join(ROOT, 'build', build or os.environ.get('MOLE_BUILD', 'release'))
    out = os.path.join(OUT, name)
    os.makedirs(out, exist_ok=True)
    scn = os.path.join(OUT, name + '.scn')
    with open(scn, 'w') as f:
        f.write('put %s/Impossamole.nex /mole/Impossamole.nex\n' % build)
        # without the tape on the card the program gets it from the server, at real speed
        f.write('put %s/original/IMPOSSAM.TAP /mole/IMPOSSAM.TAP\nno-network\nmame -nothrottle\n' % ROOT if tape else
                'live cdn.nextbestnetwork.com\ncheck /mole/IMPOSSAM.TAP %s/original/IMPOSSAM.TAP\n' % ROOT)
        f.write('autostart .cd "/mole"\nautostart .nexload Impossamole.nex\nseconds %d\ntimeout 500\n%s' % (seconds, lines))
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'), PINESY_HARNESS_RUNS=OUT,
               MOLE_MAP=os.path.join(build, 'tmp', 'Impossamole.map'), MOLE_PLAN=os.path.join(HERE, plan + '.plan.lua'), MOLE_OUT=out, MOLE_LAYOUT=for_lua(), **(env or {}))
    r = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scn], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    latest = os.path.realpath(os.path.join(OUT, name, 'latest'))
    try:
        log = open(os.path.join(latest, 'mame.log'), errors='replace').read().splitlines()
    except OSError:
        return [r.stdout[-600:]], out
    image = os.path.join(latest, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    if not tape:
        try:
            log += ['harness: expect ' + x for x in open(os.path.join(latest, 'summary.txt')).read().splitlines() if 'IMPOSSAM' in x and 'check' in x]
        except OSError:
            pass
    said = [x[9:] for x in log if x.startswith('harness: say') or x.startswith('harness: expect')]
    return said or log[-12:], out


def one(job):
    """PLAN or PLAN:LEVEL"""
    plan, _, level = job.partition(':')
    return run(plan, seconds={'flow': 170, 'boss': 240, 'download': 150}.get(plan, 60), name=job.replace(':', ''), env={'MOLE_LEVEL': level or '0'}, tape=plan != 'download')


if __name__ == '__main__':
    good = True
    with ThreadPoolExecutor(2) as pool:
        for name, (said, out) in zip(sys.argv[1:], pool.map(one, sys.argv[1:])):
            print('==', name, '\n   ' + '\n   '.join(said))
            good &= any('END' in x for x in said) and not any('DIFFERENT' in x for x in said)
    sys.exit(not good)
