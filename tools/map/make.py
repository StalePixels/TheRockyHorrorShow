#!/usr/bin/env python3
"""Writes tools/map/map.json from tools/tables.py, the original's own lists and the names below."""
import json
import os
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools'))
import tables

BLOCKS = [(24, 288), (337, 400), (741, 16384), (17129, 16384), (33517, 16384), (49905, 16384), (66293, 13905), (80202, 1536)]
REGIONS = {name: (first, offset, length) for name, _, first, offset, length in tables.REGIONS}
# region, id, kind, first, last + 1, what uses it
NAMED = [
    ('low', 'loading/screen', 'screen', 0x4000, 0x5B00, 'the start'),
    ('low', 'rooms/lists', 'lists', 0x5E68, 0x66D1, 'the room routine at 0x8298'),
    ('low', 'work/lab', 'workspace', 0x5E60, 0x5E68, ''),
    ('low', 'work/lists', 'zeros', 0x66D1, 0x67C8, ''),
    ('low', 'rooms/parts', 'parts', 0x67C8, 0x8000, 'the lists'),
    ('low', 'lab/rows', 'bitmap', 0x5B00, 0x5E60, 'the curtain at 0xA76A'),
    ('game', 'code/start', 'code', 0x8181, 0x8267, ''), ('game', 'code/rooms', 'code', 0x8267, 0x86A9, ''),
    ('game', 'code/interrupt', 'code', 0x86A9, 0x88AD, ''), ('game', 'code/steps', 'code', 0x88AD, 0x8A43, ''),
    ('game', 'code/pool', 'code', 0x8A43, 0x8B0F, ''), ('game', 'code/keys', 'code', 0x8B0F, 0x8B93, ''),
    ('game', 'code/walk', 'code', 0x8B93, 0x8FE9, ''), ('game', 'rooms/frame', 'parts', 0x8FE9, 0x9029, 'the routine at 0x850C'),
    ('game', 'code/before', 'code', 0x9029, 0x9617, ''), ('game', 'tables/controls', 'table', 0x9617, 0x9649, 'the menu'),
    ('game', 'work/things', 'workspace', 0x9649, 0x967A, ''), ('game', 'texts/menu', 'text', 0x967A, 0x979F, 'the menu'),
    ('game', 'tables/menu', 'table', 0x979F, 0x97BD, 'the menu'), ('game', 'code/pass', 'code', 0x97BD, 0x9E31, ''),
    ('game', 'texts/escaped', 'text', 0x9E31, 0x9E4B, 'the aim at 0x9E08'), ('game', 'code/walk2', 'code', 0x9E4B, 0xA0BB, ''),
    ('game', 'work/people', 'workspace', 0xA0BB, 0xA13C, ''), ('game', 'code/people', 'code', 0xA13C, 0xA748, ''),
    ('game', 'cast/shot', 'bitmap8', 0xA748, 0xA758, 'the ray at 0xA6BB'), ('game', 'code/people2', 'code', 0xA758, 0xA9CD, ''),
    ('game', 'texts/talk', 'text', 0xA9CD, 0xABCE, 'the talk at 0xAC2E'), ('game', 'signs/bubble', 'bitmap8', 0xABCE, 0xAC2E, 'the bubble at 0xADD7'),
    ('game', 'code/talk', 'code', 0xAC2E, 0xB1FC, ''), ('game', 'texts/frank', 'text', 0xB1FC, 0xB233, 'the talk'),
    ('game', 'code/key', 'code', 0xB233, 0xB29E, ''), ('game', 'texts/eddie', 'text', 0xB29E, 0xB2F6, 'the talk'),
    ('game', 'code/rest', 'code', 0xB2F6, 0xB6AB, ''), ('game', 'tables/places', 'table', 0xB6AB, 0xB71B, 'a new game'),
    ('game', 'tables/doors', 'table', 0xB71B, 0xB7BC, 'the doors at 0xB177'),
    ('tail', 'work/tail', 'code', 0xBB00 - 0x0E, 0xBCD0, ''),
    ('high', 'work/screens', 'workspace', 0xC000, 0xE000, ''), ('high', 'pool/after', 'zeros', 0xE828 + 0x1B0, 0xE9D8, ''),
    ('high', 'cast/columbia_mask', 'bitmap8', 0xE818, 0xE828, 'Columbia'), ('tail', 'bare/brad_between', 'masked', 0xBD50, 0xBDD0, 'nothing: the count skips it'),
    ('tail', 'bare/janet_between', 'masked', 0xBED0, 0xBF50, 'nothing: the count skips it'),
    ('high', 'signs/post', 'masked', 0xFB18, 0xFC88, 'who stands behind a rail, at 0x9C8F'),
    ('bank1', 'loading/copy', 'screen', 0xC000, 0xDB00, 'the title'), ('bank1', 'code/title', 'code', 0xDE00, 0xDED6 + 0x6B, ''),
    ('bank1', 'dance/figures', 'table', 0xDF41, 0xDF8D, 'the title'), ('bank1', 'code/title2', 'code', 0xDF8D, 0xDFD8, ''),
    ('bank1', 'dance/times', 'table', 0xDFD8, 0xE057, 'the title'), ('bank1', 'code/title3', 'code', 0xE057, 0xE0C3, ''),
    ('bank1', 'texts/dance', 'text', 0xE0C3, 0xE1C3, 'the title'), ('bank1', 'code/title4', 'code', 0xE1C3, 0xE22F, ''),
    ('bank1', 'tune/start', 'table', 0xE22F, 0xE265, 'the tune'), ('bank1', 'code/title5', 'code', 0xE265, 0xE272, ''),
    ('bank1', 'dance/places', 'table', 0xE272, 0xE2CE, 'the title'), ('bank1', 'code/keys', 'code', 0xE300, 0xE53C, ''),
    ('bank1', 'tables/keys', 'table', 0xE53C, 0xE557, 'the keys'), ('bank1', 'texts/keys', 'text', 0xE557, 0xE5A9, 'the keys'),
    ('bank1', 'tune/parts', 'tune', 0xE700, 0xEC4F, 'the tune'), ('bank1', 'tune/notes', 'table', 0xEC4F, 0xED4F, 'the tune'),
    ('bank1', 'code/tune', 'code', 0xED4F, 0xEEEA, ''), ('bank1', 'tune/order', 'table', 0xEEEA, 0xEF10, 'the tune'),
    ('bank1', 'code/volume', 'code', 0xEF10, 0xEFB6, ''), ('bank1', 'gate/fire_copy', 'bitmap', 0xF000, 0xF600, 'nothing'),
    ('bank1', 'panel/colours', 'colours', 0xFF00, 0x10000, 'the start of a game'),
    ('bank3', 'gate/colours', 'colours', 0xD800, 0xDB00, 'the gate'), ('bank3', 'code/end', 'code', 0xF800, 0xF9F8 + 0x90, ''),
    ('bank3', 'code/credits', 'code', 0xFABC, 0xFBE9, ''), ('bank3', 'texts/credits', 'credits', 0xFBE9, 0xFD70, 'the credits'),
]


def main():
    items = []
    end = 0
    names = ['loader', 'code', 'bank5', 'bank0', 'bank1', 'bank3', 'game', 'tail']
    for i, (at, n) in enumerate(BLOCKS):
        if at > end:
            items.append({'id': f'tape/before_{names[i]}', 'kind': 'tape', 'pieces': [{'file': 1, 'offset': end, 'length': at - end}]})
        end = at + n
    items.append({'id': 'tape/end', 'kind': 'tape', 'pieces': [{'file': 1, 'offset': end, 'length': 81739 - end}]})
    items.append({'id': 'code/loader_basic', 'kind': 'basic', 'pieces': [{'file': 1, 'offset': 24, 'length': 288}]})
    items.append({'id': 'code/loader', 'kind': 'code', 'pieces': [{'file': 1, 'offset': 337, 'length': 400}], 'address': '0xB7D4'})
    for region, name, kind, first, last, used in NAMED:
        base, at, _ = REGIONS[region]
        items.append({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': at + first - base, 'length': last - first}],
                      'address': f'0x{first:04X}', 'used_by': used})
    masked = {'cast', 'bare', 'pool'}
    for name, region, first, width, height, _ in tables.pictures():
        base, at, _ = REGIONS[region]
        screen = name in ('gate/screen', 'panel/all')
        length = (6144 if height == 192 else 2048) if screen else width * height
        both = name.split('/')[0] in masked and name not in ('cast/columbia_head', 'cast/eddie_wheels')
        items.append({'id': name, 'kind': 'screen' if screen else 'bitmap', 'pieces': [{'file': 1, 'offset': at + first - base, 'length': length * (2 if both else 1)}],
                      'address': f'0x{first:04X}', 'width_bytes': width, 'height': height, 'mask_after': both})
    with open(os.path.join(TOP, 'tools', 'map', 'map.json'), 'w', encoding='utf-8') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')


if __name__ == '__main__':
    main()
