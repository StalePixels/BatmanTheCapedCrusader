# The original: what is where, and how it plays

The original is one disk image for the Spectrum +3, `Batman The Caped Crusader.dsk`. `tools/map/items.py` writes `tools/map/map.json`, which has an item for every byte of the disk and for the memory of both parts. `tools/map/check.py` checks it, decodes the figures to `build/map/`, and lists the bytes of memory that are in no item. Those are small gaps and leftovers that no code uses.

Addresses are in hexadecimal. Where part 2 has another address, it comes after a stroke: `9015 / 9013`.

## The disk

There are 23 tracks with data. Track 0 has 9 sectors of 512 bytes, the others have 5 of 1024. Each track has a header of 256 bytes in the file.

| Track, sector | What |
|---|---|
| 0, 1 | the boot sector |
| 0, 2 | a weak sector. The protection reads it twice and wants a difference |
| 0, 3 to 8 | Speedlock. It decodes itself with the R register |
| 0, 9 | the catalogue, 4 bytes for a file: number, track, first sector, sectors |

| File | Track, sector | Sectors | What |
|---|---|---|---|
| 4 | 3, 1 | 7 | a screen: press 1 or 2 |
| 1 | 17, 2 | 8 | the loading screen |
| 3, 6 | 10, 5 and 20, 2 | 32 and 7 | part 1, "A Bird in the Hand" |
| 2, 5 | 4, 3 and 18, 5 | 32 and 7 | part 2, "A Fete Worse than Death!" |

A file goes on from sector 5 of a track to sector 1 of the next. Its data is plain.

### From the disk to memory

The loader puts the two files of a part at 5DC0, one after the other, moves them up by 034A, locks the machine to 48K and jumps to 610A.

610A unpacks. The word at 6112 is the length `n` of the packed bytes, which start at 6153. It reads from the end, 6153 + n, downwards: the high and the low byte of the last address to write, the second mark, the first mark. Then the first mark and the second mark together stand for a run: the value and the count come after them, and a count of 0 is 256. Any other byte is itself. The marks are 85 and 80 in both parts. It works over its own input.

Then 9E80 bytes from 6180 go down to 5B00, and 8000 runs. `tools/map/orig.py` does all of this.

At 8000 the program copies E600 to FF08 (A0 bytes), makes a table of mirrored bytes at E700, and fills FE00 for interrupts of mode 2.

## The two parts

They are one program with other data. 94 of 100 instructions are the same, at other places. `src/rules/room.c` has the tables that move. What differs is in the text below.

## Memory of a part

| Address | What |
|---|---|
| 5B00 to 7FFF | the tiles, their attributes and the blocks of the levels, and the rooms |
| 8003 | loops for a wave, for each note of the tune |
| 8098, 80A4, 80AE | keys: half row and mask. Own keys (up, down, left, right, fire), cursor, Sinclair |
| 854B / 8553 | the tune |
| 8B08 | the logo, 152 x 40 |
| 8E00 | variables, then tables of handlers |
| 8F00 | the poses |
| 9000 | variables of the game |
| 9100, 912A | the pointer's screen: places, then addresses of the pictures |
| 915E | records of the levels. 9300 has the low byte of the address of each |
| 91C4 / 965A | the sounds |
| 9300 | the maps |
| 9400, 94D2 | small letters: 5 rows, a clear bit is ink; their widths. The first is code 31 |
| 9500 | the handlers of the things |
| 959E / 955E | their names, bit 7 at the end of each |
| 961E / 95DC | where they are at the start |
| 96BE to 9B67 / 96A9 to 9B0D | records of the rooms |
| BC00 to DDFF | Batman, the same in both parts |
| DEF2 | the 24 things, 16 x 8, with 2 attributes each |
| E0A2 | 11 pictures of 16 x 16 with 4 attributes each |
| E246 | the way to another screen: 6 steps |
| E840 | the small foes |
| EA80 to F97F | the large foes |

## Rooms

A level is a map of cells. A row has 8 cells, or 16 in level 1, and is a ring. A cell is a room number, 80 for nothing, or 40 + n for link n.

| Exit | Way |
|---|---|
| 0, 1 | left, right: one column |
| 2, 3 | down, up on a rope: the second byte of the level's record, more or less |
| 4, 5 | through the door at the back, through the one at the front: one row less or more |
| 6, 7 | the same when bit 6 of the room is set: as exits 3 and 2 |

When the cell behind an exit is nothing, the way goes on in the same direction to the next one.

**A level's record** has minus the width of a row, the cells from a row to the next, the handlers of special blocks (6, in part 2 8), then the addresses of attributes, tiles, blocks, map and rooms.

**A room's record** ends with FF FF:

| Byte | |
|---|---|
| 0 | exits. 01 right, 02 left, 04 down, 08 up, 10 a door at the back, 20 one at the front, 40 doors go by exits 6 and 7, 80 it is dark |
| 1 | only with 20: x of the front door |
| next | place of the panel: x = high digit x 8 + 8, y = (low digit + 1) x 8 |
| next 2 | a delay, 11 bits. Bits 5 and 6 of the second byte: how far the floor is above the lower edge. Bit 7: no foes |
| next 2 | the address of the blocks |
| next | the caption: its width in cells, then its letters |

The blocks start with a byte: bits 2 to 4 are the width, bits 0 and 1 the height less 1, in blocks of 32 x 32 pixels. A block has 4 x 4 tiles.

**Special blocks.** Blocks 0 and 1 are doors at the back. From 2 on, each level has its own list: a television, a stair that goes up to the left or to the right, a pole, a step that stops a walk, a bomb, a flask. `blocks` in `src/rules/room.c` has them. In part 2 a bomb that is out shows as block 1C.

A room without exit 01 or 02 has a wall at that side.

**Old rooms stay on the page.** When Batman leaves, the panel becomes grey stripes in the page's colour, and the next panel is drawn over it. A link, a new thing and the pointer's screen clear the page.

## Figures

A picture of a figure has an AND byte and then a byte of pixels for each 8 pixels, and every second row goes from right to left. Large figures are 32 x 48, on a rope 24 x 48.

A pose has 6 bytes: x and y to add, the picture's address, rows / 2 with bit 6 for 24 wide and bit 7 for mirrored, and a table of 8 offsets. `(x >> 2) & 7` chooses the offset, for a mirrored one with x inverted. So the picture has the last 3 bits of x in it, and stands at a multiple of 8.

| Pose | |
|---|---|
| 0, 1 | Batman walks left, right |
| 2 to 9 | he stands and looks to one of 8 sides, from the back clockwise |
| 0A to 0D, 0E to 11 | blows to the left, to the right |
| 12, 13 | he flies with a kick |
| 14 to 16, 17 to 19 | he ducks and kicks low |
| 1A, 1B | on a rope. The picture is one of 4, by `(y >> 3) & 3` |
| 1C, 1D | the batarang, the pointer |
| 1E, 1F | he is hurt |
| 20 to 23 | the Penguin, the Joker. 2 and 3 are the blow |
| 24 to 27 | their men |

In a duel of things in one place, the order is: Batman, the first foe, the second, the front door, the batarang, the small ones, the things that lie here, the shots. The last is on top.

## Time

A pass of the rules is 3 frames of 50 Hz in every room. The sound routine plays until the next interrupt, and a pass calls it twice.

**Random numbers** are 24 bits, `r0 r1 r2`. A step shifts them to the left, and the new bit is bit 3 of r0 XOR bit 0 of r1. There is a step in each pass and one for each foe. A noise also takes steps, as many as fit in the time to the interrupt.

## Batman

The keys are one byte: 10 fire, 08 up, 04 down, 02 left, 01 right. `st` (8E3F / 8E3B) says what he does:

| st | |
|---|---|
| 0 | he stands, and the keys count |
| 1, 2 | half a stride: 4 pixels, twice. At the column of a stair he goes over to it when the room has a pole |
| 3 | a blow or a kick: a list of poses, bit 7 at the last |
| 4 | he climbs, 8 pixels in every second pass |
| 5 | he is hurt, for 6 passes. One of the four forces loses 1 in each |
| 6 | he comes down in the first room. The speed grows by 1 in every second pass, to y = 50 |
| 7, 8 | he turns and steps on a pole |
| 9 | he jumps: 8 passes, 2 pixels each |

When he stands: left and right turn him, one of 8 sides in a pass, and then walk. Up turns his back, and then a door, a rope or a stair counts. Down turns his face, and then the front door counts. Down with a side ducks, up with a side jumps. Fire with a side strikes, or throws the batarang when he has taken it in his hand. Fire, down and a side kicks. Fire and down takes the thing at his feet; with nothing there and his face to the front, the pointer's screen comes.

x runs from F8 to the width of the room less 10 where there is an exit, and from 0 to the width less 18 where there is none.

**A fault:** in a room with an exit to the left, a step does not stop a walk to the left.

**He is hit** by a blow of a foe, a shot when he does not duck, and a small foe. On a rope and in a jump, a small foe does nothing.

**The four forces** start at 40. Every 256 passes, one of them at random loses 1. When all are 0 the game is over. In part 2, the air of level 2 takes 1 in every pass without the mask.

## Foes

Two large ones at most. `kind`: 0 has a gun, 1 shoots, 2 fights, 3 strikes, 4 runs to a door, 5 spins, 6 flies, FF nobody. A blow of Batman makes it 5 or 6 for 8 passes. After that it gets up, or runs out by a door.

When he comes in to a room, 0 to 3 more foes wait, by a random number. One comes in when 6, then 12 passes are over, each time with a chance of 1 in 4.

**The hunter** (93F2 / 8FFD: level, cell, exits) is the Penguin, or the Joker. It goes to another room of its level every 16 passes, when a random one of its exits is open, but never to the room where Batman is. When Batman comes to its room, it is there. The Penguin never leaves a room.

In level 3 of part 2 every fourth foe is the Joker. In cell 1 of level 1 the clown comes at once each time. When all bombs are out and he is hit 12 times there, thing 1 falls.

**Small foes** (levels 2 and 3): penguins in part 1, mice and tanks in part 2. They come from behind him. A blow throws them back.

**Shots:** 4 at most, 8 pixels a pass.

## Things

Fire and down takes one, when one of the 10 pockets is free. The pointer's screen has: the page's colour, all in one colour, use, drop, end, sound, and back to the game. The first use of a thing gives its percent.

| Part 1 | What it does | Part 2 | What it does |
|---|---|---|---|
| 0 | opens the door at level 1 cell 23 | 0 | opens the shelf at level 3 cells 4 and 0C |
| 1 | hangs a rope at level 3 cells 25 and 5 | 1 | at level 1 cell 1: the end, it is won |
| 2 | at level 3 cell 5: a stair, and thing 0 falls | 2 | against the light of level 3 |
| 3 | light in dark rooms | 3 | the same |
| 4 | the lift at level 3 cells 29 and 9, at x = 60 | 4 | cuts a bomb |
| 5 | the door at level 2 cell 15 | 5 | against the air of level 2 |
| 6 | a caption at level 0 cell 0B | 6 | light at level 0 cell 3 |
| 7 | at level 2 cell 27: the end, it is won | 7 | from now on he can eat |
| 8 | the door at level 1 cell 0C | 8, 12 | take up to 20 of his forces |
| 9 | the tape for the television of level 2 | 9 | nothing |
| 10 | the batarang in his hand | 10 | the same |
| 11 | plays | 11 | plays |
| 12, 13 | take up to 20 of his forces | 13 | stops the front door of the tower |
| 14 | a caption at level 0 cell 11 | 14 | a photo |
| 15 | food, and he is twice as fast for 512 passes | 15 | food, and he is half as fast |
| 16 | small foes turn away | 16 | at a flask: thing 0 falls |
| 17 | Batman is a negative for 512 passes, and foes do not see him | 17 | Robin calls from far |
| 18 to 23 | food | 18 to 23 | food, after thing 7 |

Food gives each force 4 + n and a random number to 15, n from 0 to 3, up to 40.

## Sound

**Sounds** are bytes, one for the time to each interrupt, FF at the end. A byte is the loops of 27 T-states for half a wave. An odd byte is noise: one half of the wave is random. A sound starts when none with a higher number plays.

**The tune** has three lists of addresses at 854B, 8587 and 85BD / 8553, 858F and 85C5. A 0 and an address say where the list goes on. A part has pairs, a note and its interrupts. 80 ends the part, 81 is a rest, 82 changes how the pulse gets wider. A wave is as many loops of 180 T-states as the table at 8003 says for the note. The third list has drums: 81 low, 82 a click, 83 high, 84 a rest.

## Texts

A print routine takes the text after its call. FF ends it. Codes below 20:

| Code | Bytes | |
|---|---|---|
| 00 | 2 | x and y in cells |
| 01 | 1 | the way to the next letter |
| 02 | 1 | how a letter is drawn |
| 03, 10 | 1, 0 | the left side for new lines, and here |
| 04 | 2 | a letter many times |
| 05 | 1 | attribute |
| 06 | 2 | the font |
| 07 | 0 | all as at the start |
| 0A, 0B, 15 | 1 | fill the pixels, the attributes, the attributes of the panel |
| 0D, 14 | 0 | one line down, two lines |
| 0E, 0F | 1, 0 | many times from here, to here |
| 11, 12 | 1 | x, y |
| 13 | 5 each | boxes: two corners and an attribute, bit 7 at the end |

The letters are those of the Spectrum's ROM, twice as thick.
