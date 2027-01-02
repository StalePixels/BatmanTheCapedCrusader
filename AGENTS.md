# BatmanTheCapedCrusader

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
- `make` builds `build/debug/BatmanTheCapedCrusader.nex`. `make release` builds `build/release/BatmanTheCapedCrusader.nex`,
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
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

It is a new engine that plays the two parts on the player's disk. `docs/map.md` says what
is on that disk and how the original plays. Read it first.

| Path | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start, the time, the sound, the keys, and what the rules ask of the view |
| `src/tune.c` | main memory | the tune of the title |
| `src/rules/` | bank 22. `state.c` in main memory | the rules of both parts |
| `src/view/` | bank 23 | rooms, sprites, texts, screens |
| `src/load/` | bank 12 | the unpacking of a part, its pictures, and the menus |
| `src/game.h` | | the pages, and what the banks call |
| `tools/map/` | | the map of the disk |
| `tools/art/` | | the programs that paint |
| `test/` | | the tests: `test/README.md` |

**Pages.** 18 to 23 and 32 to 37 are the two Layer 2 pictures. 48 to 53 are the part's
memory from 0x4000 on, unpacked. 54 to 60 are finished pictures that both parts have, 61 to
68 those of the part that is played, 69 the palettes, 70 the letters of the ROM. All of
this is in 1 MB. The disk's own menu uses page 11 for a moment.

**The rules change the state and never the picture. The view reads the state and never
changes it.** `src/rules/rules.h` names all of the state. It compiles on a computer too, and
`test/rules` needs that: no Next header, no picture and no time in `src/rules/`.

**The tables of the original** are in MMU0 while the rules and the view run, and `AT(a)` is
the byte that the original has at address `a`. Some are changed there, as in the original.
`orig_get` and `orig_put` reach any other byte of the part: they change MMU1. A file call
needs `rom_in()` first, and `tables_in()` after it.

**Calls between banks** go through main memory: `VIEW(f)`, `RULES(f)` and `LOAD(f)`. The
linker does not find a direct call to another bank. `test/compiler/audit.sh` does.

**Faults of the original are kept**, with a comment at each. `test/rules` compares all of
the state with the original after each pass, so a change of a rule shows at once.

**Time.** A pass is 3 frames at 50 Hz, 18 units. A frame is 6 units, or 5 at 60 Hz.
`pass_shown` shows everything between its last place and its new one on each frame.

**A room** is drawn once, on the hidden picture, from tiles of 64 bytes. A tile index from 1
to 7 is a fill: `fills_row` gives it a shade by its row, for a sky or a wall. `v_ghost` turns
an old panel into the 8 shades of the page, by a table that `inks_level` makes from the
level's palette. So the palette can change with the next panel.

**Sprites.** Each thing has its own patterns, in `forms` of `moves.c`. The tiles of a
picture are one after the other in RAM, 256 bytes each, so a picture goes to the pattern
memory as it is, and only when it changes. The picture of a figure has the last 3 bits of x
in it, as in the original. So it stands at a multiple of 8.

**Sound.** `sound_step` gives the next byte of a sound to a queue, and the interrupt gives it
to the AY: `tone` has the pitch. A queue that is full holds the rules back. That is the
clock of all that is not a pass: `view_waits` starts it.

**Colours.** `tools/art/colours.py` has all of them. Indexes 16 to 71 are the same in every
palette. 8 to 15 are the page. From 72 on, Layer 2 has the materials of the level, and the
sprites have Batman and the foes.

**The pictures' masks.** The disk's data is packed, so `gfx/pictures.json` cannot describe
it, and only the loading screen is there. `data/art.bin` has the masks of all other
pictures, 8K pages in the order of `tools/art/build.py`. The build puts it in the NEX after
the program. `load_part` unpacks the part, makes a byte from each bit of the original's
pictures as `src/load/arts.c` says, and XORs the masks over them.

**After a change to the art:** run `tools/art/build.py`. It writes `data/art.bin`,
`src/load/arts.c` and `src/view/frames.c`. `scenery.py`, `figures.py` and `build.py --sheets`
make sheets in `build/art/`. For the loading screen run `tools/art/loading.py`, then
`tools/masks.py palette loading art/loading/screen.png` and `tools/masks.py make loading`.

**After a change to `tools/map/items.py` or `dis.py`:** run `items.py`, then `check.py`.

**The compiler.** `--opt-code-size` is not in the build: the comment in the `Makefile` says
why. zsdcc also loses a pointer in HL when it compares `*p` with a global variable and the
pointer is used after that: read the bytes into variables first. After a change to the C, run
`test/compiler/scan.sh`, which lists such places, and `test/next/replay.sh`, which compares the
compiled rules with the same rules on a computer.

**For the tests** `main.c` has a few variables: `passes_made`, `pictures_made`, `playing`, and
`test_go` with a level, a cell and an x, which starts the next pass in another room.
