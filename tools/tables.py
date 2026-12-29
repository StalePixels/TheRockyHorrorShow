#!/usr/bin/env python3
"""Writes gfx/pictures.json: where the pictures of docs/map.md are, and the pages that they get."""
import json
import os

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

REGIONS = [  # name, first page, address, offset in the tape, length
    ('low', 48, 0x4000, 741, 16384),
    ('game', 50, 0x8179, 66293, 13905),
    ('tail', 52, 0xBA00, 80202, 1536),
    ('high', 53, 0xC000, 17129, 16384),
    ('bank1', 55, 0xC000, 33517, 16384),
    ('bank3', 57, 0xC000, 49905, 16384),
]
GROUPS = [  # name, region, page, pages, first parts of the ids
    ('cast', 'high', 59, 5, ['cast', 'pool', 'doors', 'pieces']),
    ('more', 'tail', 64, 2, ['bare', 'lift', 'candle', 'digits']),
    ('low', 'low', 66, 2, ['lab', 'cage', 'signs']),
    ('gate', 'bank3', 68, 8, ['gate']),
    ('title', 'bank1', 76, 3, ['dance', 'panel']),
    ('key', 'game', 79, 1, ['key']),
]
CAST, GATE, COMMON = ['cast'], ['gate'], ['common']


def pictures():
    def many(name, region, first, step, n, width, height, sets):
        for i in range(n):
            yield name + str(i + 1), region, first + i * step, width, height, sets

    yield from many('cast/frank_front', 'high', 0xE140, 0x80, 3, 2, 32, CAST)
    yield from many('cast/frank_back', 'high', 0xE2C0, 0x80, 3, 2, 32, CAST)
    yield from many('cast/frank_side', 'high', 0xE440, 0x80, 3, 2, 32, CAST)
    yield from many('cast/riff', 'high', 0xF0D8, 0x100, 4, 4, 32, CAST)
    yield from many('cast/magenta', 'high', 0xE608, 0x80, 4, 2, 32, CAST)
    yield 'cast/columbia_head', 'high', 0xE808, 2, 8, CAST
    yield from many('cast/columbia', 'high', 0xE608, 0x80, 4, 2, 32, CAST)
    yield from many('cast/rocky', 'high', 0xEDD8, 0xC0, 4, 3, 32, CAST)
    yield 'cast/eddie', 'high', 0xE000, 5, 32, CAST
    yield 'cast/eddie_wheels', 'high', 0xE5E0, 5, 8, CAST
    for who, side, back, front, bare in (('brad', 0xE9D8, 0xF4D8, 0xF658, 0xBCD0), ('janet', 0xEBD8, 0xF958, 0xF7D8, 0xBE50)):
        yield from many(f'cast/{who}_side', 'high', side, 0x80, 4, 2, 32, CAST)
        yield from many(f'cast/{who}_back', 'high', back, 0x80, 3, 2, 32, CAST)
        yield from many(f'cast/{who}_front', 'high', front, 0x80, 3, 2, 32, CAST)
        yield from many(f'bare/{who}', 'tail', bare, 0x100, 2, 2, 32, CAST)
    yield from many('pool/thing', 'high', 0xE828, 0x90, 3, 3, 24, CAST)
    yield 'doors/arch', 'high', 0xFD30, 3, 40, COMMON
    yield 'doors/low', 'high', 0xFD60, 3, 24, COMMON
    yield 'doors/side', 'high', 0xFC88, 3, 56, COMMON
    yield 'pieces/all', 'high', 0xFDA8, 2, 8 * 16, COMMON
    yield 'lift/open', 'tail', 0xBA00, 3, 40, COMMON
    yield 'lift/half', 'tail', 0xBA78, 3, 40, COMMON
    yield 'candle/one', 'tail', 0xBFD0, 3, 8, COMMON
    yield 'candle/two', 'tail', 0xBFE8, 3, 8, COMMON
    yield 'digits/all', 'tail', 0xBAF0, 2, 240, COMMON
    yield 'lab/machine', 'low', 0x5B00, 18, 48, COMMON
    yield 'cage/lift', 'low', 0x7278, 3, 48, COMMON
    yield 'signs/press', 'low', 0x74E0, 3, 8, COMMON
    yield 'gate/screen', 'bank3', 0xC000, 32, 192, GATE
    yield from many('gate/fire', 'bank3', 0xF000, 0xC0, 8, 8, 24, GATE)
    yield from many('dance/step', 'bank1', 0xDB00, 0x60, 8, 3, 32, ['loading'])
    yield 'panel/all', 'bank1', 0xF700, 32, 64, COMMON
    yield 'key/key', 'game', 0x8179, 1, 8, COMMON


def main():
    sets = [('common', 0, 96), ('cast', 0, 96), ('gate', 0, 256)]
    out = {
        'regions': [{'name': n, 'page': p, 'first': f'0x{a:04X}', 'pieces': [{'file': 1, 'offset': o, 'length': l}]} for n, p, a, o, l in REGIONS],
        'groups': [{'name': n, 'region': r, 'page': p, 'pages': c, 'pictures': i} for n, r, p, c, i in GROUPS],
        'sets': [{'name': n, 'first': f, 'count': c} for n, f, c in sets],
        'pictures': [{'id': i, 'region': r, 'address': f'0x{a:04X}', 'kind': 'screen' if i in ('gate/screen', 'panel/all') else 'bitmap',
                      'width_bytes': w, 'height': h, 'sets': s} for i, r, a, w, h, s in pictures()],
        'data': [],
    }
    with open(os.path.join(TOP, 'gfx', 'pictures.json'), 'w', encoding='utf-8') as f:
        f.write('{\n')
        f.write(',\n'.join(f' "{k}": [\n' + ',\n'.join('  ' + json.dumps(row) for row in v) + '\n ]' for k, v in out.items()))
        f.write('\n}\n')


if __name__ == '__main__':
    main()
