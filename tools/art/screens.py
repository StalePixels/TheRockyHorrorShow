#!/usr/bin/env python3
"""Paints the gate with the house, its fire, the title and its dancers."""
import math

from paint import Bits, Canvas, CLEAR, pal
import masks_loading


def noise(x, y, n):
    v = (x * 374761393 + y * 668265263 + n * 974711) & 0xFFFFFFFF
    v = (v ^ v >> 13) * 1274126177 & 0xFFFFFFFF
    return (v ^ v >> 16) & 0xFF


def gate():
    n, colours = pal.table(pal.GATE)
    b = Bits('gate/screen').ink
    c = Canvas(256, 192)
    SKY, LINE, HOUSE, WINDOW, BOARD, LETTERS, GROUND, IRON, MOON = (n[k] for k in ('sky', 'line', 'house', 'window', 'board', 'letters', 'ground', 'iron', 'moon'))
    board = [(150, 118), (232, 105), (240, 176), (148, 178)]        # the sign's corners

    def inside(x, y):
        hit = False
        for i in range(4):
            (x0, y0), (x1, y1) = board[i], board[(i + 1) % 4]
            if (y0 > y) != (y1 > y) and x < (x1 - x0) * (y - y0) / (y1 - y0) + x0:
                hit = not hit
        return hit

    def house(x, y):
        roof = max(0, 95 - y) // 5
        return 60 + roof <= x < 108 - roof and 56 <= y < 165 or 44 <= x < 60 and 82 <= y < 160 or 108 <= x < 130 and 68 <= y < 160
    for y in range(192):
        for x in range(256):
            glow = math.hypot(x - 82, (y - 86) * 1.2)
            v = SKY + min(7, max(0, y // 22 + (2 if glow < 40 else 1 if glow < 66 else 0)))
            if y >= 150 + int(4 * math.sin(x / 19)):
                v = GROUND + min(4, (y - 146) // 10) + (noise(x, y, 2) < 12 and y < 185)
            d = math.hypot(x - 28, y - 24)
            if d < 13:
                v = MOON + (2 if d < 9 else 1) - (noise(x // 3, y // 3, 7) < 60)
            elif d < 18:
                v = SKY + 5
            elif y < 90 and noise(x, y, 1) == 7:
                v = MOON + 1
            if house(x, y):
                v = HOUSE + (1 if x < 84 else 0) + (y % 9 == 0) + (1 if 60 <= x < 108 and y < 95 else 0)
            if b[y][x]:
                if house(x, y):
                    v = HOUSE + 4 if y % 2 else LINE + 5
                elif x > 135 and y < 118 or x < 45:
                    v = IRON + 3
                else:
                    v = LINE + 4 - (y > 150)
            if 74 <= x < 90 and 79 <= y < 95 and math.hypot(x - 82, y - 86) < 7:
                v = HOUSE if b[y][x] and (x in (81, 82) or y in (86, 87)) else WINDOW + (2 if (x + y) % 5 else 1)
            if inside(x, y):
                v = BOARD + (0 if b[y][x] else 2 + (noise(x // 14, y // 3, 4) % 2) - (y % 12 == 0))
                if b[y][x] and 153 < x < 228 and 113 < y < 177:
                    v = LETTERS + (2 if y % 21 < 9 else 1)
            c.set(x, y, v)
    c.save('gate/screen', colours)
    FIRE = n['fire']
    for i in range(1, 9):
        f = Bits(f'gate/fire{i}').ink
        c = Canvas(64, 24)
        for y in range(24):
            for x in range(64):
                heat = 7 - y // 4 - abs(x - 32) // 9
                if f[y][x]:
                    c.set(x, y, FIRE + max(0, min(7, heat + 1)))
                elif noise(x, y, i) < 90 and heat > 1:
                    c.set(x, y, FIRE + max(0, heat - 2))
        c.save(f'gate/fire{i}', colours)


def title():
    n, colours = pal.table(pal.LOADING)
    BLOOD, GREEN, NIGHT = n['blood'], n['green'], n['night']
    b = masks_loading.bits()
    c = Canvas(256, 192, n['T_BLACK'])
    for y in range(192):
        for x in range(256):
            if not b[y][x]:
                d = math.hypot((x - 128) / 1.5, y - 70)
                v = NIGHT + max(0, min(5, int(6 - d / 17)))
                if (x + y) % 2 and d % 17 > 12:
                    v = max(NIGHT, v - 1)
                # the letters have a glow of one pixel
                if y < 144 and any(0 <= x + i < 256 and 0 <= y + j < 192 and b[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    v = BLOOD
                c.set(x, y, v)
            elif y < 13 or y >= 144:
                c.set(x, y, GREEN + (4 if y % 8 < 3 else 3 if y % 8 < 6 else 2))
            else:
                top = not (y and b[y - 1][x])
                left = not (x and b[y][x - 1])
                row = (y - 14) % 56 if y < 70 else (y - 70)
                v = 5 - row // 16
                if left:
                    v += 1
                if top:
                    v = 7
                c.set(x, y, BLOOD + max(2, min(7, v)))
    c.save('loading/screen', colours)
    DRESS = n['dress']
    for i in range(1, 9):
        f = Bits(f'dance/step{i}').ink
        c = Canvas(24, 32)
        rows = [y for y in range(32) if any(f[y])]
        top = min(rows)
        for y in range(32):
            for x in range(24):
                if f[y][x]:
                    k = y - top
                    lit = not (x and f[y][x - 1])
                    v = 5 if k < 5 else 4 if k < 7 else 1 + lit if k < 17 else 2 + lit
                    if k >= 28:
                        v = 0
                    if k < 2:
                        v = 7
                    c.set(x, y, DRESS + v)
                elif rows and top + 2 <= y <= top + 4 and x and x < 23 and any(f[y][:x]) and any(f[y][x + 1:]):
                    c.set(x, y, DRESS + 6)
        c.save(f'dance/step{i}', colours)


gate()
title()
