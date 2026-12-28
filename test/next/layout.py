"""Where each field of thing_t and state_t is on the Next, from src/rules/rules.h.
The compiler of the Next leaves no gaps."""
import os
import re

HEADER = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'src', 'rules', 'rules.h')
SIZES = {'uint8_t': 1, 'uint16_t': 2, 'uint32_t': 4}


def layouts():
    """{'thing_t': ({field: (offset, size, count)}, size), 'state_t': ...}"""
    text, out = re.sub(r'/\*.*?\*/', '', open(HEADER).read(), flags=re.S), {}
    for body, name in re.findall(r'typedef struct \{(.*?)\} (\w+);', text, re.S):
        at, fields = 0, {}
        for kind, names in re.findall(r'(uint\d+_t) ([^;]+);', body):
            for f in names.split(','):
                m = re.match(r'\s*(\w+)(?:\[(\d+)\])?\s*$', f)
                n = int(m[2] or 1)
                fields[m[1]] = (at, SIZES[kind], n)
                at += SIZES[kind] * n
        out[name] = (fields, at)
    return out


def for_lua():
    out = []
    for short, name in (('thing', 'thing_t'), ('st', 'state_t')):
        fields, size = layouts()[name]
        out += ['%s.%s=%d' % (short, k, v[0]) for k, v in fields.items()] + ['%s.size=%d' % (short, size)]
    return ' '.join(out)


if __name__ == '__main__':
    print(for_lua())
