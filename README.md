# Centurion: Defender of Rome for Windows

A native Windows port of *Centurion: Defender of Rome*, the 1990 strategy game for DOS by Kellyn Beck and Bits of Magic, published by Electronic Arts. It runs without DOSBox and plays like the original.

The port is based on my [matching decompilation](https://github.com/Lobisomen/centurion-decomp), a reconstruction of the source code that builds into the original game, byte for byte. Here, that source is converted to modern C, and [SDL3](https://www.libsdl.org/) handles the window, input and sound.

**The game itself is not included.** You need your own copy of the DOS version.

| | |
|---|---|
| ![The map of the Mediterranean](images/map.png) | ![The menu in Rome](images/rome.png) |
| ![Talking to Cleopatra](images/cleopatra.png) | ![A battle with elephants](images/battle.png) |
| ![Gladiators in the arena](images/arena.png) | ![A chariot race](images/race.png) |

## Playing

1. Download the zip file from the [releases page](https://github.com/Lobisomen/centurion-recomp/releases) and extract it. It contains a single file, `centurion.exe`, with nothing to install.
2. Run `centurion.exe`. If it is in the same folder as your copy of the game, the game starts right away. Otherwise, it asks where your copy is and remembers the folder.
3. Press F1 at any time for the [settings](#settings).

![The window that asks for the game](images/window.png)

The folder you choose can contain either:

- **the game's files**, such as `CENTURIO.EXE` and `OVL0.OVL`, or
- **images of its floppy disks** (`.img`, `.ima`, `.vfd`, `.flp` or `.dsk`). Disk 1 is enough to play with VGA graphics. Disk 2 has the EGA and Tandy graphics.

Your copy must be **version 1.00B, dated 29 May 1990**. The port reads its tables and texts from that exact version and does not accept any other.

Your copy is never modified. Saved games are stored in the `saves` folder next to `centurion.exe`, and settings in `centurion.ini` beside it. To keep them when you update, extract the new version over the old one, or copy both to the new place. From v0.2.1-alpha to v0.2.3-alpha, they were in `%APPDATA%\Centurion`.

Don't put the game in a folder where Windows won't let it write, such as `Program Files`.

Only one game can run at a time. Starting the program again brings the running game to the front.

The program is not signed, so Windows may show a warning the first time you run it.

### Settings

F1 opens the settings, and the game waits until you close them.

| Tab | Settings |
|---|---|
| General | Graphics, sound, volume, game speed, windowed or borderless, and the folder with your copy of the game. Changes to the graphics, sound and folder apply after a restart |
| Controls | Mouse speed and keys |
| Extras | Things that the original did not have. With all of them off, the game plays like the original |

| | |
|---|---|
| ![The General tab](images/settings.png) | ![Choosing other keys](images/keys.png) |

**Game speed** goes from 50% to 200%. At 100%, the game is as fast as the original.

**Skip copy protection** is in Extras and is on by default. Turn it off to play with the original copy protection.

**Autosave** is in Extras too, and is off by default. When it is on, the game is saved at the start of every turn. To go on from there, choose the last line, 0, in the game's list of saved games to load. There is one autosave, and each turn replaces it. Your own nine saves are never touched.

**Smooth mouse cursor** is on by default. The cursor looks the same as in the original, but moves smoothly at the resolution of your screen. Turn it off to have it move in the original's larger steps.

**Help texts** is on by default. When you point at a choice for half a second, a small box explains it. This works for tribute, legions, ships, formations, tactics and the orders in a land battle. For tribute, it shows how many talents each level brings in per turn. The box about a unit in a land battle also says more: its losses, its courage as a number, the commander's bonus and whether the unit can hear him.

**Smoother animations** is on by default. In land battles, the units glide over the field instead of moving in steps, and they no longer all change their pose at the same moment. All units on both sides also have about twice as many pictures for marching, turning, fighting and falling. In naval battles, the ships and their shots glide too, and the sea has gentle currents instead of the plain blue of the original. The currents need the VGA graphics. The battles themselves play as before.

**Improved AI** is off by default. In the original, units that charge the nearest enemy often stop behind their own men and wait there. With this on, they look for a way around. It applies to both sides, and units that follow your orders move as before.

**Fix original bugs** is off by default. It fixes six bugs that change how the game plays:

- Units that have never met elephants can panic when elephants attack them, as intended.
- Ramming a ship at very low speed no longer repairs or sinks it.
- A former ally that you conquer no longer holds you to the old agreement about its tribute.
- Backing out of a gladiator's training no longer costs you the gladiator or the talents.
- Units that charge the nearest enemy no longer set off in the wrong direction.
- When a rival's chariot crashes, its horses run on at their own speed, instead of speeding up or slowing down with yours.

The [changelog](CHANGELOG.md) describes them in more detail. It also lists the crashes, freezes and visual bugs of the original that have been fixed.

### Keys

| Key | Action |
|---|---|
| F1 | Settings |
| F11 or Alt+Enter | Borderless or windowed |
| Ctrl+S | Sound on or off |
| Arrow keys, Space and Enter | Move the cursor, left click and right click |

All of them except Alt+Enter can be changed in the settings.

In the arena, the race and naval battles, the keys do this:

| Key | Gladiator arena | Chariot race | Naval battle |
|---|---|---|---|
| Left | Forward | Steer left | Turn left |
| Right | Back | Steer right | Turn right |
| Up | Block a slow attack | Whip the horses | Faster |
| Down | Block a quick attack | Slow down | Slower |
| Up+Left | Slow attack | Hit left | |
| Up+Right | | Hit right | |
| Down+Left | Quick attack | | |
| Space | | | Long shot |
| Enter | | | Boarding ramp |
| R | | | Retreat |

You can also race with the mouse: move it to steer, click left or right to hit on that side, and press both buttons to whip the horses.

You can change these keys too, separately for each kind of fight: in the settings, open Controls and click "Action bindings...". An attack that takes two keys can also have a single key of its own.

### Options

The original's command-line options still work, and you can combine them. They count more than the settings. For example, `centurion.exe tandy tn` gives you Tandy graphics and sound.

| Option | Effect |
|---|---|
| none | What the settings say. By default, that is VGA graphics and AdLib sound |
| `v` | VGA graphics |
| `e` | EGA graphics |
| `tandy` | Tandy graphics |
| `adlib` | AdLib sound |
| `pc` | PC speaker sound |
| `tn` | Tandy sound |
| `roland` | Music for a Roland MT-32, through a Windows MIDI output. Without an MT-32 or an emulator of one, Windows plays it with similar instruments |
| `nosnd` | No sound |
| `k` | Play without a mouse |

## Status

The game is playable from start to finish. The releases are still called alpha, because so far mostly scripts have tested them.

| Check | Result |
|---|---|
| Functions compared with the original machine code | 428 of 428 give the same results |
| Sound drivers | Same output as the original for all 17 songs |
| Every part of the game, played by a script | Works with VGA, EGA and Tandy graphics, and without a mouse |
| Settings | Every tab and setting tried by a script |
| Random input | More than 100 campaigns without a crash |
| A full campaign played by a person | Not done yet |
| A real Roland MT-32 | Not tested |

So far, it has only been tested on one PC, with 64-bit Windows 10. If you run into a problem, please open an issue. Tell me what you were doing, what happened and which options you used.

A few things differ from the original on purpose, such as places where it could crash or freeze, and the extras in the settings.

## Building

You need:

- Windows
- [Python](https://www.python.org/) (tested with 3.10)
- [MSYS2](https://www.msys2.org/), installed in `C:\msys64`, with GCC 15 or newer

1. Open the "MSYS2 UCRT64" terminal and install the compiler and SDL3:

   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sdl3
   ```

2. Open PowerShell in the project folder and build the game:

   ```powershell
   python tools\build.py
   ```

This creates `centurion.exe` in the same folder. You do not need the game's files to build it, only to play.

The releases are built the same way, by GitHub itself, from the source in this repository.

## Folders

| Folder | Contents |
|---|---|
| `game/` | The game, converted from the C source |
| `lowlevel/` | Drawing, unpacking and input, rewritten from assembly in C |
| `drivers/` | The sound drivers, rewritten from assembly in C |
| `chips/` | Emulation of the sound hardware |
| `sdl/` | Window, input, files and sound on Windows, mostly through SDL3 |
| `icon/` | The icon and the title artwork |
| `tools/` | The build script |

## How it was made

The game's code is based on [centurion-decomp](https://github.com/Lobisomen/centurion-decomp), which was worked out from a single copy of the game. No leaked source code, source ports or other decompilations were used. The sound chip emulation was written for this port: it is based on documentation and measurements, not on the code of existing emulators.

The code was written with the help of an AI, Claude by Anthropic.

## Legal

This is an unofficial project for preservation and study. It is not affiliated with Electronic Arts, Bits of Magic, Kellyn Beck or anyone else who made or owns the game. *Centurion: Defender of Rome* and all of its parts belong to their respective owners.

The repository and the releases contain no files from the game. The icon and the title artwork were drawn for this project, modelled on the game's box. The source code does contain some of the game's texts, because they are part of the original code.
