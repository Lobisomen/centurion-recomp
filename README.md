# Centurion: Defender of Rome for Windows

A native Windows port of *Centurion: Defender of Rome*, the 1990 strategy game for DOS by Bits of Magic and Electronic Arts. It runs without DOSBox and plays like the original.

The port is based on our decompilation, [centurion-decomp](https://github.com/Lobisomen/centurion-decomp), a reconstruction of the source code that builds into the original game, byte for byte. Here, that source is converted for modern compilers.

**The game itself is not included.** You need your own copy of the DOS version.

![The window that asks for the game](images/window.png)

## Playing

1. Download the zip file from the [releases page](https://github.com/Lobisomen/centurion-recomp/releases) and extract it. It contains a single file, `centurion.exe`, with nothing to install.
2. Run `centurion.exe`. If it is in the same folder as your copy of the game, the game starts right away. Otherwise, it asks where your copy is and remembers the folder.
3. Keep the printed manual within reach. As in 1990, the game starts with a question about its map, and you have three tries to answer it.

The folder you choose can contain either:

- **the game's files**, such as `CENTURIO.EXE` and `OVL0.OVL`, or
- **images of its floppy disks** (`.img`, `.ima`, `.vfd`, `.flp` or `.dsk`). Disk 1 is enough to play with VGA graphics. Disk 2 has the EGA and Tandy graphics.

Your copy must be **version 1.00B, dated 29 May 1990**. The port reads its tables and texts from that exact version and does not accept any other.

Your copy is never modified. Saved games are stored in a `saves` folder next to the program, or in `%APPDATA%\Centurion` if Windows does not allow writing there.

Only one game can run at a time. Starting the program again brings the running game to the front.

The program is not signed, so Windows may show a warning the first time you run it.

### Keys

| Key | Action |
|---|---|
| F11 or Alt+Enter | Full screen |
| Ctrl+S | Sound on or off |

### Options

The original's command-line options still work, and you can combine them. For example, `centurion.exe tandy tn` gives you Tandy graphics and sound.

| Option | Effect |
|---|---|
| none | VGA graphics and AdLib sound |
| `e` | EGA graphics |
| `tandy` | Tandy graphics |
| `adlib` | AdLib sound |
| `pc` | PC speaker sound |
| `tn` | Tandy sound |
| `roland` | Music for a Roland MT-32, through a Windows MIDI output. Without an MT-32 or an emulator of one, Windows plays it with similar instruments |
| `nosnd` | No sound |
| `k` | Play without a mouse |

## Status

The game is playable from start to finish.

| Check | Result |
|---|---|
| Functions compared with the original machine code | 428 of 428 give the same results |
| Sound drivers | Same output as the original for all 17 songs |
| Every part of the game, played by a script | Works with VGA, EGA and Tandy graphics, and without a mouse |
| Random input | More than 100 campaigns without a crash |
| A full campaign played by a person | Not done yet |
| A real Roland MT-32 | Not tested |

So far, it has only been tested on one PC, with 64-bit Windows 10. If you run into a problem, please open an issue. Tell us what you were doing, what happened and which options you used.

A few things differ from the original on purpose, such as places where it could freeze.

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

All of the game's code comes from [centurion-decomp](https://github.com/Lobisomen/centurion-decomp), which was worked out from a single copy of the game. No leaked source code, source ports or other decompilations were used. The sound chip emulation is our own as well: it is based on documentation and measurements, not on the code of existing emulators.

The code was written with the help of an AI, Claude by Anthropic. The program includes [SDL](https://www.libsdl.org/), which handles the window, input and sound.

## Legal

This is an unofficial project for preservation and study. It is not affiliated with Electronic Arts, Bits of Magic or anyone else who made or owns the game. *Centurion: Defender of Rome* and all of its parts belong to their respective owners.

Neither the repository nor the releases contain any graphics, music, data files or programs from the original game. The icon and the title artwork were drawn for this project, modelled on the game's box. The source code does contain some of the game's short texts, because they are part of the original code.
