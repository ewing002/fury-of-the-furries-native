# Fury of the Furries - native C++/SDL2 port

A faithful native port of the 1993 DOS game *Fury of the Furries* for Windows and Android. It does not emulate x86, DOS or the Sound Blaster: the game logic was reverse engineered from the original executable and re-implemented, and it reads the original game files.

**Game data is not included.** You need the original game's files (the `DAT`, `DEC`, `KMD`, `PIC`, `SND` and `SPR` folders and `INTRO.DAT`). Put them next to the executable, or set `gamedir=<folder>` in `fury_settings.ini`, or pass the folder as the first command-line argument.

## Download

Ready-made builds are on the [Releases](https://github.com/ewing002/fury-of-the-furries-native/releases) page (without game data):

- **Windows:** unzip, copy the original game folders next to `fury.exe`, start `fury.exe`.
- **Android:** install the APK (debug-signed, allow installing from unknown sources). Copy the original game folders to the phone (for example to `Download/Fury`); on first start the app shows a **Select game folder** button, opens the system folder picker and copies the files into its own storage. No storage permission is needed.

## Building

- **Windows:** `native\build.bat` (MinGW-w64 g++ with SDL2). Run with `fury.exe [game folder] [level number]`.
- **Android:** `native/android/build_native.sh` (NDK r27, SDL2 2.30 source) and then `native/android/build_apk_manual.sh` (builds and signs an APK without Gradle). By default the game files from `GAME=<folder>` are packed into the APK for private use; `NODATA=1` builds the distributable APK without them.
- **Version number:** `native/src/version.hpp`.

## Features

- Original levels, physics, entities, ropes, water, bonus levels, enemies and all four furry types, checked against a DOS emulator oracle (two of the three built-in demos match the original frame by frame, the third up to frame 883).
- The original menus, world map, cutscenes, demos and the original intro (`INTRO.DAT`), AdLib music (KMD player with Nuked-OPL3) and sound effects.
- Launcher: window / fullscreen, resolution, aspect ratio (4:3, 8:5, integer scale, fill, 16:9 and 21:9 widescreen without stretching), filters (nearest, bilinear, sharp, scanlines, CRT, curved CRT with adjustable curvature), controller support.
- Android: touch controls (8-way pad, fire, jump, menu).

Keys: arrows / WASD, Space or Up = jump, F / Ctrl / Enter = fire, Down = change furry, Esc = menu, M = sound, F10 = next filter, F11 or Alt+Enter = fullscreen.

## Repository layout

| Path | Content |
|---|---|
| `native/src` | The game (C++17, header-based): `main.cpp`, `game.hpp`, `entities.hpp`, `rope.inc`, `frontend.hpp`, `intro.hpp`, `video.hpp`, `audio.hpp`, `kmd.hpp`, `data.hpp` |
| `native/android` | Android project (CMake, manifest, activity, build scripts) |
| `native/tools` | Helper scripts (demo oracle comparison, INTRO.DAT tools, code generation) |
| `third_party/nuked-opl3` | Nuked-OPL3 (LGPL 2.1) |
| `NOTES.md` | The reverse-engineering log: file formats, physics, collision, entities, sprites, sound, intro |

Code comments reference addresses of the original executable in the form `segment:offset`.
