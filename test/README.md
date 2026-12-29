# Tests

They need the original in `original/`, MAME with its ROM sets, and a C compiler on the computer. A script names a variable that is missing.

## The rules, against the original

`original.sh LOG SECONDS LUA` runs the original in MAME's 128K Spectrum (`PINESY`, `ROCKY_ROMS`).

```
ROCKY_CASES=build/test/walk.bin test/original.sh build/test/walk.log 320 test/rules/walk.lua
cc -Isrc -o build/test/walk test/rules/walk_host.c src/rules/walk.c && build/test/walk build/test/walk.bin

ROCKY_CASES=build/test/pass.bin ROCKY_SEED=41 ROCKY_PASSES=2600 test/original.sh build/test/pass.log 420 test/rules/pass.lua
cc -Isrc -o build/test/pass test/rules/pass_host.c src/rules/*.c && build/test/pass build/test/pass.bin
```

`walk` asks for every place in every room. `pass` lets a random player play and compares each pass. `ROCKY_SEED` decides everything that is random, also the register of the CPU that gives Eddie's side, so a run can be repeated. A step of the freezer's gauge in the middle of a pass can differ too.

`time.lua` measures how long the original takes for a pass in each room, for each person in it, and for a change of room:

```
test/original.sh build/test/time.log 260 test/rules/time.lua
```

## The program, on the Next

`next/run.sh PLAN` starts the NEX from NextZXOS with pinesy-harness (`HARNESS`) and runs a plan that reads the state of the game from RAM. The game's seed is set at the start, so each run of a plan is the same game.

| Plan | What it checks |
|---|---|
| `start` | start-up, gate, dance, walk, menu, first steps |
| `rooms` | every room on the screen, with its people |
| `life` | lift, key and door, talk, clothes, pool, clock, a death |
| `stage` | curtain, all pieces, the end, the credits |
| `eddie` | he comes from both sides |
| `keys` | redefined keys, and the lamps of the freezer |
| `speed` | pictures and frames in the busiest room |
| `shots` | makes the scenes of `docs/screenshots/` |
| `download` | with `NO_TAPE=1 LIVE=1`: the download from the server |
