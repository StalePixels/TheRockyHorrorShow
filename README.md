# The Rocky Horror Show

The Rocky Horror Show, as it was on the 128K Spectrum in 1985, enhanced for the ZX Spectrum Next. It is the same game with new pictures in 256 colours, hardware sprites, and movement in every frame. It is made with [SPO/OGE](https://github.com/StalePixels/SPOOGE).

Brad or Janet is stuck in a machine behind the curtain of Frank's stage. You are the other one. Find the 15 pieces of the machine, carry them back one at a time, and get out before the clock is at 0.

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title in dripping red letters, with four dancers who do the Time Warp"> <img src="docs/screenshots/frank.png" width="256" height="192" alt="Frank talks to Brad in the dining room, with Rocky and Magenta near the table"> <img src="docs/screenshots/stage.png" width="256" height="192" alt="The stage with the curtain up and the machine partly built, with Rocky, Brad, Janet, Eddie and Riff-Raff in front">

## Get the game

The game is on SPUN, the Next's package manager: [The Rocky Horror Show Enhancer](https://spun.nextbestnetwork.com/catalogue/xus81e). On a Next with SPUN:

```
.spun get xus81e
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/xus81e/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/the_rocky_horror_show](https://www.stalepixels.com/dev/spooge/the_rocky_horror_show/).

## What you need

- A ZX Spectrum Next with 2 MB of RAM.
- The original game as a tape image, `RHS128.TAP`, 81739 bytes. The program downloads it when the Next is on WiFi. Without WiFi, put it in the folder of the NEX.

The original is not in this program. All its pictures, texts, rooms and its tune come from your copy.

## Start

Put `TheRockyHorrorShow.nex` on the SD card and open it in the Browser. Press a key at the gate. ENTER goes on after the dance, and 1 shows it again. Then choose Brad (B) or Janet (J), and the controls.

## Controls

The menu has these. CAPS SHIFT with 6 and 7 goes down and up, SPACE goes down too, and ENTER takes one.

| | Up | Down | Left | Right | Fire |
|---|---|---|---|---|---|
| Keyboard | A | S | N | M | SPACE |
| Kempston joystick | | | | | |
| Protek joystick | 7 | 6 | 5 | 8 | 0 |
| Sinclair joystick | 9 | 8 | 6 | 7 | 0 |
| Cursors | CAPS SHIFT + 7 | CAPS SHIFT + 6 | CAPS SHIFT + 5 | CAPS SHIFT + 8 | SPACE |

Redefine keys shows the keyboard. SPACE goes to the next key, ENTER takes it, CAPS SHIFT goes to the next line, and Q ends.

P stops the game, and P goes on.

## How to play

- Fire picks up a piece or a key. You can carry one of each.
- Walk against the curtain in the ballroom, and it goes up. Then walk to the frame of the machine with a piece.
- A key opens one door. Walk against the door.
- Frank, Magenta and Columbia want your clothes. Without them you cannot climb or escape. They are in some other room, and fire puts them on.
- Keep out of the way of Riff-Raff's ray, the rays in the laboratory, and Frank in the bedrooms.
- Eddie gets out when the freezer is too warm. The lamps in the freezer show which ladder to climb. Fire at its top.
- Fire at the top of a ladder in the laboratory stops the ray for a moment.
- The lift is between the ballroom and the laboratory.

## Build

You need git, GNU make, Python 3 and Docker.

```
git submodule update --init
make release
```

The program is `build/release/TheRockyHorrorShow.nex`. The build does not need the original.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
