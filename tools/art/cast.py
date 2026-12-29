#!/usr/bin/env python3
"""Paints everybody and the things in the pool. A figure is dark lines on light areas. Each has bands
of rows, and a band has the ramp for its light areas and the colour of its lines."""
from paint import Bits, Canvas, CLEAR, halo, pal

NAMES, COLOURS = pal.table(pal.CAST)
Y, CAPE, RIFF, MAID, GOLD, ROCKY, EDDIE, POOL = (NAMES[n] for n in ('young', 'cape', 'riff', 'maid', 'gold', 'rocky', 'eddie', 'pool'))


def figure(name, bands, deep=None, fix=None, keep_halo=lambda x, y: False):
    """bands: (last row, light, shade, line). deep: (last row, dark, lighter, lightest) for solid ink."""
    b = Bits(name, True)
    c = Canvas(b.w, b.h)
    edge = halo(b)

    def ink(x, y):
        return 0 <= x < b.w and 0 <= y < b.h and b.ink[y][x]

    for y in range(b.h):
        light, shade, line = next(v for last, *v in bands if y <= last)
        for x in range(b.w):
            if b.ink[y][x]:
                col = line
                if deep:
                    last, *d = next(v for v in deep if y <= v[0])
                    if all(ink(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                        run = 0
                        while ink(x - run - 1, y):
                            run += 1
                        col = d[2] if run in (2, 3) else d[1] if run in (1, 4) or run % 4 == 0 else d[0]
                c.set(x, y, col)
            elif b.hides[y][x] and (not edge[y][x] or keep_halo(x, y)):
                # the light comes from the left: a light pixel with a line right of it is in shade
                c.set(x, y, shade if ink(x + 1, y) or ink(x, y - 1) and not ink(x - 1, y) else light)
    if fix:
        fix(b, c)
    c.save(name, COLOURS)


SKIN, SKIN2, BROWN, BLOND, BLOND2, BLUE, BLUE2, PINK, PINK2, WHITE, GREY, SHOE, SKIN3, TIE, NAVY = (Y + i for i in range(1, 16))


def many(name, n, *a, **k):
    for i in range(1, n + 1):
        figure(f'{name}{i}', *a, **k)


def young():
    brad = [(3, SKIN, SKIN2, BROWN), (8, SKIN, SKIN2, BROWN), (15, BLUE, BLUE2, NAVY), (16, SKIN, SKIN2, NAVY), (28, GREY, BLUE, NAVY), (31, GREY, GREY, SHOE)]
    back = [(8, SKIN, SKIN2, BROWN)] + brad[2:]
    hair = [(8, SHOE, BROWN, SKIN3), (31, NAVY, NAVY, BLUE2)]

    def tie(b, c):
        for y in range(9, 14):
            for x in range(6, 10):
                if c.get(x, y) == BLUE and (b.ink[y][x - 1] or b.ink[y][x + 1]):
                    c.set(x, y, WHITE)
    many('cast/brad_side', 4, brad, hair)
    many('cast/brad_front', 3, brad, hair, tie)
    many('cast/brad_back', 3, back, hair)
    janet = [(9, SKIN, SKIN2, BLOND2), (14, PINK, PINK2, SKIN3), (15, WHITE, PINK, PINK2), (23, PINK, PINK2, PINK2), (28, SKIN, SKIN2, SKIN3), (31, SKIN, SKIN2, TIE)]
    jhair = [(10, SKIN3, BLOND2, BLOND), (31, PINK2, PINK2, PINK)]
    many('cast/janet_side', 4, janet, jhair)
    many('cast/janet_front', 3, janet, jhair)
    many('cast/janet_back', 3, janet, jhair)
    many('bare/brad', 2, [(8, SKIN, SKIN2, BROWN), (15, SKIN, SKIN2, SKIN3), (19, WHITE, GREY, SKIN3), (31, SKIN, SKIN2, SKIN3)], hair)
    many('bare/janet', 2, [(9, SKIN, SKIN2, BLOND2), (13, SKIN, SKIN2, SKIN3), (19, SKIN, SKIN2, PINK2), (31, SKIN, SKIN2, SKIN3)], jhair)


def frank():
    black, dark, mid, high, white, pale, grey, lips = (CAPE + i for i in range(8))
    deep = [(8, black, dark, mid), (31, black, dark, mid)]

    def lip(b, c):
        for y in range(5, 8):
            for x in range(3, 12):
                if b.ink[y][x] and not b.ink[y][x - 1] and not b.ink[y][x + 1] and y >= 6:
                    c.set(x, y, lips)

    def lining(b, c):
        # the light line down the front, and the edge of the hood, are the red inside of the cape
        for y in range(9, 32):
            for x in range(b.w):
                if c.get(x, y) in (white, pale):
                    c.set(x, y, lips)
    many('cast/frank_front', 3, [(8, white, pale, black), (31, white, pale, black)], deep, lambda b, c: (lining(b, c), lip(b, c)))
    many('cast/frank_side', 3, [(8, white, pale, black), (31, white, pale, black)], deep, lambda b, c: (lining(b, c), lip(b, c)))
    many('cast/frank_back', 3, [(8, high, mid, black), (31, high, mid, black)], deep)


def riff():
    black, dark, mid, skin, skin2, hair, hair2, brass = (RIFF + i for i in range(8))

    def arms(b, c):
        for y in range(b.h):
            for x in range(b.w):
                v = c.get(x, y)
                if v == CLEAR:
                    continue
                if x >= 20:                         # the weapon, with three prongs
                    c.set(x, y, brass if b.ink[y][x] else hair)
                elif y < 8 and 11 <= x < 16 and not b.ink[y][x]:
                    c.set(x, y, hair)
                elif y < 9 and x >= 16 and b.ink[y][x] and y < 3:
                    c.set(x, y, hair2)
    many('cast/riff', 4, [(9, skin, skin2, black), (15, mid, dark, black), (31, mid, dark, black)], [(31, black, dark, mid)], arms)


def maids():
    black, dark, mid, white, grey, skin, skin2, hair, hair2, hair3 = (MAID + i for i in range(10))
    gold, gold2, gold3, gold4, h, h2, h3 = (GOLD + i for i in range(7))
    legs = [(23, white, grey, black), (28, skin, skin2, dark), (31, skin, skin2, black)]
    many('cast/magenta', 4, [(7, hair2, hair, hair), (12, skin, skin2, hair), (13, white, grey, black)] + legs,
         [(6, hair, hair2, hair3), (31, black, dark, mid)],
         lambda b, c: [c.set(x, y, skin) for y in range(4, 8) for x in range(7, 11) if c.get(x, y) == hair2 and not b.ink[y][x]])
    many('cast/columbia', 4, [(7, h2, h, h), (12, skin, skin2, gold), (13, gold4, gold3, gold), (23, gold4, gold3, gold), (28, skin, skin2, h), (31, skin, skin2, gold)],
         [(6, h, h2, h3), (22, gold2, gold3, gold4), (31, h, h2, h3)])
    b = Bits('cast/columbia_head')
    c = Canvas(b.w, b.h)
    for y in range(8):
        for x in range(16):
            if b.ink[y][x]:
                c.set(x, y, h2 if y > 3 and x < 8 else h3 if y == 3 else h)
    # the face between the lines
    for y in range(4, 8):
        xs = [x for x in range(16) if b.ink[y][x]]
        for x in range(min(xs), max(xs)) if xs else ():
            if not b.ink[y][x]:
                c.set(x, y, skin)
    c.save('cast/columbia_head', COLOURS)


def rocky():
    line, skin3, skin2, skin, hair, hair2, gold = (ROCKY + i for i in range(7))

    def trunks(b, c):
        for y in range(16, 21):
            for x in range(b.w):
                if c.get(x, y) != CLEAR and 6 <= x < 17:
                    c.set(x, y, gold if b.ink[y][x] else hair2)
    many('cast/rocky', 4, [(7, skin, skin2, gold), (31, skin, skin2, line)], [(4, gold, hair, hair2), (31, line, line, skin3)], trunks)


def eddie():
    black, dark, steel, steel2, chrome, red, red2, skin, skin2, orange = (EDDIE + i for i in range(10))

    def bike(b, c):
        for y in range(b.h):
            for x in range(b.w):
                if c.get(x, y) == CLEAR:
                    continue
                i = b.ink[y][x]
                if y < 8 and 12 <= x < 24:
                    c.set(x, y, dark if i else (skin if y > 3 else red2))
                elif y < 18 and 10 <= x < 22:
                    c.set(x, y, black if i else steel)
                elif y >= 20 and (x < 13 or x >= 26):
                    c.set(x, y, black if i else chrome)
                elif 14 <= x < 30 and 12 <= y < 21:
                    c.set(x, y, black if i else red2)
                else:
                    c.set(x, y, dark if i else steel2)
    figure('cast/eddie', [(31, chrome, steel2, black)], None, bike)
    b, whole = Bits('cast/eddie_wheels'), Bits('cast/eddie', True)
    c = Canvas(b.w, b.h)
    edge = halo(whole)
    for y in range(8):
        for x in range(b.w):
            if b.ink[y][x]:
                c.set(x, y, black)
            elif whole.hides[24 + y][x] and not edge[24 + y][x]:
                c.set(x, y, chrome if x < 13 or x >= 26 else steel2)
    c.save('cast/eddie_wheels', COLOURS)


def pool():
    deep, blue, cyan, white, red, pink, brown = (POOL + i for i in range(7))
    figure('pool/thing1', [(23, white, cyan, deep)], [(23, red, red, pink)])
    figure('pool/thing2', [(23, white, cyan, deep)], [(23, deep, blue, blue)])

    def spots(b, c):
        for x, y in ((4, 7), (8, 5), (9, 5), (12, 7), (13, 7), (17, 6), (6, 9), (15, 9), (16, 9)):
            if b.ink[y][x]:
                c.set(x, y, white)
        for y in range(12, 24):
            for x in range(24):
                if b.ink[y][x]:
                    c.set(x, y, cyan if x < 13 else blue)
    figure('pool/thing3', [(23, white, cyan, brown)], [(23, red, red, pink)], spots)


young(); frank(); riff(); maids(); rocky(); eddie(); pool()
