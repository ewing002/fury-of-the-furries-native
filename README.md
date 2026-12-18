# OpenFury - a native C++/SDL2 port of Fury of the Furries

A faithful native port of the 1993 DOS game *Fury of the Furries* for Windows and Android. It does not emulate x86, DOS or the Sound Blaster: the game logic was reverse engineered from the original executable and re-implemented, and it reads the original game files.

**Game data is not included.** You need the original game's files (the `DAT`, `DEC`, `KMD`, `PIC`, `SND` and `SPR` folders and `INTRO.DAT`). The launcher imports them from your own copy (the game's folder or a `.zip` of it, on Windows and Android alike); they can also be put next to the executable, set with `gamedir=<folder>` in `fury.ini`, or passed as the first command-line argument.

## Download

Ready-made builds are on the [Releases](https://github.com/ewing002/fury-of-the-furries-native/releases) page (without game data):

- **Windows:** unzip and start `fury.exe`; the launcher opens, import the game's files on its **Game files** page.
- **Android:** install the APK (debug-signed, allow installing from unknown sources). Copy the original game folder (or a `.zip` of it) to the phone, then use **Import from a folder** / **Import from a .zip** on the launcher's **Game files** page; the files are copied into the app's own storage. No storage permission is needed.

## Building

- **Windows:** `native\build.bat` (MinGW-w64 g++ with SDL2). `fury.exe` opens the launcher; `fury.exe --play` starts the game directly (`--benchmark`, `--tune <fps>` too).
- **Android:** `native/android/build_native.sh` (NDK r27, SDL2 2.30 source) and then `native/android/build_apk.sh` (builds and signs an APK without Gradle). By default the game files from `GAME=<folder>` are packed into the APK for private use; `NODATA=1` builds the distributable APK without them.
- **Version number:** `native/src/version.hpp` (read by the PC launcher and by `build_apk.sh`).
- **Pictures:** the OpenFury logo, the icon and the launcher background are drawn from code by `native/tools/make_art.py` (Pillow) into `native/art`; nothing of the original game's artwork is used.

## Features

- Original levels, physics, entities, ropes, water, bonus levels, enemies and all four furry types, checked against a DOS emulator oracle (two of the three built-in demos match the original frame by frame, the third up to frame 883).
- The original menus, world map, cutscenes, demos and the original intro (`INTRO.DAT`), AdLib music (KMD player with Nuked-OPL3) and sound effects.
- Launcher on Windows and Android (one exe; pages Display, Sound, Keyboard, Controller, Game, Language, Game files): window / fullscreen, resolution, aspect ratio (4:3, 8:5, integer scale, fill, 16:9 and 21:9 widescreen without stretching), scaling filters (nearest, sharp bilinear, bilinear, bicubic), screen effects (scanlines, CRT, curved CRT with adjustable strength and curvature), sound and music volume, key and controller remapping, auto start, benchmark, target FPS with automatic tuning, an **Original** button that switches every addition off, game file import, and `manual.html` (English and Hungarian).
- Languages: the launcher and the game's texts come from UTF-8 files (`native/lang/<code>.txt`, `native/lang/game/<code>.txt`); English and Hungarian are included, German, French, Spanish and Italian use the game's own original translations, and new languages can be added from the launcher. The port puts the accents over the game font's letters.
- Android: touch controls (8-way pad, fire, jump, menu) that can be moved, resized and hidden, and a drop-down settings menu during the game.

Keys: arrows / WASD, Space or Up = jump, F / Ctrl / Enter = fire, Down = change furry, Esc = menu, M = sound, F11 or Alt+Enter = fullscreen, Ctrl+F11 = FPS, F12 = screenshot, Insert / Delete = filter, Home / End = effect, Page Up / Page Down = effect strength (Shift: curvature), Ctrl+Up / Down = volume.

## Repository layout

| Path | Content |
|---|---|
| `native/src` | The game (C++17, header-based): `main.cpp`, `game.hpp`, `entities.hpp`, `rope.inc`, `frontend.hpp`, `intro.hpp`, `video.hpp`, `audio.hpp`, `kmd.hpp`, `data.hpp` |
| `native/src/launcher.c`, `native/src/port` | The PC launcher (Win32/GDI) and the shared port code: languages, on-screen messages, CRT effects, bicubic filter, touch button drawing |
| `native/android` | Android project (CMake, manifest, launcher / game activities, build scripts) |
| `native/lang`, `native/docs`, `native/art` | Language files, the manual, the drawn icon and launcher background |
| `native/tools` | Helper scripts (demo oracle comparison, INTRO.DAT tools, code generation) |
| `third_party/nuked-opl3` | Nuked-OPL3 (LGPL 2.1) |
| `NOTES.md` | The reverse-engineering log: file formats, physics, collision, entities, sprites, sound, intro |

Code comments reference addresses of the original executable in the form `segment:offset`.
