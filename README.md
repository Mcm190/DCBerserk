# DCBerserk Recompiled

A static recompilation of **Berserk: Millennium Falcon Arc – Chapter of the Flowers of Oblivion** (Dreamcast, 1999) for Windows and Linux, in English. The game's SH-4 code is translated to C++ and compiled for your PC, on your PC, from your own disc.

![Guts faces the great tree, in 21:9](docs/images/ultrawide-great-tree.jpg)

**No game code or data is in this repository or in any build of it.** You need your own dump of the disc.

## The exact version you need

> **Berserk: Millennium Falcon Arc – Chapter of the Flowers of Oblivion** (ベルセルク 千年帝国の鷹篇 喪失花の章)<br>
> Dreamcast, **Japan**, product number **T-2101M**, version **V1.001**<br>
> with the **English translation patch, version 1.1**, applied to it

| | |
|---|---|
| Console and region | Dreamcast, Japan (NTSC-J), one GD-ROM |
| Product number | `T2101M` in the disc header (T-2101M on the case) |
| Disc version | `V1.001`, dated 1999-11-04 in the disc header |
| Patch | the English fan translation, **v1.1**. The title screen then says "English Patch v1.1" |
| Formats | `.gdi` with its tracks, `.cue` with its `.bin` files, `.chd` or `.cdi` |
| SHA-1 of `1ST_READ.BIN` on the patched disc | `f80ac557ff9b43a8f58192b03dd52deaa9ba1941` |

**The last line decides.** The launcher reads that file from your disc and tells you if it is not this one.

The patched `.gdi` dump this was made with:

| File | Size | SHA-1 |
|---|---|---|
| `disc.gdi` | 87 | `f154b4225c3eeba3a888c582bd2295cc82f4ea0d` |
| `track01.bin` | 1,825,152 | `abfc9eee38853e5c1741c7e6e891ace96d6971b1` |
| `track02.raw` | 11,052,048 | `df76fac6035920f2046b39a7e1ff049ff40699a2` |
| `track03.bin` | 1,185,760,800 | `0861d02ff4feb9c6ca578708e2544bfdb224a71a` |

These do **not** work:

- the Japanese disc without the patch, or with another version of it
- *Sword of the Berserk: Guts' Rage*, the American and European release of this game
- the PlayStation 2 game, which is a different one

The patch is not included here and there is nothing else to install. Dump your disc, apply the patch, and give the launcher the result.

## Install

1. Download the file for your system from [Releases](../../releases/latest):
   - **Windows**: `DCBerserk-…-windows-x64.zip`. Unpack it and start `DCBerserk.exe`.
   - **Linux**: `DCBerserk-…-x86_64.AppImage`. Make it executable and start it.
2. Choose **Load Game** and pick your disc image (the `.gdi`, `.cue`, `.chd` or `.cdi` file).
3. The game is translated and compiled for your PC. This takes a minute or two, once. Nothing else has to be installed.
4. Play. **L3 + R3** opens the options in game, **Alt+Enter** switches to fullscreen.

You need 64-bit Windows 10 (1903) or later or a current Linux, and a graphics card with Vulkan.

[RecompLauncher](https://recomplauncher.com) can do all of this for you: add this repository there and pick your disc.

## Ultrawide

The same moment in 4:3, 16:9, 21:9 and 32:9. The view gets wider and nothing is stretched or cut off.

![The village well in four picture shapes](docs/images/aspect-ratios.jpg)

| 21:9 | |
|---|---|
| ![The road](docs/images/ultrawide-road.jpg) | ![The throne room](docs/images/ultrawide-throne.jpg) |
| ![The last fight](docs/images/ultrawide-last-fight.jpg) | ![A cutscene](docs/images/ultrawide-cutscene.jpg) |

32:9:

![The last fight in 32:9](docs/images/superwide-last-fight.jpg)
![The great tree in 32:9](docs/images/superwide-great-tree.jpg)

## 120 fps

The game draws 30 pictures a second in its levels. The port adds blended ones in between, up to 120, at the game's own speed. The counter is at the top left.

![A fight at 120 fps](docs/images/fps-120.jpg)

## Launcher and settings

![The launcher](docs/images/launcher-main.jpg)

| | |
|---|---|
| ![Graphics](docs/images/settings-graphics.jpg) | ![Levels](docs/images/settings-levels.jpg) |
| ![General](docs/images/settings-general.jpg) | ![Controls](docs/images/settings-controls.jpg) |
| ![Sound](docs/images/settings-sound.jpg) | ![The same options in game](docs/images/options-in-game.jpg) |

## Areas

| | |
|---|---|
| ![The title screen](docs/images/title.jpg) | ![A Mandragoran in the streets of Balzac's town](docs/images/area-mandragoran.jpg) |
| ![Guts defends a wagon from bandits](docs/images/area-wagon.jpg) | ![The town gate at night, with Puck](docs/images/area-town-night.jpg) |
| ![The graveyard](docs/images/area-graveyard.jpg) | ![An ambush in the misty hollow](docs/images/area-hollow.jpg) |
| ![The village well](docs/images/area-village.jpg) | ![The great Mandragora](docs/images/area-mandragora-boss.jpg) |
| ![The burning gate](docs/images/area-burning-gate.jpg) | ![The fountain court](docs/images/area-fountain.jpg) |
| ![The chequered hall](docs/images/area-hall.jpg) | ![The great tree](docs/images/area-great-tree.jpg) |

![A cutscene in widescreen](docs/images/cutscene-wagon.jpg)

## Features

- Native game code. The console's graphics and sound chips are emulated around it, with a Vulkan renderer.
- 1x to 12x resolution (640x480 up to 5760 lines), windowed or fullscreen.
- Widescreen and ultrawide: the view gets wider, nothing is stretched. Menus and videos stay 4:3.
- HUD in the middle, as on the console, or out at the edges.
- **120 fps.** The game draws 30 a second in its levels; the port adds blended pictures up to 120 on faster displays and 60 on others. The original 30 is an option, and the speed of the game never changes.
- **Level select** with every fighting area, in the launcher and in game.
- Controller profiles, rumble and keyboard. Memory card saves.
- [RecompLauncher](recomplauncher.json) setup in one step, with the settings above.

Press both sticks in (L3 + R3) in game for the PC options.

## What has been tested

- All 128 scenes of the game run, at 16:9 and 32:9, without untranslated code. This is checked by a program that visits each one, not by a person playing from start to end.
- Hundreds of random jumps between levels leave nothing behind: the game's free memory is the same after each.
- Saving in a level and continuing from it.
- Every resolution from 1x to 12x, and 120 fps, on Linux with an AMD card.
- The Windows build was tested with Wine, and its setup step on Windows itself. It has not been played on a Windows PC yet.

Please open an [issue](../../issues) for anything that looks wrong, with the level's name.

## Building from source

You need CMake, Ninja, a C++20 compiler, SDL3, the Vulkan headers and loader, and `glslangValidator` or `glslc`.

```sh
tools/fetch_zig.sh linux
cmake -S . -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release -DBK_ZIG_DIR="$PWD/build/zig"
cmake --build build-host
build-host/game/DCBerserk
```

Choose your disc image in the window, or drop it there. The first start builds the game from it.

For Windows, cross-compiled from Linux:

```sh
tools/fetch_win_deps.sh && tools/fetch_zig.sh windows
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=cmake/zig-windows.cmake -DBK_ZIG_DIR="$PWD/build/zig-windows"
cmake --build build-win
```

## How it works

| Folder | What |
|---|---|
| `src/` | the port: setup, widescreen, level select, settings |
| `gamelib/` | the glue compiled together with your game's code |
| `game/` | the translator's configuration for this disc |
| `dreamcomp/` | the framework: SH-4 translator, console hardware, renderer, launcher |
| `tools/` | toolchain downloads, packaging, and the tour that visits every scene |

## Credits

- **Yuke's** and **ASCII**: the original game. **Kentaro Miura**: *Berserk*.
- The authors of the English translation patch.
- [dreamcomp](https://github.com/danielgomesvieira2000/dreamcomp) by danielgomesvieira2000: the porting framework, launcher and options menu.
- dream-recomp by phobos665: the SH-4 translator, console hardware and Vulkan renderer dreamcomp is built on.
- [Flycast](https://github.com/flyinghead/flycast): parts of the hardware emulation, and the widescreen address for this game.
- SDL 3, RmlUi, FreeType, zig, zstd, libchdr, LZMA SDK, miniz and toml++. Licences: [licenses/](licenses) and [dreamcomp/THIRD_PARTY_NOTICES.md](dreamcomp/THIRD_PARTY_NOTICES.md).

Licensed under the GPL, version 2 ([LICENSE](LICENSE)). Berserk belongs to its owners. This is an unofficial fan project, not affiliated with or endorsed by them. Screenshots are shown for identification only.
