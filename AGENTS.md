# Impossamole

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
- `make` builds `build/debug/Impossamole.nex`. `make release` builds `build/release/Impossamole.nex`,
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
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

It is an engine for the player's file, and not the original's code in C. Read `docs/map.md` first: it has the data and the rules of the original.

| Path | Where | What |
|---|---|---|
| `src/flow/flow.c` | bank 18 | title, choice, load, play, shop texts, pause, endings |
| `src/game/machine.c` | main memory | the interrupt, the time, the controls, the ways into the banks |
| `src/game/pages.h` | | the pages of the game. All are below 96 |
| `src/rules/rules.c` | bank 16 | the rules. `state.c` and `tables.c` in main memory have the state and the tables |
| `src/view/view.c` | bank 17 | Layer 2, sprites, texts, sky |
| `src/sound/ay.c` | main memory | the player for the original's music and effects |
| `tools/map/` | | `tables.py` writes `gfx/pictures.json`, `check.py` decodes the tape and writes `map.json` |
| `tools/art/` | | the programs that paint. `all.sh` runs them all and makes the masks |

### Rules

`rules_pass` is one pass of the original. It changes the state and draws nothing. What the program must do after it is in `events`. With `HOST` it compiles on a computer, and `test/rules/` compares it with the original's own code: after a change of `src/rules/`, all fields must still be the same.

The rules read the block of the level at MMU0 to MMU2 (`LEV`). The tables of the original's program are copied once (`rules_tables`).

### Time

`ticks` counts fiftieths of a second, also at 60 Hz. Two passes take 7 ticks, and a scroll 16. In each frame of a pass a thing is drawn between its old and its new place (`view_steps`).

### Slots

During play MMU0 to MMU3 are windows, and a function maps what it needs and does not put it back. `files_in` gives the slots back that a file call needs: call it before `load_group`, `load_palette` or `orig_read`. The interrupt uses main memory only, so any page can be in any slot.

### Picture

- Layer 2 has the ground, 23 rows of characters below the panel. A new place is drawn on the Layer 2 that does not show (banks 9 and 40), then shown. A scroll draws four columns of pixels in each frame, where the oldest go out of view, and moves the X register.
- A character of which the kind has bit 7 has 128 added to its colours when the level loads. Those colours have the priority bit, so it covers the sprites.
- The copper gives colour 1 of the ground, the sky, a shade for each 8 lines. Stop it before a palette loads.
- A thing has 4 sprites and 8 patterns of 8 bits. A new picture goes to the 4 patterns that do not show. The later thing is in front.
- The texts are on the tilemap, in the original's font, in front of all.

### Colours

`common` has the colours of all things, 0 to 223. Each level has a set for its ground, 0 to 127: 0 black, 1 the sky, 2 the inside of the ship, from 8 on ramps of 8. After a change in `tools/art/` run `tools/art/all.sh`.

Pictures of the original have their halves in an unusual order, which `gfx/pictures.json` cannot say. A mask puts each pixel in its place, so a picture without a mask looks torn.

### Builds and tests

- Test the release build. Its optimiser makes other code than the debug build, and a fault can be in one of them only. `test/next/sprites.py` compares what the sprites show with the painted pictures: the state of the rules does not show a wrong picture.
- Keep `tiles[].at` in `src/view/view.c` as the plain offset of the picture. With `--max-allocs-per-node200000` the compiler gets `pic.src + 0x6C00` wrong when it stores the sum in the table.
- A table with an address that code computes gives "integer range" warnings at the link when it is in a bank. `src/rules/tables.c` and `src/view/state.c` are in main memory for that.
- Bank 16 has about 100 bytes free in the debug build.
- `far` is a keyword of the compiler.

`test/README.md` has the tests.

### Where it is not the original

- The map glides, and things move in every frame.
- Two passes take 7 frames. In the original it is 3 for a quiet pass and more for a busy one.
- One enemy of Iceland breaks the score of the original. Here it gives 20000 points.
- The beeper sounds of the 48K are not there.
