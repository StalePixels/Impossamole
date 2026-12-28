# Impossamole

An enhancer of Impossamole (Gremlin Graphics and Core Design, 1990) for the ZX Spectrum Next, made with [SPO/OGE](https://github.com/StalePixels/SPOOGE). It is a new engine that plays the original's own file: the maps, the pictures, the rules' tables, the texts and the sounds are read from your copy of the tape.

<img src="docs/screenshots/dragon.png" width="256" height="192" alt="Monty Mole in his cape looks up at a green dragon in the sky of the Orient"> <img src="docs/screenshots/cabin.png" width="256" height="192" alt="Monty in the snow beside a log cabin in Iceland"> <img src="docs/screenshots/jungle.png" width="256" height="192" alt="Monty on the steps of the Amazon at dusk, with a monkey under a stone beam">

## Get the game

The game is on SPUN, the Next's package manager: [Impossamole Enhancer](https://spun.nextbestnetwork.com/catalogue/0xox5n). On a Next with SPUN:

```
.spun get 0xox5n
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/0xox5n/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/impossamole](https://www.stalepixels.com/dev/spooge/impossamole/).

## What is new

- every picture and every place in many colours, with skies of their own
- the figures are hardware sprites, and they and the map move in every frame
- Monty walks behind the grass, the trees and the pillars
- the loading screen in colour

The game itself is the same: the same levels, enemies, times, scores and controls.

## What you need

- A ZX Spectrum Next, or an emulator that starts NextZXOS. 1 MB is enough.
- `IMPOSSAM.TAP`, 152632 bytes. The program looks for it in its own folder. If it is not there and the Next is on WiFi, it downloads it.

Open `Impossamole.nex` in the NextZXOS Browser.

## Controls

On the title, `1` to `4` choose the controls and `0` starts.

| | Keyboard | Cursor keys | Joystick |
|---|---|---|---|
| left, right | `Z` `X` | `5` `8` | Kempston, or Interface 2 |
| jump, climb | `O` | `7` | up |
| down | `K` | `6` | down |
| kick, use the weapon, buy | `0` | `0` | fire |

`SPACE` is the smart bomb, one in each level. `ENTER` is the pause. `Q` ends the game.

Down at the shop goes in. Four levels can be played in any order, and then the fifth.

## Build

You need Docker, git and Python 3.9 or later.

```
git submodule update --init
make release
```

The program is `build/release/Impossamole.nex`. The build does not need the tape. The tools that paint and test read it in `original/`, which git ignores.

## The original

The original game belongs to its owners. Nothing of it is in this repository or in the program: you bring your own copy of the tape.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
