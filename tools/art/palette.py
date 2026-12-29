#!/usr/bin/env python3
"""The colours of the game: src/colours.h, and the palettes that the painters use.

A colour is three digits from 0 to 7, for red, green and blue. A star after it: Layer 2 shows it in
front of the sprites."""
import os

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLEAR = 227

COMMON = [  # name, colours
    ('C_BLACK', '000'), ('C_WHITE', '777'), ('C_RED', '711'), ('C_GREEN', '272'), ('C_BLUE', '237'),
    ('C_YELLOW', '761'), ('C_CYAN', '277'), ('C_MAGENTA', '726'),
    ('C_BUBBLE', '777*'), ('C_BUBBLE_EDGE', '113*'), ('C_BUBBLE_TEXT', '302*'), ('C_ROPE', '433'),
    ('C_SLOT', '101'), ('C_TIME_PAPER', '100'), ('C_CREDIT_PAPER', '501'), ('C_KEY', '213'),
    ('C_PARTNER', '101 754 643 421 632 751 346 234 746 524 777 555 310 532 611 112'),
    ('C_RED_1', '100 200 300 400 510 610 721 743'),
    ('C_STEEL_1', '011 122 233 344 455 566 677 777'),
    ('C_WOOD_1', '100 210 310 421 531 642 753 765'),
    ('C_PIECES', '012 023 035 146 257 367 772 377'),
    ('C_PIECES_DIM', '101 111 212 212 323 323 433 434'),
    ('C_GAUGE', '277 731'), ('C_GAUGE_PAPER', '101'),
    ('C_LAMP', '222 171 711 000'),
    ('C_LIGHT', '706 727 747 767 757 737 717 777'),
    ('C_GOLD_1', '210 430 650 762 775'),
    ('C_CLOTHES_1', '235 346 746 777'),
]
YOUNG = COMMON[16][1]
CAST = [
    ('young', YOUNG),
    ('cape', '000 101 203 304 777 666 445 612'),        # Frank, his face, his lips
    ('riff', '000 112 223 334 764 653 662 750'),        # tails, skin, hair, the weapon
    ('maid', '000 112 223 777 556 754 643 512 724 746'),    # dress, apron, skin, hair
    ('gold', '210 531 752 775 401 713 735'),            # Columbia's coat and hair
    ('rocky', '310 532 643 754 651 762 540'),           # skin, hair and trunks
    ('eddie', '000 111 233 455 677 611 733 754 532 731'),   # leather, chrome, red, skin
    ('pool', '113 257 477 777 711 744 511'),
    ('C_SHOT', '737 777'), ('C_RAY', '277 777'),
    ('more', '000 000 000 000 000 000 000 000 000 000 000 000 000 000 000 000'),
]
GATE = [
    ('black', '000'), ('sky', '001 002 102 103 203 204 304 405'), ('line', '012 023 034 145 256 367'),
    ('house', '101 112 213 223 324'), ('window', '541 762 775'), ('board', '210 321 432 543 654'),
    ('letters', '300 501 711 743'), ('ground', '011 021 121 132 232'), ('iron', '011 122 233 344'),
    ('fire', '200 400 610 730 751 762 774 777'), ('moon', '556 667 777'),
]
LOADING = [
    ('T_BLACK', '000'), ('T_TEXT', '775'), ('blood', '100 200 300 400 501 611 722 744'),
    ('green', '020 131 252 373 575'), ('night', '001 101 102 202 203 303 313'),
    ('dress', '112 345 556 667 777 754 643 421 611 500 751'),
]


def table(rows):
    """name -> first index, and the list of colours."""
    names, colours = {}, []
    for name, text in rows:
        names[name] = len(colours)
        colours += text.split()
    return names, colours


def rgb(c):
    return tuple(int(d) * 255 // 7 for d in c[:3])


def nxp(colours, count):
    out = b''
    for c in colours + ['000'] * (count - len(colours)):
        r, g, b = (int(d) for d in c[:3])
        out += bytes([r << 5 | g << 2 | b >> 1, b & 1 | (128 if c.endswith('*') else 0)])
    return out


def main():
    lines = ['/* Colours by name. tools/art/palette.py writes this file. */\n', '#ifndef COLOURS_H\n#define COLOURS_H\n\n']
    for rows, names in ((COMMON, None), (CAST, ('C_SHOT', 'C_RAY')), (LOADING, ('T_BLACK', 'T_TEXT'))):
        found, colours = table(rows)
        for name, first in found.items():
            if names is None and name.startswith('C_') or names and name in names:
                lines.append(f'#define {name} {first}\n')
    found, _ = table(GATE)
    lines.append(f'#define GATE_SKY {found["sky"]}\n#define GATE_GROUND {found["ground"]}\n#define GATE_GROUND_Y 150\n\n#endif\n')
    open(os.path.join(TOP, 'src', 'colours.h'), 'w').writelines(lines)
    os.makedirs(os.path.join(TOP, 'gfx', 'palettes'), exist_ok=True)
    for name, rows, count in (('common', COMMON, 96), ('cast', CAST, 96), ('gate', GATE, 256), ('loading', LOADING, 256)):
        colours = table(rows)[1]
        assert len(colours) <= count, (name, len(colours))
        assert all(c[:3] != '707' for c in colours)
        open(os.path.join(TOP, 'gfx', 'palettes', name + '.nxp'), 'wb').write(nxp(colours, count))
        print(name, len(colours))


if __name__ == '__main__':
    main()
