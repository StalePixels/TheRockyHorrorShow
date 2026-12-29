# Map of the original

The original is a tape image for a 128K Spectrum, `RHS128.TAP`. Numbers with `0x` are hexadecimal. `tools/map/map.json` has the place of every item and `tools/map/check.py` decodes them all.

## The tape

| Data at | Length | In memory | What |
|---|---|---|---|
| 24 | 288 | BASIC | loader |
| 337 | 400 | 0xB7D4 | code that loads the rest |
| 741 | 16384 | bank 5, 0x4000 | loading screen, workspace, room lists, room pictures |
| 17129 | 16384 | bank 0, 0xC000 | sprites, doors, pieces. Its first 0x1000 and the 0x1000 after it are screen buffers |
| 33517 | 16384 | bank 1, 0xC000 | title, dance, control keys, music, panel |
| 49905 | 16384 | bank 3, 0xC000 | gate picture, end, credits |
| 66293 | 13905 | 0x8179 | the game's code and tables |
| 80202 | 1536 | 0xBA00 | the lift's doors, digits, undressed player, candle |

The start at 0x818E moves three tables: 0xB6AB to 0xB8BB (0x70 bytes, places of the pieces), 0xB71B to 0xB92B (0xA1 bytes, doors and keys), and 0x7278 to 0xB82B (0x90 bytes, the lift cage). In this map the addresses are those after the move.

A position is x and y in pixels of the top left corner. `feet` is y + 32 for everybody. The play area is 256x128, with a frame of one cell.

## Rooms

Rooms are 0 to 12, and 13 is the pool. The table at 0x8270 has a word for each of 0 to 12: the offset from 0x5E68 to the room's list. A list has a count, then its pieces:

| Byte | What |
|---|---|
| 1 | bit 7 a repeat count follows byte 2, bit 6 repeats go down and not right, bit 5 mirrored, bits 4 to 0 high part of the picture's offset from 0x67C8 |
| 2 | low part of the offset |
| (3) | repeat count, 1 without it |
| 4 | bits 7 and 6 how to draw (0 copy, 1 OR, 2 with its mask, which follows the pixels), bits 4 to 0 column |
| 5 | row |
| 6 | high half height in cells, low half width in cells |

Pictures have their rows from the top. Room 12 has the list of room 9 and the whole picture is mirrored. In room 3, columns 16 to 31 are the mirror of 0 to 15, then the wall sign at row 13 column 23 is drawn. The colour of a room is an attribute at 0x828A. The frame is five characters at 0x8FE9 and after.

Room 13 has its own list: the lamp and door shapes of 0x6A50 (3x2 cells) and 0x6B30 (3x3) at rows 5 and 7, column 12.

| Room | What it is | Exits |
|---|---|---|
| 0 | hall with the front door, the gallery and two pillars | 1, 8, 11 |
| 1 | stairs | 0, 2, 13 |
| 2, 4 | ballroom | 1, 3, 4, 7 by the lift |
| 3 | ballroom stage with the curtain and the machine | 2, 4 |
| 5 | laboratory, the button that says not to press it | 6, 10, 13 |
| 6 | laboratory, the tank | 5, 7 |
| 7 | laboratory, the lift | 6, 11, 4 by the lift |
| 8 | dining room | 0 |
| 9, 12 | bedrooms | 11 |
| 10 | deep freeze | 5 |
| 11 | corridor | 0, 7, 9, 12 |

### Where one can walk

A step is tried, then the room says where it leads: allowed, not allowed, or another room and place. `R` is x plus the width. Feet at 127 or below are never allowed. The rules of each room are in `src/rules/walk.c`, one function for each room, with these numbers. They come from the routines that the table at 0x8FCF points to.

Special places set flags: the lift door in 4 and 7, the ray in 5 and 7, the button in 5, the curtain in 3 and the machine behind it, the ice in 10.

**Ladders** are in 5 (x 0xA0, 0xE0), 6 (0x48, 0x98), 7 (0x10, 0x50) and 10 (0x48, 0x78, 0xA8). The top is feet at 0x2F, 0x37, 0x2F and 0x47. A person at feet 0x61 and below is on the floor. Between 0x59 and 0x61 he must be all in front of the ladder or all beside it. Above 0x59 he must stay on it. Without clothes nobody climbs.

**Ice.** The floor of 10 is slippery: the last direction goes on when no direction is pressed. On the ladders and on the two patches in the floor the player has grip.

## Doors and keys

At 0xB92B each room has a count and a pointer. An entry has 7 bytes: flags (bit 0 closed or there, bit 3 mirrored), column, row, width and height in cells, and a picture. The last entry of a room is its key. All are set at the start.

A door is two entries, one in each room. When the player walks against a closed door with the key, both open and the key is gone. Any key opens any door. One key at a time.

Pairs: 0 first and 11 third, 0 second and 8 first, 1 first and 13 first, 9 first and 11 second, 11 first and 12 first.

## Everybody

Eight bytes each at 0xA0BB: room, x, y, routine, workspace.

| Number | Who | Width in cells | Pictures |
|---|---|---|---|
| 0 | Frank | 2 | front 0xE140, back 0xE2C0, side 0xE440, three each |
| 1 | Riff-Raff | 4 | 0xF0D8, four |
| 2 | Magenta | 2 | 0xE608, four |
| 3 | Rocky | 3 | 0xEDD8, four |
| 4 | Eddie on the motorbike | 5 | 0xE000, and its lowest 8 rows again at 0xE5E0 |
| 5 | the partner | 2 | as the player |
| 6 | the player | 2 | side 0xE9D8 (four), back 0xF4D8, front 0xF658 (three each), undressed 0xBCD0 |
| 7 | Columbia | 2 | Magenta with the upper 8 rows from 0xE808 |

Janet's pictures are at 0xEBD8, 0xF958, 0xF7D8 and 0xBE50. The choice of Janet exchanges the two. Every picture has 32 rows of pixels, then the AND mask, except the 8 rows of Eddie and Columbia's head.

At the start 0 to 7 get different rooms from 1, 2, 4, 5, 7, 8, 9, 11 and 12, at x and y 0x5C. Then Rocky goes to 6, Eddie to 10, the partner to 3 at 0x80, 0x28, and the player to 0 at 0x80, 0x28.

**The walk of 0, 1, 2, 3 and 7.** A count and four direction bits. At count 0: count = 5 + (random and 31), direction = high half of a random number, where right with left leaves only the others, and then down with up too. Direction 0 stands for 255 passes. A step is 2 pixels. When nothing changed, the count becomes 0. Columbia has a count of her own, but walks in Magenta's direction, except in the pass when her count starts again. When she speaks, Magenta turns.

**Rocky** stays in the tank until the player has been 16 passes in room 6. Then a light comes down in 8 steps and he moves.

**Eddie** moves when the freezer's gauge is at 0x5F or more. He takes a side from the register R of the CPU and a random room of 0 to 15 (12 to 15 try again in the next pass, 0, 4, 8, 9 and 10 are nowhere, 11 needs the open door between 0 and 11), and a height, then rides 4 pixels a pass to the other side.

| Room | y | x |
|---|---|---|
| 1, 2 | 0x55 | 0x0A to 0xCA |
| 3 | 0x3F to 0x5D | 0x0A to 0xCA |
| 5 | 0x49 to 0x53 | 0x19 to 0xCA |
| 6 | 0x4B to 0x55 | 0x0A to 0xCA |
| 7 | 0x49 to 0x53 | 0x0A to 0xC2 |
| 11 | 0x49 to 0x53 | 0x19 to 0xC2 |

**Meetings.** For each two in one room: `level` when the second's y is from 2 above to 1 below the first's, and `touch` when they also overlap in x. A touch puts both back to their last place. When the player is in it, the other speaks and turns round. When two are level and do not touch, the one that is not the player acts, or the higher number when the player is not there:

- 0, 2 and 7 chase the player when he has clothes: straight left or right until something stops them or they leave the room. When they reach him, they take the clothes and go to a random room of 1, 2, 4, 7, 8, 9, 11 and 12 that is not this one. The clothes lie there at 0x58, 0x78.
- 1 fires when he looks to the player's side. The ray grows by 8 pixels a pass, 10 times, and he stands. It kills.

**Who says what** (11 characters a line): Frank one of three, not the first one in 5 to 7. Riff-Raff the next of three. Magenta one of two. Rocky one. Columbia one. Eddie one of three, and each fourth time he kills. Frank kills in the bedrooms 9 and 12 after he has spoken.

## The aim

15 pieces of the machine are 16x8 pictures at 0xFDA8, and the 16th is the clothes. Each piece lies at one of four places (0xB8BB, 8 bytes a room) of a room of 0 to 13 without 3, no two at one place. Fire picks up the piece that the player touches. He can have one. The panel has the picture of all 15 in 3 columns, and the slot flashes while he has the piece.

In room 3 the curtain rises, one row in 8 passes, when somebody walks against it. Behind it is a picture of 18x6 cells that starts at 0x5B00, with the partner in it. Walking against the frame puts the piece in: piece n at column 2 x (n mod 3), row n / 3. Leaving the room lets the curtain down.

With 15 pieces in place, the curtain up, the player in room 3 and dressed, he has escaped.

## Dangers and clocks

- **Time** starts at 99 and falls by 1 every 480 interrupts, 50 a second. At 0 the end comes.
- **The gauge** starts at 0x30 and rises by 1 every 145 interrupts, to 0x78. It is a bar in pixels, at line 148. In room 10 a lamp over one of three ladders flashes when the gauge is at 0x5F or more. Fire at the top of that ladder puts it out and another one lights. After 1 lamp the first time, 2 the second time and so on, the gauge falls to 0x30 and Eddie is back in the freezer.
- **The ray** in 5 and 7 comes down from the ball at column 25 or 7. Fire at the top of a ladder there stops it for 50 passes. It kills.
- **The lift** goes between 4 and 7. Its place is 0 (in 7) to 0x68 (in 4), 1 a pass. At each end it waits 50 passes, with the doors open from the 4th to the 47th. The player gets in at the door. The start is 0x50. The view changes at 0x44 on the way down and at 0x28 on the way up.
- **The button** in 5: the first press changes the sign, the second drops the player in room 13.
- **The pool**, 13: the player floats. Four things move in straight lines and turn at the sides: x 0x0D to 0xDA, y 0x0D to 0x61. The first is a syringe, the second a disc, and the last two are mushrooms. Next to one, the player's direction gets a random number added. A key opens the door to 1.

Four deaths, each with its line of 32 characters at 0xAB4E: the ray, Riff-Raff, Frank, Eddie. After the line and a key come the credits, then the gate.

## The order of a pass

Background, candle of room 8, death by the ray, lift, player (or pool), tank, button, Eddie and lamps, ray switch, room change, fire (pieces, then keys), Rocky, Magenta, Riff-Raff, Columbia, Frank, curtain, meetings, drawing by y, speech, lift's end, time, end, pause (P).

A pass is as long as its work. With the player alone it is 3.2 to 3.4 frames of 50 Hz, 3.8 in room 0, 4.4 in 6 and 5.8 in 13. Each other person in the room adds to it: Frank 0.4, Magenta 0.5, Columbia 0.7, Rocky 0.8, Riff-Raff 0.9, Eddie 1.1. A change to another room takes 24 to 35 frames, and 46 to room 12. `src/rules/tables.c` has the numbers. A line of speech holds the game for 24 frames and its sound for 31.

**Random number:** seed x 43 in 16 bits, the high byte is the number. The seed starts at 3. A direction key adds 256.

## Controls

A up, S down, N left, M right, SPACE fire. Kempston. Protek (5, 6, 7, 8 and 0). Sinclair (6, 7, 8, 9 and 0). Own keys. CAPS SHIFT with 5, 6, 7, 8, and SPACE. The table is at 0x9617: port and bit for fire, up, down, left, right.

## Before and after

1. The gate, bank 3 at 0xC000, with lightning, until a key.
2. The title, bank 1 at 0xC000, with four dancers and the text at 0xE0C3 one part at a time. The figures are at 0xDB00, 24x31, and the lists at 0xDF41 and 0xE272 have a figure and a place for each step. 0xDFD8 has the times in the tune, 0xE02A says which of them are steps. ENTER starts, 1 repeats.
3. The two walk to each other, 100 steps, then B or J.
4. The menu: 1 to 6 with up and down, ENTER. Texts at 0x967A, each with row, colour and the end at the first byte below 0x20.
5. The keys screen of bank 1 at 0xE300.
6. The end, bank 3 at 0xF800: the house rises out of the gate picture over flames (five pictures of 48x32 at 0xF000, each 0xC0 bytes).
7. The credits at 0xFBE9: a length and a text, or bit 7 and a number of empty lines. 0x2A ends them.

## Music and sounds

The tune is for three voices. State at 0xEEEA, 20 bytes, start values at 0xE23D for the title and 0xE251 for the game. A row lasts 9 interrupts. In a voice: 0x00 to 0x7F a note (high part of the period at 0xEC4F, low part at 0xECCF), 0x80 silence, other even 0x8n too, odd 0x8n hold, 0xDn envelope n, 0xEn end of part n: when n is the number of the running part, the voice goes to the next address of the table at 0xEEFE and the number rises, from 8 to 0.

Volume, with t counted in interrupts from 1: envelopes 0, 2 and 3 are 15 - t / 8, 1 and 4 are 15 - t / 4, 5 is 15 - t / 2 for the first 3 and then 12.

The other sounds are the beeper, and the game stands while one plays: a buzz at 0xB08B with a length (piece 5, key 10, put in 3, button 40), the voice at 0xADD7, the tick of the time, the fall of the gauge.

## Not used

- The bytes in no item are zeros, except 344 at 33169 in the tape (0xFEA8 in bank 0), after the pieces. No code leads to them.
- The undressed pictures at 0xBD50 and 0xBED0 are never shown. The original takes the picture number from the wrong bits.
- Bank 1 has copies of the loading screen, which the title uses, and of the fire, which nothing uses.
- The wall of the lift's shaft in rooms 4 and 7 is a part at offset 0x1B00, which is not a picture but the code at 0x82C8. It looks like noise.
