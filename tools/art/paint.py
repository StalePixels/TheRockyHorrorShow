"""What the painters share: the plain picture of an id, a canvas of indexes, and its PNG."""
import os
import sys

from PIL import Image

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools'))
sys.path.insert(0, os.path.join(TOP, 'tools', 'art'))
import palette as pal
import pictures as pics

CLEAR = 227
ORIGINAL = os.path.join(TOP, 'original', 'RHS128.TAP')


def tape():
    if not os.path.exists(ORIGINAL):
        sys.exit('original/RHS128.TAP is missing')
    return open(ORIGINAL, 'rb').read()


class Bits:
    """The original's pixels of a picture: ink[y][x], and what its AND mask hides, when the mask comes after it."""
    tables = pics.Tables()
    data = tape()

    def __init__(self, name, mask=False):
        p = next(q for q in self.tables.pictures if q.id == name)
        self.w, self.h = p.width, p.height
        raw = p.original({1: self.data})
        flat = p.expand(raw)
        self.ink = [[flat[y * self.w + x] > 0 for x in range(self.w)] for y in range(self.h)]
        if mask:
            file, offset, length = p.pieces[0]
            at = offset + p.source + p.source_size
            rows = self.data[at:at + p.source_size]
            self.hides = [[not rows[y * (self.w // 8) + x // 8] & 128 >> (x & 7) for x in range(self.w)] for y in range(self.h)]


class Canvas:
    def __init__(self, w, h, fill=CLEAR):
        self.w, self.h = w, h
        self.p = [[fill] * w for _ in range(h)]

    def set(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.p[y][x] = c

    def get(self, x, y, other=CLEAR):
        return self.p[y][x] if 0 <= x < self.w and 0 <= y < self.h else other

    def rect(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.set(i, j, c)

    def save(self, name, colours):
        """colours: the 256 of the PNG, as three digits."""
        im = Image.new('P', (self.w, self.h))
        flat = []
        for c in (colours + ['000'] * 256)[:256]:
            flat += pal.rgb(c)
        flat[3 * CLEAR:3 * CLEAR + 3] = [255, 0, 255]
        im.putpalette(flat)
        im.putdata([c for row in self.p for c in row])
        path = os.path.join(TOP, 'art', name + '.png')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        im.save(path)


def outside(bits):
    """The light pixels that hang together with the edge of the picture or with what is behind it."""
    w, h = bits.w, bits.h
    out = [[False] * w for _ in range(h)]
    todo = [(x, y) for y in range(h) for x in range(w)
            if not bits.ink[y][x] and (not bits.hides[y][x] or x in (0, w - 1) or y in (0, h - 1))]
    for x, y in todo:
        out[y][x] = True
    while todo:
        x, y = todo.pop()
        for i, j in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= i < w and 0 <= j < h and not bits.ink[j][i] and not out[j][i]:
                out[j][i] = True
                todo.append((i, j))
    return out


def halo(bits):
    """The light line of one pixel around a figure."""
    w, h = bits.w, bits.h
    def free(x, y):
        return not (0 <= x < w and 0 <= y < h) or not bits.hides[y][x] and not bits.ink[y][x]
    return [[not bits.ink[y][x] and any(free(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))) for x in range(w)] for y in range(h)]
