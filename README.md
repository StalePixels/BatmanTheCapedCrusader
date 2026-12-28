# Batman The Caped Crusader Enhancer

The Spectrum game Batman The Caped Crusader, by Special FX for Ocean, on the ZX Spectrum Next, in 256 colours, with hardware sprites and a new picture on every frame. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/cave.png" width="256" height="192" alt="Batman in the cave, over the faint panel of the room before"> <img src="docs/screenshots/town.png" width="256" height="192" alt="A fight in the town at night"> <img src="docs/screenshots/fair.png" width="256" height="192" alt="Batman and two clowns at the fair">

The game reads the rooms, the shapes of the pictures, the texts, the tune and the sounds from the original disk, `Batman The Caped Crusader.dsk`. It downloads the file when it is not on the card and the Next has WiFi. Without WiFi, put the file beside the program.

Both parts of the disk are here, "A Bird in the Hand" and "A Fete Worse than Death!", with the same rooms, foes, things and puzzles, at the original's speed.

## Get the game

The game is on SPUN, the Next's package manager: [Batman Caped Crusader Enhancer](https://spun.nextbestnetwork.com/catalogue/0wyorx). On a Next with SPUN:

```
.spun get 0wyorx
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/0wyorx/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/batman_the_caped_crusader](https://www.stalepixels.com/dev/spooge/batman_the_caped_crusader/).

## Play

Open `BatmanTheCapedCrusader.nex` in the NextZXOS Browser. Press 1 or 2 for a part, then choose the keys or a joystick. The game needs no more than 1 MB.

The keys at the start are Q up, A down, O left, P right and M fire. Choice 5 changes them.

| | |
|---|---|
| Left, right | turn, then walk |
| Up | turn your back, then go through a door, or up a rope or a stair |
| Down | turn to the front, then go through a door at the front |
| Down and a side | duck |
| Up and a side | jump |
| Fire and a side | strike, or throw the batarang |
| Fire, down and a side | kick |
| Fire and down | take the thing at your feet. With nothing there, see what you have |

On the screen with your things, move the batarang and press fire. The pictures in the middle go back to the game, switch the sound, end the game, drop a thing, use a thing, make all one colour, and change the colour of the page. Choose a thing first, then use it or drop it.

The four bars are your forces. Food fills them. The game is over when all four are empty.

## Build

You need Docker, git, make and Python 3.9 or later.

```
git submodule update --init
make release
```

This gives `build/release/BatmanTheCapedCrusader.nex`. The build does not need the disk image. The tools for the pictures do: they read it in `original/`, and they need the Python library Pillow.

## How it is made

- [docs/map.md](docs/map.md): what is in the original, and how the game plays.
- [AGENTS.md](AGENTS.md): how this program works, for a change.
- [test/README.md](test/README.md): the tests.

Nothing of the original is in this repository or in the program.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
