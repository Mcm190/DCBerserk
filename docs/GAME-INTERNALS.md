# Notes on the game's code

Addresses are for `1ST_READ.BIN` with SHA-1 `f80ac557…` (V1.001 with the English patch v1.1), loaded at `0x0C010000`.

## The game's state

`g = *[0x0C11DFE8]`, one large object:

| Offset | What |
|---|---|
| +140 | the current stage object |
| +3252 | Guts (+112: health) |
| +3260 | the saved scene, where Continue starts |
| +3268 | mode; 2 is the game proper |
| +3276 | the slot of the cutscene that runs, or -1 |
| +3292 | state of the memory card dialogue |
| +3304 | the transition that ends a scene |
| +3316 | 16 bits, the outer state: 0 play, 1 leave, 2 menus, 3 start a stage, 4 to 7 the demo |

The stage object holds its current scene at +672 and its cutscene objects from +204 (each: +20 the number of parts, +24 the
array of parts; a part's +32 is set while its actors are loaded).

There are 128 scenes, numbered 0 to 127. Fighting areas and cutscenes share the numbers; `src/levels.h` lists the 58 with fights.

## Functions

| Address | What |
|---|---|
| `0x0C032F60` | the outer loop, once a picture (30 a second in levels, 60 in menus) |
| `0x0C0765EE` | the stage object's constructor (r4 object, r5 scene) |
| `0x0C0770D0` | loads a scene |
| `0x0C03A498` | one step of a cutscene |
| `0x0C060E6C` | frees the actors of one cutscene part |
| `0x0C0AA1B4`, `0x0C0AA278` | allocate, free. The ring of free blocks starts at `0x0C13E260` (next, size / 32) |
| `0x0C0AD096` | `njSetBackColor` |
| `0x0C0B432C`, `0x0C0B6664` | `njSetCamera`, `njSetAspect` |

Continue turns the saved scene into the one to start with the table at `0x0C0A0F90`.

## Jumping to a level

`src/scenes.cpp` does it in the outer loop, in state 0:

1. The parts of a running cutscene are freed. The game itself leaks 832 bytes when a stage ends inside one, and after some
   fifty jumps there was not enough memory left.
2. `0x0C11DEEC = 1` skips the memory card dialogue, which otherwise holds the next start.
3. The outer state goes to 1, so the game leaves the stage in its own way.
4. When state 2 comes, the wanted scene is written to +3260 and the state to 3.

A game function called from the hook may switch tasks and never return to it. The hook therefore gives it the loop's own
address to return to and finds its place again from the game's state.

## Widescreen

`njSetCamera` works out the projection from the screen's width and `_nj_aspect_.x`. Both are changed for that call alone
(`src/widescreen.cpp`), so the culling follows the wider view. Two indoor levels (103 and 114) end just outside the original
view and show the fog's colour beyond; the background is black there in widescreen.
