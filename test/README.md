# Tests

The disk image must be in `original/`. Output goes to `build/test/`.

- `rules/run.sh [SEEDS] [PASSES]` runs the original and `src/rules` side by side on this computer, for both parts, with keys by chance. After each pass all of the state and the tables that the game changes must be the same. Now and then both go to another room, with things in it or in a pocket, and use one where it does something. It needs a C compiler. `rules/run.sh lines` also lists the lines of the rules that no run reaches, and needs clang.
  The time of a noise gives random numbers in the original. The comparison takes those from it.
- `next/stage.sh NAME "STEPS" SECONDS TIME ...` plays a scene in the emulator and saves a picture at each TIME to `build/test/NAME.png`. `next/stage.lua` lists the steps. This one goes to the town and walks to the right:

  ```
  test/next/stage.sh town "go 1;22 room 1 0x04;23 down P" 27 24 25 26
  ```

  With the step `log`, each frame has a line, and `next/late.py` counts the frames that had no new picture.
- `next/replay.sh PART SEED SECONDS` plays the program in the emulator with keys by chance, does each pass again on this computer with the same rules, and compares the two. It finds a fault of the compiler or of the banks. `next/names.h` lists the state that it compares. It needs a C compiler.
- `boot/download.scn` is a scenario of the harness: the start without the disk on the card, which downloads it. It needs `BATMAN_GAME`, the full path of this project, the network, and the speed of a real Next.
- `next/tune.py PART FILE` compares the tune of the title with the original's lists. FILE is the log of a run of `stage.sh` with `BATMAN_PROBE=sound`, which stays at the title:

  ```
  BATMAN_PROBE=sound test/next/stage.sh tune "12.2 tap A;13.2 tap 1;19 tap A" 32 30
  python3 test/next/tune.py 1 build/test/tune.txt
  ```
- `original.py` looks for bytes of the original in the program and in each file for git.
- `compiler/scan.sh [release]` looks for a known fault of zsdcc in the compiled code of the game.
- `compiler/audit.sh` lists names that are used in another bank without a call through main memory. It needs a build.

`python3 tools/map/check.py` checks the map of the disk.

The tests in the emulator take these from the shell:

| Variable | |
|---|---|
| `BATMAN_HARNESS` | the folder of pinesy-harness |
| `BATMAN_BUILD` | the build to test: `release` (the default) or `debug` |
| `BATMAN_PROBE` | `sound`: each change of the AY is in the log too |
| `BATMAN_TIMEOUT` | the longest time of a run on this computer, in seconds |

`PINESY_HARNESS_IMAGES` and `PINESY_HARNESS_RUNS` say where the harness puts its card images and results.
