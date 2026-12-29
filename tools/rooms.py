#!/usr/bin/env python3
"""The rooms as the original draws them, one bit a pixel, and their masks.

    rooms.py mask     data/rooms.bin from art/rooms/*.png
    rooms.py png      the PNGs again, from data/rooms.bin
    rooms.py check    compares them

src/view/room.c makes the same bits on the Next. data/rooms.bin has the masks of the 14 rooms, 32768
bytes each, then 128 colours of each room."""
import os
import sys

from PIL import Image

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(TOP, 'tools', 'art'))
ROOMS, W, H, FIRST, COLOURS = 14, 256, 128, 96, 128
LOW, GAME = 741 - 0x4000, 66293 - 0x8179        # an address plus this is a place in the tape


def tape():
    return open(os.path.join(TOP, 'original', 'RHS128.TAP'), 'rb').read()


class Room:
    """bits[y][x], and parts: (address, column, row, width in cells, height, mirrored) in their order."""

    def __init__(self, t, room):
        self.t = t
        self.bits = [[0] * W for _ in range(H)]
        self.parts = []
        if room == 13:
            self.part(0x6A50, 12, 5, 3, 2, 0, 0)
            self.part(0x6B30, 12, 7, 3, 3, 0, 0)
        else:
            self.list(9 if room == 12 else room)
        if room == 12:
            for y in range(H):
                self.bits[y][8:248] = self.bits[y][8:248][::-1]
            self.parts = [(a, 32 - x - w, y, w, h, not m) for a, x, y, w, h, m in self.parts]
        if room == 3:
            for y in range(H):
                self.bits[y][128:] = self.bits[y][:128][::-1]
            self.parts += [(a, 32 - x - w, y, w, h, not m) for a, x, y, w, h, m in self.parts if x < 16]
            for y in range(96, 104):
                self.bits[y][184:224] = [0] * 40
            self.part(0x6D70, 23, 13, 5, 2, 0, 0)

    def part(self, address, x, y, w, h, how, mirror):
        at, size = address + LOW, w * h * 8
        for r in range(h * 8):
            for i in range(w * 8):
                k = w * 8 - 1 - i if mirror else i
                b = self.t[at + r * w + k // 8] >> (7 - k % 8) & 1
                m = self.t[at + size + r * w + k // 8] >> (7 - k % 8) & 1
                px, py = x * 8 + i, y * 8 + r
                if px < W and py < H:
                    old = self.bits[py][px]
                    self.bits[py][px] = b if how == 0 else b | old if how == 1 else b | old & m
        self.parts.append((address, x, y, w, h, bool(mirror)))

    def list(self, room):
        t = self.t
        p = 0x5E68 + LOW + int.from_bytes(t[0x8270 + GAME + 2 * room:][:2], 'little')
        n = t[p]
        p += 1
        for _ in range(n):
            high, low = t[p], t[p + 1]
            p += 2
            times = 1
            if high & 128:
                times, p = t[p], p + 1
            x, how, y, h, w = t[p] & 31, t[p] >> 6, t[p + 1], t[p + 2] >> 4, t[p + 2] & 15
            p += 3
            at = (high & 31) << 8 | low
            if at >= 0x1838:
                continue
            for _ in range(times):
                self.part(0x67C8 + at, x, y, w, h, how, high & 32)
                if high & 64:
                    y += h
                else:
                    x += w


def art(room):
    return os.path.join(TOP, 'art', 'rooms', f'{room:02}.png')


def colours_of(im):
    flat = im.getpalette()
    out = b''
    for i in range(FIRST, FIRST + COLOURS):
        r, g, b = ((v * 7 + 127) // 255 for v in flat[3 * i:3 * i + 3])
        out += bytes([r << 5 | g << 2 | b >> 1, b & 1])
    return out


def build():
    t = tape()
    masks, colours = b'', b''
    for room in range(ROOMS):
        im = Image.open(art(room))
        if im.mode != 'P' or im.size != (W, H):
            sys.exit(f'{art(room)} is not a palette PNG of {W}x{H}')
        px = im.tobytes()
        bad = {c for c in px if not FIRST <= c < FIRST + COLOURS}
        if bad:
            sys.exit(f'{art(room)} has indexes outside {FIRST} to {FIRST + COLOURS - 1}: {sorted(bad)[:8]}')
        bits = Room(t, room).bits
        masks += bytes(px[y * W + x] ^ (255 if bits[y][x] else 0) for y in range(H) for x in range(W))
        colours += colours_of(im)
    return masks + colours


def main():
    data = os.path.join(TOP, 'data', 'rooms.bin')
    what = sys.argv[1] if len(sys.argv) == 2 else ''
    if what == 'mask':
        os.makedirs(os.path.dirname(data), exist_ok=True)
        open(data, 'wb').write(build())
    elif what == 'check':
        if open(data, 'rb').read() != build():
            sys.exit('data/rooms.bin is not that of art/rooms/')
        print('14 rooms agree')
    elif what == 'png':
        t, raw = tape(), open(data, 'rb').read()
        os.makedirs(os.path.dirname(art(0)), exist_ok=True)
        for room in range(ROOMS):
            bits, m = Room(t, room).bits, raw[room * W * H:][:W * H]
            im = Image.new('P', (W, H))
            pal, c = [0] * 768, raw[ROOMS * W * H + room * 2 * COLOURS:][:2 * COLOURS]
            for i in range(COLOURS):
                v = c[2 * i] << 1 | c[2 * i + 1] & 1
                pal[3 * (FIRST + i):3 * (FIRST + i) + 3] = [(v >> 6) * 255 // 7, (v >> 3 & 7) * 255 // 7, (v & 7) * 255 // 7]
            im.putpalette(pal)
            im.putdata([m[y * W + x] ^ (255 if bits[y][x] else 0) for y in range(H) for x in range(W)])
            im.save(art(room))
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
