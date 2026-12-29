# TheRockyHorrorShow

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/TheRockyHorrorShow.nex`. `make release` builds `build/release/TheRockyHorrorShow.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `src/game.h` has the page plan, `src/spooge.h` the pages of SPO/OGE.
The program needs a 2 MB Next (`--nex-2mb` in the `Makefile`).

## How this game works

`docs/map.md` describes the original: where everything is on the tape, and every rule with its numbers. The code is written from it.

| Path | What it is | Where |
|---|---|---|
| `src/main.c` | start, clock, the order of a game | main memory |
| `src/load.c` | all reads of the tape and the NEX, once | main memory |
| `src/sound.c` | the tune on the AY, the beeper | main memory |
| `src/send.c` | sprites and patterns in the vertical blank | main memory |
| `src/keys.c`, `src/draw.c` | the controls; rectangles, pictures, letters and colours on Layer 2 | main memory |
| `src/shared.c`, `src/rules/tables.c` | small tables of the banks, and the random numbers | main memory |
| `src/rules/` | the rules: `walk.c` where one can walk, `people.c` everybody else, `pass.c` a pass and a new game | bank 22 |
| `src/view/` | `room.c` rooms, lift, machine; `people_view.c` sprites; `view.c` panel, talk, deaths | bank 23 |
| `src/front/front.c` | gate, dance, menu, keys, end, credits | bank 16 |

### Memory

`load_all` reads everything. After it, MMU0 to MMU3 are windows (`MAP0` to `MAP3`), and no function may read a file or use the ROM. The interrupt puts MMU3 back. A function that needs a page maps it itself and leaves it.

A table that a bank indexes is in main memory: z80asm warns about it in a bank (`WORKAROUND` in `src/shared.c`).

### Rules

- `src/rules/` has no hardware in it and compiles for the computer too. It never draws. `g.want` and `g.talk` say what the view has to do.
- `walk()` is the same as the original for every place in every room: `test/rules/`. Run that test after a change in `walk.c`.
- A comment that starts with `Fault` marks a mistake of the original that is here on purpose.

### Time

The clocks of the original (the time, the freezer, the tune) go 50 times a second in the interrupt. At 60 Hz, `frame_time` leaves out one in six. A pass of the rules lasts `g.cost` sixteenths of a fiftieth of a second, as in the original for the room and the people in it, and a change of room lasts `room_change`. `view_frame` moves everybody a part of the way in each frame.

The beeper runs at 3.5 MHz with the original's loops, and the game stands meanwhile, as it did. `clock_sync` then forgets the time that went by.

### Picture

A room is one picture of 256x128 in RAM, made at the start: `src/view/room.c` draws the original's list in one bit a pixel and puts our mask from `data/rooms.bin` over it. `tools/rooms.py` does the same on the computer. Change both together.

There are two pictures of Layer 2. `room_build` draws on the hidden one and shows it, so a door or a piece goes without a flash. Small things (lift, gauge, clock, lamp, curtain) are drawn on the one that is shown.

People are sprites of 16x16 with 256 colours, with fixed slots in the pattern RAM. What stands in front of them (pillars, rails, statues) is cut from the room with the original's masks when the room starts, and has sprites too. The busiest room has 24 patterns of people and 24 of these.

Colours: 0 to 95 of Layer 2 are common, 96 to 223 are the room's. The sprites have the cast in 0 to 95 and the room's colours in 96 to 223. The colours of the speech bubble have the priority bit, so it is in front of the sprites.

### Art

`tools/art/palette.py` has all colours and writes `src/colours.h`. `cast.py`, `rooms.py`, `small.py` and `screens.py` paint the PNGs in `art/` from the original's pixels. After a change:

```
python3 tools/art/palette.py
python3 tools/art/cast.py          # or the one that changed
tools/masks.py make && python3 tools/rooms.py mask
```

`tools/tables.py` writes `gfx/pictures.json`. `tools/map/make.py` writes `tools/map/map.json`, and `tools/map/check.py` decodes the tape with it.

### Tests

`test/README.md` has them: the rules against the original in MAME's 128K Spectrum, and plans that play the NEX on the emulated Next.
