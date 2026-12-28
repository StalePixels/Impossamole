# The original: IMPOSSAM.TAP

A map of the tape and of how the game behaves. Addresses are those of the running game. `tools/map/map.json` lists every item with its place in the file, and `tools/map/check.py` decodes them all.

## The tape

| Place in the file | At | What |
|---|---|---|
| 0, 21 | | header and BASIC loader |
| 126 | | header of the picture |
| `150:6912` | 0x4000 | the loading screen |
| 7063 | | header of the code |
| `7087:40704` | 0x5E00 | the program. It starts at 0xCC25 |
| 47795 and every 20968 after it | | one byte, the number of the level that follows |
| `47800:20959` | 0x6C00 | level 0, Klondike |
| `68768:20959` | 0x6C00 | level 1, Orient |
| `89736:20959` | 0x6C00 | level 2, Amazon |
| `110704:20959` | 0x6C00 | level 3, Iceland |
| `131672:20959` | 0x6C00 | level 4, Bermuda |

A place is the first byte after the flag. Nothing is packed or scrambled. On a 128K the program copies 0x5E80 to 0x6BF7 to bank 1 at 0xC000: the AY music. On a 48K it has beeper sounds instead.

## A level

| Address | Length | What |
|---|---|---|
| 0x6C00 | 2048 | 256 characters of 8 bytes |
| 0x7400 | 256 | the colour of each character, a Spectrum attribute |
| 0x7500 | 256 | what each character is for the rules, below |
| 0x7600 | 4096 | 256 blocks of 4x4 characters, row by row |
| 0x8600 | to 0x89FF | the things, in the order of their columns. 4 bytes: column (high byte first), row, number. A column of 0x1000 or more ends the list |
| 0x8A00 | 2520 | the map: 420 columns of 6 blocks, from the top down |
| 0x93D8 | | pictures |
| 0xB282 | | the ways out, 8 bytes each. A byte with bit 7 ends the list. What comes after it is left over |
| 0xB373 | 34 | where the 17 paths have their distances |
| 0xB395 | 34 | where the 17 paths have their directions |
| 0xB3B7 | 26 each | the kinds of thing |
| after them | | the paths, which end with a code |

The number of a thing below 10 is its record. From 10 on, the number of the level comes off first: 0, 0x31, 0x5F, 0x88, 0xBC, from 0xF6B5.

### What a character is

The low 7 bits of 0x7500. Bit 7 hides everything that passes behind the character.

| Value | |
|---|---|
| 0 | air |
| 1 | a ladder, not to stand on |
| 2 | a ladder, to stand on |
| 3 | a thin floor: a floor from above, air from below |
| 4 | a wall |
| 5, 6 | a belt that carries to the left, to the right |
| 7 | ice: he slides until he meets something |
| 8 | mud: half the speed |
| 9 | it hurts, and throws him up |

### Pictures

Small ones have 16x16 pixels in 64 bytes. A row has the mask of the right half, the mask of the left half, the pixels of the right half, the pixels of the left half. Big ones have 24x21 pixels in 126 bytes: mask right, middle, left, then pixels left, right, middle. A set bit of the mask shows what is behind. All look to the right.

| Address | Pictures |
|---|---|
| 0x93D8 | 21 big: the player walks (3), stands, climbs, kicks, jumps, falls, throws. The same with a gun. The shop. The player hit (2) |
| 0x9E2E | 14 small: beams of the laser (3), a pellet, shots of the power gun (3), and what he takes: bomb, power gun, laser, soup, worms, coin, pint, diary |
| 0xA1AE | 7 big: smoke (4), POW, ZAP |
| 0xA520 | the shop comes up |
| 0xA59E | those of the level. The first 4 are its treasures |

## A thing

There are 8: the player, his shot, and 6 others. A record of the level fills one of the 6 when its column comes into view. If all are in use, the thing is lost.

| Byte | |
|---|---|
| 0, 1 | picture |
| 2 | colour |
| 3 | how the picture moves: 0 not, 2 two pictures, 3 and 4 three, 0xFE by chance, 0xFC mirrored each time, 0xFD the shop |
| 4 | bit 0 there, 1 big, 2 no movement to the side, 3 none up or down, 5 asleep, 6 mirrored |
| 5, 6 | width, height |
| 7 | strength. 0xFE a shot goes through, 0xFF a shot does nothing |
| 8 | not 0: it sleeps until the player is in its box |
| 9 | its entry of the scores |
| 10 | bit 0 he can stand on it, 1 it rests at times, 3 the smart bomb leaves it, 4 it leaves a coin, 5 it turns at times |
| 11 | kind |
| 12 | how it shoots: 1 at the player, 2 ahead, 3 up, 4 down |
| 13, 14, 15, 16 | the path, the place in it, whether it goes back, the direction now |
| 17, 18, 19 | speed to the side, up and down, and direction |
| 20, 21 | how it moves, below |
| 22 to 25 | the box that wakes it: left, up, width, height, counted from the thing |

Kinds 1 to 8 are taken: bomb, power gun, laser, soup (a better gun), worms (4 energy), coin (25), pint (4 more energy at most), diary (a life). 9 is the shop, 10 to 13 are treasures, 14 a press.

| Byte 21, 20 | How it moves |
|---|---|
| 0 | it stands |
| 1 | a shot |
| 2 | along a path. With 0xFE it falls until the ground and stays, with 0xFF it falls and breaks |
| 3, 0xFF | walks, and turns at a wall or an edge |
| 3, 0xFE | walks, turns at a wall, and falls at an edge |
| 3, 0xFC | flies, and turns by chance: 10 in 256 for each direction |
| 3, 0xFB | there and back |
| 4 | a path and 3 together |
| 5 | goes for the player, 2 pixels a pass |
| 6 | a coin that bounces |

A path is a list of distances and one of directions. In the distances, 0xFF does the last step for ever, 0xFE starts again, 0xFD waits, and 0xFC goes back to the start the same way.

## A pass

The main loop is at 0xCC74. It waits until 3 interrupts have gone by. With the work of a pass, it takes 3.4 to 3.9 frames on average, and 19 to 22 with a scroll. The game has 7 frames for 2 passes, and 16 for a scroll.

The order: smart bomb, things that are gone, the clock of the shots, each of the 6 thinks, the shot and the 6 move, new things, the last monster, ways out, flashing, touch, lifts, the player, the shop, the weapon, the pictures, the scroll.

- **Clock:** from 60 down to 0. The others shoot in the pass with 0.
- **Player:** 2 pixels a pass, 1 in mud. A fall is 4 pixels a pass. A jump follows the list at 0xD6F1 from its 4th entry. A hit takes 1 energy, and nothing hurts for 7 passes after it.
- **Kick:** the reach is at 0xEAF7, for each of the 3 guns.
- **Weapons** last 750 passes. How much a hit takes is at 0xEBF4, for each weapon and gun.
- **Shot of the power gun:** with the best gun it turns to the first thing that it can hit, one step of 45 degrees in every second pass.
- **Smart bomb:** one in each level, not at the last monster.
- **Scroll:** when he is at 200 pixels or more and the map goes on. It moves by 64 pixels and gives 63 points.
- **Ways out:** above the 11th line or below the 224th. The record has the direction (1 is down), the block column, the first and the last block column of the new place, and the block column of the player there.
- **Shop:** down at the shop. Fire buys. Prices are at 0xE89B.

### Random numbers

Three seeds of 16 bits at 0xD11B. The second counts interrupts, and the third counts its rounds. The sum of all and 13 is the new first seed. Its low byte is the XOR of its two bytes, those of the third seed, and register A as the caller left it.

### The last monsters

The record with kind 0x35, 0x5E, 0x8A, 0xBF or 0xED starts the fight. The monster has 60 points of strength and is made of 2 or 4 things.

| Level | |
|---|---|
| Klondike | a worm in 4 parts comes out of the ground at one of four places, opens its mouth, where a shot does nothing, and goes |
| Orient | a dragon goes to and fro, up and down |
| Amazon | an angry face in the bark comes at one of two trees |
| Iceland | a drill with a driver goes to and fro |
| Bermuda | a striped creature with a basket on its head goes to and fro |

### A fault that the game does not keep

The scores at 0xCF5D have 8 entries. Kind 0xA7 of Iceland asks for a 9th, which is code, and after that the digits of the score are not digits. In the game it gets the 8th, 20000.

### Faults that the game keeps

- The search of the shot for a thing ends at one that is left of the screen, so the shot flies straight on.
- Below the screen the original looks at bytes of its music (0x5FD0), and they are walls or not for a player who comes from there.
- Klondike's monster takes away only one of its 4 parts.
- `C` and up in the pause give all the energy.

## Sound

The AY data starts at 0x5E80 of the program, at 0xC000 for its code.

| 0xC000 + | |
|---|---|
| 0x4CB | the tunes: three lists of patterns each. 0 is the title, 1 is silence |
| 0x520, 0x53E | low and high bytes of the patterns |
| 0x554 | chords, 8 bytes each: steps of semitones and time |
| 0x584 | sounds, 10 bytes each: rise, drop, hold, fade, top, wait, turns, bend (2), uses (1 tone, 2 noise, 4 the envelope of the AY) |
| 0x5D4 | effects, 13 bytes each: a sound, its pitch (2), its length |
| 0x697 | the pitch of each note |

A list: a pattern, 0xFE and a transposition, 0x80 to 0xBF a repeat, 0xC0 to 0xC7 and a sound, 0xFF the end. A pattern: a note and its length, 0x7F a rest, 0x7E a pitch, 0x80 to 0x87 a sound, 0x88 to 0xBF a chord, 0xFF the end. An effect takes the next of the three channels in turn.

| Effect | When |
|---|---|
| 3 | a hit |
| 4 | a kick or a throw |
| 5 | a jump |
| 6 | something breaks |
| 8, 10 | laser, power gun |
| 11, 13 | he takes something, he takes a weapon |
| 12 | he is hurt |

## Controls

`Z` left, `X` right, `O` up and jump, `K` down, `0` fire. Kempston, cursor keys and Interface 2 too. `SPACE` smart bomb, `ENTER` pause, `Q` ends the game.
