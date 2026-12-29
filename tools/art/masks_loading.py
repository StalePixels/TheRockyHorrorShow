"""The pixels of the loading screen, which game.cfg and not gfx/pictures.json describes."""
from paint import tape


def bits():
    t = tape()[741:741 + 6144]
    return [[t[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x // 8] >> (7 - x % 8) & 1 for x in range(256)] for y in range(192)]
