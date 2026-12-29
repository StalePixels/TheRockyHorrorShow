#!/usr/bin/env python3
"""Paints the rooms: art/rooms/*.png. The lines are the original's. Each part of a room has a stuff,
and the stuff says how its light areas and its lines are coloured. Walls, floors and frames are ours."""
import importlib.util
import os
import sys

from paint import Canvas, TOP, tape

spec = importlib.util.spec_from_file_location('bits', os.path.join(TOP, 'tools', 'rooms.py'))
bits = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bits)

F = 96
# Ramps of 8, dark to light. The first three are the room's own.
RAMPS = ['wall', 'floor', 'cloth', 'wood', 'gold', 'steel', 'stone', 'dark', 'skin', 'brick', 'sky', 'fruit', 'glass', 'edge', 'side', 'glow']
SHARED = {
    'wood': '100 200 310 421 531 632 743 754', 'gold': '100 210 320 430 540 651 762 775',
    'steel': '001 112 223 334 445 556 667 777', 'stone': '111 222 322 433 544 655 766 777',
    'dark': '000 001 101 102 112 202 213 223', 'skin': '100 310 421 532 643 754 765 777',
    'brick': '100 200 300 311 411 421 522 633', 'sky': '001 002 003 103 114 125 236 457',
    'fruit': '010 120 131 242 353 611 731 762', 'glass': '012 023 034 145 256 367 477 777',
    'edge': '000 200 310 420 531 642 753 775', 'glow': '020 040 151 272 474 676 760 700',
}
LOOK = {        # wall, floor, cloth, and the wall at the side
    0: ('201 302 303 403 414 514 525 625', '100 110 211 221 322 432 443 554', '300 400 500 611 721 733 744 755', '100 201 202 302 303 403 413 514'),
    2: ('100 200 201 301 302 402 413 513', '101 111 112 212 223 323 334 445', '100 200 300 400 511 621 632 743', '100 100 200 201 301 302 402 412'),
    5: ('012 023 033 134 144 245 256 356', '111 122 222 233 333 344 455 566', '100 200 300 400 511 621 632 743', '011 012 022 123 133 134 244 245'),
    8: ('010 110 120 121 131 231 242 343', '100 100 200 210 310 321 421 532', '100 200 300 400 501 611 722 733', '010 010 110 120 121 131 231 232'),
    9: ('100 100 200 200 300 301 401 501', '100 100 200 201 301 311 412 522', '100 200 300 400 500 611 721 743', '000 100 100 100 200 200 300 301'),
    10: ('012 013 023 034 135 145 256 367', '123 234 245 345 356 457 567 677', '012 023 034 145 256 367 477 777', '011 012 013 023 034 134 145 256'),
    11: ('110 210 220 320 330 430 441 541', '100 110 210 211 321 322 432 543', '100 200 300 400 500 611 721 743', '100 110 210 210 220 320 330 430'),
    12: ('001 001 002 002 003 103 104 205', '001 001 002 102 103 113 214 225', '001 002 003 014 025 136 247 457', '000 001 001 001 002 002 003 103'),
    13: ('001 012 013 023 024 034 045 146', '013 024 025 035 146 157 267 377', '100 200 300 400 500 611 721 743', '001 001 012 013 023 024 034 045'),
}
SAME = {1: 0, 3: 2, 4: 2, 6: 5, 7: 5}
# Where the wall ends: its last row, and the corners at the left and at the right.
SHAPE = {0: (88, 56, None), 1: (88, None, 200), 2: (96, 32, None), 3: (96, None, None), 4: (96, None, 208), 5: (88, 56, None), 6: (88, None, None),
         7: (88, None, 200), 8: (96, 48, 207), 9: (96, 56, 215), 10: (88, 56, 200), 11: (88, 56, 200), 12: (96, 40, 199), 13: (128, None, None)}

# What each picture of the original is, by its address: (stuff, how). How: 'all' every light pixel, 'ink' only the lines in the stuff's own colour, 'in' those that the lines close
# in, 'line' only the lines, 'round' all, lit as a column, 'hole' the lines are a dark opening.
PARTS = {}


def kind(what, how, *addresses):
    for a in addresses:
        PARTS[a] = (what, how)


kind('wood', 'in', 0x67C8, 0x7DD8)
kind('gold', 'round', 0x68E8, 0x6A08, 0x6A10, 0x6A18, 0x6A20, 0x6A28)
kind('stone', 'rail', 0x69E8, 0x6988)
kind('line', 'line', 0x6908, 0x6910, 0x6A00, 0x6918, 0x6948, 0x6978, 0x6DC0, 0x6E48, 0x6F80, 0x7588, 0x7578, 0x7568, 0x7558, 0x73E8, 0x7348, 0x77E0,
     0x77F0, 0x7BD8, 0x7BC8, 0x7BB8, 0x7B98, 0x7FB0, 0x7FD0, 0x7FF0, 0x7F88, 0x7C50, 0x7C70, 0x7C80, 0x7C90, 0x7D00, 0x7DC8, 0x7188, 0x71A8, 0x71C8, 0x7858,
     0x7888, 0x7B38, 0x7B48, 0x7B18, 0x7B10)
kind('floor', 'line', 0x6AE0, 0x6D70, 0x7F40)
kind('skin', 'all', 0x6A30, 0x6D40)
kind('skin', 'in', 0x70D0)
kind('dark', 'hole', 0x6A50, 0x6A80, 0x6B30, 0x7D08)
kind('steel', 'in', 0x6B78, 0x6BC0, 0x7F48)
kind('stone', 'round', 0x6C18, 0x6C00, 0x6E30, 0x7690, 0x76D8, 0x7708)
kind('stone', 'in', 0x6DD0, 0x6E18, 0x7630, 0x76A8, 0x7170, 0x7098, 0x7078, 0x6E68)
kind('wood', 'all', 0x6C48, 0x6D08)
kind('stone', 'in', 0x6F40)
kind('cloth', 'in', 0x6EA0, 0x6EE0, 0x6F00)
kind('gold', 'in', 0x6E98, 0x7160, 0x71E8, 0x6F90)
kind('gold', 'all', 0x6FA8, 0x7068, 0x70B0)
kind('cloth', 'all', 0x70C0, 0x70A8, 0x7918, 0x7AA0, 0x7AA8)
kind('steel', 'in', 0x7318, 0x7308, 0x7388, 0x7390, 0x7398, 0x74D8, 0x7428, 0x7598, 0x75F8, 0x7600, 0x7608, 0x7610, 0x7618, 0x74F8, 0x7518, 0x7548)
kind('steel', 'ink', 0x7410)
kind('glass', 'in', 0x7430)
kind('glow', 'line', 0x74A8, 0x7368)
kind('steel', 'in', 0x73A0, 0x73F8, 0x7810, 0x7840, 0x7F98, 0x7B78, 0x7B90, 0x7738, 0x77C8)
kind('glass', 'in', 0x7898)
kind('glass', 'all', 0x7C10, 0x7C18, 0x7C20, 0x7C28, 0x7C38, 0x7C08)
kind('glass', 'line', 0x7AB0)
kind('steel', 'in', 0x7CA0, 0x7E38, 0x7EF8)
kind('fruit', 'in', 0x7F00)


def ramp(name):
    return F + 8 * RAMPS.index(name)


WALL, FLOOR, CLOTH, WOOD, GOLD, STEEL, STONE, DARK, SKIN, BRICK, SKY, FRUIT, GLASS, EDGE, SIDE, GLOW = (F + 8 * i for i in range(16))


def noise(x, y, n):
    v = (x * 374761393 + y * 668265263 + n * 974711) & 0xFFFFFFFF
    v = (v ^ v >> 13) * 1274126177 & 0xFFFFFFFF
    return (v ^ v >> 16) & 0xFF


def wall_colour(room, x, y, last):
    """Paper with a pattern, lighter in the middle of its height."""
    lab = room in (5, 6, 7, 10)
    if room == 13:                          # water
        wave = (x // 3 + (y // 5) * 7 + (y % 5 > 2)) % 11
        return WALL + (1 + y // 24 if wave else 3 + y // 32)
    if lab:                                 # tiles
        if x % 16 == 0 or y % 16 == 8:
            return WALL + 2
        light = 5 if (y < last - 12) else 4
        return WALL + (light + 1 if x % 16 == 1 or y % 16 == 9 else light)
    u, v = x % 16 - 8, (y + (8 if x // 16 % 2 else 0)) % 24 - 12
    a, b = abs(u), abs(v)
    base = 4 if y > 12 else 3
    if room in (9, 12):
        base = 2 + (y > 40)
    if y >= last - 6:                       # the board along the floor
        return WOOD + (5 if y == last - 6 else 3 if y < last - 1 else 1)
    if a + b * 2 // 3 == 6 or a + b == 2 or (b == 9 and a < 2):
        return WALL + base + 1
    if u == -8:
        return WALL + base - 1
    return WALL + base


def floor_colour(room, x, y, last):
    """Boards or slabs that go to a point far away."""
    depth = y - last
    if room in (2, 3, 4, 5, 6, 7):
        across = int((x - 128) * 40 / (depth + 40) + 512) // 10
        down = int(400 / (depth + 18))
        light = 5 if (across + down) % 2 else 3
    elif room == 10:
        light = 5 + (noise(x // 5, y // 2, 3) % 3 == 0) - (noise(x // 9, y // 3, 5) % 4 == 0)
    else:
        across = int((x - 128) * 40 / (depth + 40) + 512)
        light = 4 + (across // 8 % 2)
        if across % 8 == 0:
            light = 2
    if depth < 3:
        light -= 1
    return FLOOR + max(0, min(7, light + (depth > 22)))


def painter(room, r):
    look = LOOK[SAME.get(room, room)]
    c = Canvas(256, 128)
    last, lx, rx = SHAPE[room]
    for y in range(128):
        for x in range(256):
            left = lx is not None and x < lx
            right = rx is not None and x >= rx
            edge = last
            if left:
                edge = last + (lx - x) * 3 // 4
            elif right:
                edge = last + (x - rx) * 3 // 4
            if y >= edge:
                c.set(x, y, floor_colour(room, x, y, last))
            elif left or right:
                v = wall_colour(room, x, y - (edge - last), last)
                c.set(x, y, SIDE + v - WALL if WALL <= v < WALL + 8 else v)
            else:
                c.set(x, y, wall_colour(room, x, y, last))
    return c, look


def closed(b, x0, y0, w, h):
    """The light pixels of a box that no light way joins to its edge."""
    free = set()
    todo = [(x, y) for x in range(x0, x0 + w) for y in range(y0, y0 + h) if (x in (x0, x0 + w - 1) or y in (y0, y0 + h - 1)) and not b[y][x]]
    while todo:
        p = todo.pop()
        if p in free:
            continue
        free.add(p)
        for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            x, y = p[0] + i, p[1] + j
            if x0 <= x < x0 + w and y0 <= y < y0 + h and not b[y][x] and (x, y) not in free:
                todo.append((x, y))
    return free


def windows(room, c, b, parts):
    """Behind the arches of the ballroom and the dining room is the night."""
    spans = {2: [(66, 100), (106, 140), (146, 180), (186, 220), (226, 247)], 3: [(8, 14), (241, 247)], 4: [(8, 26), (34, 66), (74, 106), (114, 146)],
             8: [(58, 98), (106, 146), (154, 194)]}.get(room, ())
    bottom = 72
    for x0, x1 in spans:
        for y in range(14 if room != 8 else 12, bottom):
            for x in range(x0, x1):
                v = SKY + min(6, y // 12)
                n = noise(x, y, 9)
                if n < 2 and y < 50:
                    v = SKY + 7
                hill = 60 - (abs((x * 7 + room * 40) % 90 - 45) // 5)
                if y > hill:
                    v = SKY + 1
                c.set(x, y, v)


def shaft(c, x0, y1):
    for y in range(8, y1):
        for x in range(x0, x0 + 24):
            row = y // 5
            if y % 5 == 0 or (x + (row % 2) * 5) % 10 == 0:
                v = BRICK
            else:
                v = BRICK + 2 + (noise(x // 10 + row % 2, row, 1) % 3)
            c.set(x, y, v)


def frame(c):
    shine = [2, 5, 7, 6, 4, 6, 3, 0]
    for y in range(128):
        for x in range(256):
            d = min(x, 255 - x, y)
            if d < 8:
                v = shine[d]
                along = x if d == y else y
                if d in (3, 4) and along % 8 in (2, 3, 4):
                    v = 7 if along % 8 == 2 else 2
                c.set(x, y, EDGE + v)


def paint(room, t):
    r = bits.Room(t, room)
    b = r.bits
    c, look = painter(room, r)
    windows(room, c, b, r.parts)
    if room == 4:
        shaft(c, 176, 96)
    if room == 7:
        shaft(c, 168, 88)
    bright = room in (9, 10, 12, 13)        # here the original draws light lines on dark
    for address, cx, cy, w, h, mirror in r.parts:
        what, how = PARTS.get(address, ('steel', 'in'))
        x0, y0, pw, ph = cx * 8, cy * 8, w * 8, h * 8
        if y0 >= 128:
            continue
        ph = min(ph, 128 - y0)
        if room == 0 and address == 0x6A80:     # the passage ends at the rail, which is drawn over it
            ph = 40 - y0
        if address in (0x6DD0, 0x6E18, 0x7630, 0x76A8):     # the busts: what is between their lines
            for y in range(y0 + (9 if address == 0x7630 else 0), y0 + ph):     # above it are pipes
                inks = [i for i in range(x0, min(256, x0 + pw)) if b[y][i]]
                for x in range(min(inks), max(inks) + 1) if inks else ():
                    c.set(x, y, STONE + (1 if b[y][x] else 6 if x < (min(inks) + max(inks)) // 2 else 4))
            if address != 0x7630:
                continue
            what, how, ph = 'steel', 'ink', 9
        if how == 'line':
            for y in range(y0, y0 + ph):
                for x in range(x0, min(256, x0 + pw)):
                    if b[y][x]:
                        v = c.get(x, y)
                        c.set(x, y, GLOW + 3 if what == 'glow' else GLASS + 7 if what == 'glass' else (v & ~7) + max(0, (v & 7) - 3) if v >= F else v)
            continue
        base = ramp(what)
        free = closed(b, x0, y0, min(pw, 256 - x0), ph) if how == 'in' else ()
        for y in range(y0, y0 + ph):
            for x in range(x0, min(256, x0 + pw)):
                ink = b[y][x]
                if how == 'hole':
                    if ink:
                        solid = all(0 <= x + i < 256 and 0 <= y + j < 128 and b[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                        c.set(x, y, DARK + (min(6, (y - y0) // 6) if solid else 0))
                    elif (x, y) not in free and not mirror and address != 0x7D08 and y > 8:
                        near = any(0 <= x + i < 256 and b[y][x + i] for i in (-2, -1, 1, 2))
                        if near:
                            c.set(x, y, WOOD + 4)
                    continue
                if how == 'ink' and not ink:
                    continue
                if ink:
                    dark = 2 if address in (0x6DD0, 0x6E18, 0x7630, 0x7410) else 0
                    if how == 'round':
                        dark = 1 if x % 8 in (2, 3) else 0
                    if what == 'cloth' and how == 'all':
                        dark = 1 + (x * 3 // 8 % 3)
                    if bright and what in ('glass', 'steel'):
                        dark = 7 if what == 'glass' else 5
                    if bright and what == 'cloth':
                        dark = 5 + (x // 3 + y // 9) % 3
                    if bright and what == 'gold':
                        dark = 5 + (y % 3 == 0)
                    if room == 8 and what == 'gold':
                        dark = 2
                    c.set(x, y, base + dark)
                elif how == 'round':
                    span = pw if address in (0x6C18, 0x6C00, 0x6E30, 0x7690, 0x76D8, 0x7708) else 8
                    k = (x - x0) % span * 8 // span
                    if address in (0x6C18, 0x6C00, 0x7708, 0x76D8, 0x6E30, 0x7690):
                        inks = [i for i in range(x0, min(256, x0 + pw)) if b[y][i]]
                        if not inks or not min(inks) < x < max(inks):
                            continue
                        c.set(x, y, base + (4, 7, 7, 6, 5, 4, 3, 2)[k])
                    else:
                        c.set(x, y, base + (4, 6, 7, 6, 5, 4, 3, 3)[k])
                elif how == 'rail':
                    if y - y0 < 6 or y - y0 > ph - 6:
                        c.set(x, y, base + 7 - (y - y0) % 6 // 2)
                    else:
                        c.set(x, y, base + (5, 7, 6, 5, 4, 3, 4, 4)[x % 8])
                elif how == 'all' or (x, y) not in free:
                    v = 6 if not (x + 1 < 256 and b[y][x + 1]) else 4
                    if what == 'cloth' and how == 'all':
                        fold = (x + (y // 14 if room in (9, 12) else 0)) % 9
                        v = (3, 5, 6, 7, 6, 5, 4, 3, 2)[fold]
                        if bright:
                            v = max(1, v - 3)
                    elif what == 'wood':
                        v = 5 + ((y * 2 + x // 7) % 5 == 0) - (address == 0x6D08 and y % 8 > 4)
                    elif what == 'skin' and address in (0x6A30, 0x6D40):
                        v = 5 if y - y0 > 3 else 4
                    if bright and what == 'cloth' and how == 'in':
                        v = 3
                    c.set(x, y, base + v)
    if room == 3:                           # the stage curtain, red velvet with a gold hem
        for y in range(32, 80):
            for x in range(56, 200):
                fold = (x + 3) % 12
                v = (2, 3, 4, 5, 6, 5, 5, 4, 3, 2, 1, 1)[fold]
                if b[y][x]:
                    v = max(0, v - 2)
                c.set(x, y, CLOTH + v if y < 76 else GOLD + 3 + v // 2)
    frame(c)
    colours = ['000'] * F
    ramps = dict(SHARED, wall=look[0], floor=look[1], cloth=look[2], side=look[3])
    for name in RAMPS:
        colours += ramps[name].split()
    c.save(f'rooms/{room:02}', colours)


if __name__ == '__main__':
    t = tape()
    for n in ([int(a) for a in sys.argv[1:]] or range(14)):
        paint(n, t)
