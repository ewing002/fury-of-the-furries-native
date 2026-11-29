# Fury of the Furries - natív (C++/SDL2) újraimplementáció

Az 1993-as DOS-játék hű natív portja (Windows és Android). **A játékadatot nem tartalmazza**: az eredeti játék fájljait (DAT, DEC, KMD, PIC, SND, SPR mappák, INTRO.DAT) külön kell megszerezni, és az exe mellé (vagy a `fury_settings.ini` `gamedir=` sorában megadott mappába) kell tenni.

- Windows: `nativeuild.bat` (MinGW-w64 + SDL2), indítás: `fury.exe [játékmappa] [pályaszám]`.
- Android: `native/android/build_native.sh`, majd `build_apk_manual.sh` (NDK r27, SDL2 2.30 forrás).
- Verzió: `native/src/version.hpp`. Részletes napló: `NOTES.md`. Nuked-OPL3: `third_party/nuked-opl3` (LGPL 2.1).

---

# Fury of the Furries - visszafejtés és natív újraimplementáció

Minden jegyzet, eszköz és kód itt van: `D:\ai\workdir\Fury of the Furries\`. Az eredeti játék: `D:\ai\visszaforditasok\Fury of the Furries\` (csak olvasásra használjuk).

| Mappa | Tartalom |
|---|---|
| `NOTES.md` | A visszafejtés teljes naplója (fájlformátumok, fizika, ütközés, zónák, ellenségek, sprite-ok, hang) - 32 fejezet |
| `native\` | **Natív C++/SDL2 motor** - `build.bat` fordít, `run.bat [pálya]` indít |
| `port\` | Böngészős prototípus (`start.bat`), a szabályok gyors kipróbálásához |
| `tools\` | Python eszközök (konverterek, exportálók, Ghidra), `venv\` (unicorn/capstone) |
| `emu\` | Unicorn-alapú 16 bites DOS-emulátor a `FURY.EXE` dinamikus elemzéséhez (`probe*.py`) |
| `decomp\` | Ghidra-exportok (`fury_decomp.c`, `fury_asm.txt`) |
| `extracted\` | Kinyert képek, hangok, pályák (PNG/WAV/RAW) |

## Natív motor állapota
Kész: pályák rajzolása, képpontos ütközés, játékos-fizika (gravitáció, ugrás, pattanás, lejtő), gyűjthetők, veszély-/teleport-/szél-zónák, ellenőrzőpontok, kijárat, ellenségek útpont-mozgása és sprite-jai, játékos-lövés, hangeffektek (alapból némán, M), HUD.
Hiányzik: zene (KMD+OPL2), tolható ládák / kapcsolók / ketrecek / kulcsok (entitás-szkriptek), menü és pályaválasztó, animált csempék, pontos képkockaszám, a játékos állapotfüggő képkockái.

Billentyűk: nyilak/WASD, szóköz = ugrás, F = lövés, F1 = szilárd terület, PgUp/PgDn = pályaváltás, R = újraindítás, M = hang, Esc = kilépés.
