# Tests

`ORIGINAL` is the path of `IMPOSSAM.TAP` for all of them.

## On this computer

They need a C compiler and a Python with SkoolKit, which runs the original's own code.

| | |
|---|---|
| `rules/many.py SEEDS PASSES` | the rules beside the original: the same controls and random numbers, and after each pass the same state. With `ways [LEVEL]` after it, each run starts with one of the ways out of a level, with every weapon in turn, so that all places come up |
| `rules/rules.py LEVEL SEED PASSES [WAY]` | one such run |
| `sound/sound.py` | the registers of the AY after each step, for the tune and every effect |
| `../tools/map/check.py` | decodes the whole tape through the map |

A shot of the power gun can differ from the original's when its search goes wrong there and reads what earlier things left in memory (`docs/map.md`, faults).

## On the Next

The program starts from NextZXOS in Pinesy, on a copy of the SD card. A plan is a Lua file that presses keys and reads variables by their names in the link map.

`next/next.py PLAN[:LEVEL] ...` runs plans. It needs `PINESY_HARNESS`, the folder of pinesy-harness, and `PINESY_HARNESS_IMAGES`, a folder for the copies of the card. `MOLE_BUILD` is `release` or `debug`.

| Plan | |
|---|---|
| `boot` | the start-up and the loading screen |
| `download` | no tape on the card: the program gets it from the server. It uses the network and runs at real speed |
| `flow` | the whole way: title, choice, pause, smart bomb, shop, end of a game, all levels, ending |
| `time:LEVEL` | new pictures in each frame, and the speed of the rules |
| `same:LEVEL`, then `next/same.py LEVEL ...` | the rules in the program against the same rules on this computer |
| `ground:LEVEL`, then `next/ground.py LEVEL ...` | Layer 2 after scrolls, pixel by pixel |
| `sprites:LEVEL`, then `next/sprites.py LEVEL ...` | the pixels that went to the sprites against the pictures of `tools/art`. Run it on the release: the state alone does not show a wrong picture |
| `boss:LEVEL` | the last monster comes, and he beats it with the laser. It writes pictures: look at them |
| `sound`, then `next/sound.py` | the title tune at the AY |
| `look:LEVEL` | pictures |

`MOLE_60=1` gives `time` a display of 60 Hz.
