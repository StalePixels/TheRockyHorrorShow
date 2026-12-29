#!/usr/bin/env python3
"""Paints the small pictures: doors, pieces, the lift, the machine, the digits, the panel."""
from paint import Bits, Canvas, CLEAR, pal

N, COLOURS = pal.table(pal.COMMON)
RED, STEEL, WOOD, PIECE, GOLD, CLOTHES = (N[n] for n in ('C_RED_1', 'C_STEEL_1', 'C_WOOD_1', 'C_PIECES', 'C_GOLD_1', 'C_CLOTHES_1'))
BLACK, WHITE = N['C_BLACK'], N['C_WHITE']


def each(name, f, clear=False):
    b = Bits(name)
    c = Canvas(b.w, b.h, CLEAR if clear else 0)
    for y in range(b.h):
        for x in range(b.w):
            v = f(x, y, b.ink[y][x], b.ink)
            if v is not None:
                c.set(x, y, v)
    c.save(name, COLOURS)


def arch(x, y, ink, b):
    # what is above the round top is the wall
    if y < 14 and not ink:
        row = b[y]
        if not any(row[:x]) or not any(row[x + 1:]):
            return None
    if y in range(10, 16) or y in range(33, 37):
        if 1 < x < 22:
            return STEEL + (1 if ink else 5 - (y % 5 == 0))
    if 16 <= x < 23 and 18 <= y < 31:
        return GOLD if ink else GOLD + 3
    return WOOD if ink else WOOD + 3 + (x % 4 in (1, 2)) + (y % 11 == 3)



def low_of_arch(x, y, ink, b):
    """The lower part of the arch, which the original draws as a door of its own."""
    y += 16
    if 33 <= y < 37:
        return STEEL + (1 if ink else 5)
    if 16 <= x < 23 and 18 <= y < 31:
        return GOLD if ink else GOLD + 3
    return WOOD if ink else WOOD + 3 + (x % 4 in (1, 2)) + (y % 11 == 3)


def side(x, y, ink, b):
    row = b[y]
    if not ink and (not any(row[:x]) or not any(row[x + 1:]) and y < 14):
        return None
    band = y - x * 0.6
    if 9 <= band < 15 or 27 <= band < 33:
        return STEEL + (1 if ink else 5)
    return WOOD if ink else WOOD + 4 + (x % 5 == 1)


def pieces():
    b = Bits('pieces/all')
    c = Canvas(16, 128)
    for n in range(16):
        for y in range(8):
            for x in range(16):
                ink = b.ink[n * 8 + y][x]
                if n == 15:                     # the clothes
                    if ink:
                        c.set(x, n * 8 + y, CLOTHES + (0 if y > 5 else 2 if (x // 3 + y) % 2 else 1))
                    continue
                gx, gy = (n % 3) * 16 + x, (n // 3) * 8 + y
                if ink:
                    v = 0 if (gx + gy) % 7 else 1
                else:
                    v = 4 if (gx // 6 + gy // 5) % 2 else 3
                    if gx % 6 == 2 and gy % 5 == 2:
                        v = 6
                    if gy % 5 == 0:
                        v += 1
                c.set(x, n * 8 + y, PIECE + v)
    c.save('pieces/all', COLOURS)


def cage(x, y, ink, b):
    if ink:
        return GOLD + 1 if y > 7 else GOLD
    return GOLD + 3 if y < 8 else (STEEL + 1 if x % 8 in (3, 4) else None)


def gate_open(x, y, ink, b):
    if ink:
        return GOLD if x in range(5, 19) else STEEL + 1
    return STEEL + 1 + (y > 34) if 4 <= x < 19 else STEEL + 5


def gate_half(x, y, ink, b):
    if ink:
        return GOLD + 1
    return STEEL + 1 if 8 <= x < 16 else GOLD + 3


def digit(x, y, ink, b):
    if ink:
        return N['C_YELLOW'] if y % 24 < 12 else N['C_RED']
    return None


def machine():
    b = Bits('lab/machine')
    c = Canvas(b.w, b.h)
    for y in range(48):
        for x in range(144):
            ink = b.ink[y][x]
            if x < 49 and y < 41:                       # the frame that waits for its pieces
                v = GOLD + 2 if ink else STEEL + (1 if (x // 8 + y // 8) % 2 else 0)
                if not ink and (x % 16 == 0 or y % 8 == 0):
                    v = STEEL + 2
            elif y > 39:
                v = WOOD + (0 if ink else 3 + ((x + y * 3) % 17 == 0))
            elif 120 < x:
                v = STEEL + (6 if ink else 2)
            elif ink:
                v = PIECE + (7 if y < 20 else 5)
            else:
                v = RED + (1 if (x + y) % 6 else 0) if y > 8 else RED + 1
            c.set(x, y, v)
    c.save('lab/machine', COLOURS)


def panel():
    b = Bits('panel/all')
    c = Canvas(256, 64)
    for y in range(64):
        for x in range(256):
            ink = b.ink[y][x]
            shade = 4 - y // 16
            v = BLACK if ink else RED + max(2, shade) + (1 if (x * 5 + y * 3) % 23 == 0 else 0)
            if 40 <= x < 120 and 20 <= y < 32:                  # the scale
                v = (N['C_RED'] if x >= 96 else N['C_BLUE']) if ink else WHITE if y > 21 else STEEL + 6
            if 134 <= x < 170 and 14 <= y < 22:                 # the word over the clock
                v = N['C_YELLOW'] if ink else RED + 1
            if 184 <= x < 232 and 16 <= y < 56:
                v = N['C_SLOT']
            c.set(x, y, v)
    # drops hang from the lower edge: below them it is black
    for x in range(256):
        y = 63
        while y > 40 and (b.ink[y][x] or c.get(x, y) == BLACK):
            c.set(x, y, BLACK)
            y -= 1
        if y > 40:
            c.set(x, y, RED + 5)
    for x in range(256):
        c.set(x, 0, GOLD + 3)
        c.set(x, 1, GOLD + 1)
        c.set(x, 2, BLACK)
    for x in range(182, 234):
        for y in (14, 57):
            c.set(x, y, GOLD + 2)
    for y in range(14, 58):
        for x in (182, 233):
            c.set(x, y, GOLD + 2)
    c.save('panel/all', COLOURS)


each('doors/arch', arch, True)
each('doors/low', low_of_arch, True)
each('doors/side', side, True)
each('key/key', lambda x, y, ink, b: GOLD + 3 if ink else None, True)
each('signs/press', lambda x, y, ink, b: N['C_GREEN'] if ink else None, True)
each('candle/one', lambda x, y, ink, b: N['C_CYAN'] if ink else None, True)
each('candle/two', lambda x, y, ink, b: N['C_YELLOW'] if ink else None, True)
each('cage/lift', cage, True)
each('lift/open', gate_open)
each('lift/half', gate_half)
each('digits/all', digit, True)
pieces()
machine()
panel()
