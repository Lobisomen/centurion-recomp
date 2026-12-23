# Changelog

## Next version

### Added

- **Fix original bugs** covers one more bug. When a rival's chariot crashed, its horses sped up or slowed down depending on your speed. With the switch on, they run on at their own speed. This is part of the switch because you can run into them.

### Visual bugs of the original game, fixed

These don't change the gameplay, so they are always fixed:

- The report at the end of a campaign showed a wrong total for the tribute. It now shows what your provinces really paid. In a campaign you have already started, only the turns from now on count correctly.
- In the chariot race, the drivers and the dragged wrecks moved twice as fast as intended. The race itself is as fast as before.
- On the title screen, one of the five colors of the glittering water never moved.
- During naval battles, when both flagships of the same type sank, the second shark appeared in the wrong place.

## v0.2.3-alpha

A small update that makes the mouse cursor move smoothly.

To play, download the zip file below, extract `centurion.exe` and run it. You need your own copy of the DOS game, version 1.00B, dated 29 May 1990.

If you have v0.2.1-alpha or later, just replace the old `centurion.exe`: your saves and settings stay where they are. If you come from an older version, see the notes of v0.2.1-alpha for how to move them.

### Added

- **Smooth mouse cursor**, a new switch in Extras that is on by default. The cursor looks the same, but moves smoothly at the resolution of your screen, and follows the mouse without the delay it had. With the switch off, it moves as in the original.

## v0.2.2-alpha

A small update with a clearer question when you close the window.

To play, download the zip file below, extract `centurion.exe` and run it. You need your own copy of the DOS game, version 1.00B, dated 29 May 1990.

If you have v0.2.1-alpha, just replace the old `centurion.exe`: your saves and settings stay where they are. If you come from an older version, see the notes of v0.2.1-alpha for how to move them.

### Changed

- The question when you close the window is shorter and clearer, with the buttons "Keep playing" and "Quit".

## v0.2.1-alpha

This version keeps your saved games and settings in one place, so they are still there after an update.

To play, download the zip file below, extract `centurion.exe` and run it. You need your own copy of the DOS game, version 1.00B, dated 29 May 1990.

### Changed

- **Saves and settings** are now in `%APPDATA%\Centurion` instead of next to the program.

If you have played an older version, start this one once and close it. Then move your `saves` folder and `centurion.ini` from the old program's folder to `%APPDATA%\Centurion`. To open that folder, paste this path into the address bar of File Explorer.

## v0.2.0-alpha

This version adds a settings window, an autosave and optional fixes for bugs in the original game.

To play, download the zip file below, extract `centurion.exe` and run it. You need your own copy of the DOS game, version 1.00B, dated 29 May 1990. Your saved games from v0.1.0-alpha still work: put the new `centurion.exe` in the place of the old one.

### New

- **Settings window:** press F1 at any time. You can change the graphics, sound, volume, borderless or windowed display, game folder, mouse speed and keys.
- **Autosave:** the game can save itself at the start of every turn, without touching your own nine saves. It is off at first.
- **Skip copy protection:** the question from the printed manual is now skipped. You can bring it back in the settings.
- **Fix original bugs:** an optional switch, described below. It is off at first.
- The window that asks for your copy of the game has a new look and clearer texts.

### Bugs of the original game, fixed with "Fix original bugs"

These change how the game plays, so they are only fixed if you turn on the switch under F1, Extras.

| | In the original | With the fix |
|---|---|---|
| **Elephants** | Units that have never met elephants should panic when elephants attack them. Because of a mistake, they never do | They can panic and flee, depending on their morale. The commander stands firm |
| **Ramming** | Ramming a ship at very low speed can repair it, or sink it at once | It does no damage |
| **Reconquered allies** | If an ally rebels and you conquer the province, the old agreement still counts. Raising its tribute costs you reputation every turn | A conquered province has no agreement |
| **Gladiators** | If you back out of the training menu, that gladiator is never offered again. At the second choice, you also lose the talents you paid for the first | You get both back |
| **Attacking units** | Units that charge the nearest enemy often set off in the wrong direction | They go along the longer side first, as intended |

### Crashes and freezes of the original game, always fixed

These were already fixed in v0.1.0-alpha, but not listed there. They do not depend on the switch.

- Clicking between two gladiators froze the game.
- An invading army too small to fill one ship crashed the game.
- Reinforcing a legion that had no men left crashed the game if no recruits joined.
- A fourth lap in the chariot race drew random memory as the lap counter.
- With more than four random armies on the map, the game changed a random part of its memory.
- When many chariots touched at once, the game could change the number of laps driven.
- Without a mouse, moving the pointer during a pause could make the pause end early or last far too long.
- If a map or picture could not be loaded, the game could crash or draw random memory.
- A damaged song froze the game.

### Fixed in the port

- Starting the game again right after closing it did nothing.

### Known limits

- It has only been tested on one PC, with 64-bit Windows 10, and mostly by scripts. Nobody has played a full campaign by hand yet.
- The music for a Roland MT-32 has not been tested on a real one.
- The program is not signed, so Windows may show a warning the first time you run it.

## v0.1.0-alpha

The first version: the whole game, running natively on Windows.
