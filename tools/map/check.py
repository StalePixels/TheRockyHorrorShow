#!/usr/bin/env python3
"""Decodes every item of map.json from original/RHS128.TAP into build/map/items/, checks the pointers of
the tables, and lists the ranges of the tape that no item has."""
import json
import os
import sys

from PIL import Image

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools'))
import rooms

OUT = os.path.join(TOP, 'build', 'map', 'items')


def main():
    t = open(os.path.join(TOP, 'original', 'RHS128.TAP'), 'rb').read()
    items = json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json')))
    os.makedirs(OUT, exist_ok=True)
    taken = bytearray(len(t))
    byid = {}
    for i in items:
        p = i['pieces'][0]
        at, n = p['offset'], p['length']
        if at < 0 or at + n > len(t):
            sys.exit(f"{i['id']} is outside the tape")
        d = t[at:at + n]
        byid[i['id']] = d
        taken[at:at + n] = b'\1' * n
        name = os.path.join(OUT, i['id'].replace('/', '_'))
        kind = i['kind']
        if kind == 'bitmap' and 'height' in i:
            w, h = i['width_bytes'], i['height']
            im = Image.new('L', (w * 8, h), 128)
            for y in range(h):
                for x in range(w * 8):
                    ink = d[y * w + x // 8] >> (7 - x % 8) & 1
                    back = i['mask_after'] and d[w * h + y * w + x // 8] >> (7 - x % 8) & 1
                    im.putpixel((x, y), 0 if ink else 128 if back else 255)
            im.save(name + '.png')
        elif kind == 'screen':
            h = 64 if n == 2048 else 192
            im = Image.new('1', (256, h))
            for y in range(h):
                for x in range(256):
                    im.putpixel((x, y), d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x // 8] >> (7 - x % 8) & 1)
            im.save(name + '.png')
        elif kind == 'text':
            open(name + '.txt', 'w').write(''.join(chr(c & 127) if 32 <= c & 127 < 127 else '\n' for c in d))
        elif kind == 'zeros' and any(d):
            sys.exit(f"{i['id']} has something in it")
        elif kind == 'credits':
            p, lines = 0, []
            while d[p] != 0x2A:
                if d[p] & 128:
                    lines += [''] * (d[p] & 127)
                    p += 1
                else:
                    lines.append(d[p + 1:p + 1 + d[p]].decode('latin-1'))
                    p += 1 + d[p]
            if p != len(d) - 1:
                sys.exit(f'the credits end at {p}, not at {len(d) - 1}')
            open(name + '.txt', 'w').write('\n'.join(lines))
    for room in range(14):          # every part of every list is inside the pictures of the rooms
        for a, x, y, w, h, m in rooms.Room(t, room).parts:
            if not 0x67C8 <= a < 0x8000 or a + w * h * 8 > 0x8000:
                sys.exit(f'room {room}: a part at 0x{a:04X}')
    doors, table = byid['tables/doors'], 0
    for room in range(14):
        n, p = doors[3 * room], doors[3 * room + 1] | doors[3 * room + 2] << 8
        if n and p != 0xB92B + 42 + 7 * table:
            sys.exit(f'the doors of room {room} do not follow those before')
        for k in range(n):
            e = doors[42 + 7 * (table + k):][:7]
            if e[5] | e[6] << 8 not in (0xFD30, 0xFD60, 0xFC88, 0x8179):
                sys.exit(f'room {room}: a door with another picture')
        table += n
    tune, order = byid['tune/parts'], byid['tune/order']
    for k in range(9):
        a = order[20 + 2 * k] | order[21 + 2 * k] << 8
        if not 0xE700 <= a < 0xEC4F:
            sys.exit(f'part {k} of the tune is at 0x{a:04X}')
    if any(c >= 0xE0 and c & 15 > 8 or 0x90 <= c < 0xD0 for c in tune):
        sys.exit('the tune has a byte that means nothing')
    print(f'{len(items)} items')
    free, start = 0, None
    for at in range(len(t) + 1):
        if at < len(t) and not taken[at]:
            start = at if start is None else start
        elif start is not None:
            d = t[start:at]
            free += len(d)
            print(f'{start}:{len(d)}', 'zeros' if not any(d) else 'not named, first bytes ' + d[:6].hex())
            start = None
    print(free, 'bytes in no item')


if __name__ == '__main__':
    main()
