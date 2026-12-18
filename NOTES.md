# Fury of the Furries - port (reverse engineering) notes

Source: D:\ai\visszaforditasok\Fury of the Furries (read only, do not modify)

## File formats (survey 1)
- PIC/, SPR/, DEC/ *.LBM : standard IFF ILBM (FORM....ILBM, BMHD 320x200/700, CMAP) - Amiga origin, easy to decode
- SND/ *.IFF : standard AIFF (FORM....AIFF, COMM/INST) - 8-bit samples
- PIC/ANI.LBM : no FORM header, custom (look at later)
- KMD/ *.KMD : level data, custom, header 2-3 bytes size/parameter + tile table (still unknown)
- DAT/DATA*.BIN : 188 files, "byt4" header (all), custom compression/script - still unknown
- DAT/CDATA.BIN : 8373 bytes, collision/tile-attribute table (guess)
- LANG.DAT : texts/font per language, ENG/FRA/DEU/ESP/ITA in the DAT folder
- FURY.EXE : 16-bit real-mode MZ (580 KB), no DOS/4GW

## Tools
- Python is not installed (only the Store alias). No disassembler (Ghidra/ndisasm).

## Next steps
1. Install Python + Pillow, ILBM->PNG and AIFF->WAV converter
2. Decode the KMD and DATA*.BIN formats (+ FURY.EXE disassembly with Ghidra)
3. New engine: C++/SDL2 or Rust, level rendering only at first

## 2. Survey results
- Python 3.12 + Pillow available: %LOCALAPPDATA%\Programs\Python\Python312\python.exe
- tools/convert.py: ILBM->PNG, AIFF->WAV  (output: extracted\PIC|SPR|DEC|SND), 106/108 files OK
- SND/SAMPLE28.IFF is actually an ILBM image (extracted\SND\SAMPLE28_is_image.png)
- PIC/ANI.LBM raw 320x200 8-bit image, palette unknown (ANI_raw.png is only a guess)
- SPR*.LBM: sprite sheets (320 wide), mask sprites with white shapes, decoded correctly
- KMD header: [a][b][0x7f|0x78][c] + b-1 byte table (values <= a+1, probably decor/tile index), then data.
  The size is not a simple function of a*b -> the format has to be read from the FURY.EXE loader routine.
- DATA*.BIN: "byt4" + 16-bit fields (size/width?), compression unknown.
Next: Ghidra (download ~400MB + Java required) for the FURY.EXE loader/decompression routines.

## 3. Ghidra
- Ghidra 12.2 + JDK 25 (Temurin) installed; Ghidra: tools\ghidra-dl\ghidra_12.2_PUBLIC
- WARNING: the Claude app virtualizes AppData -> Ghidra throws an OSGi error. Fix: JAVA_TOOL_OPTIONS -Dapplication.settingsdir/cachedir (D:\ai\workdir\ghidra-settings, ghidra-cache), see tools\ghidra_import.bat
- ghidra-project\ : FURY.EXE imported+analyzed. tools\ghidra_export.bat -> decomp\fury_decomp.c (373 functions) and fury_asm.txt
- Next: look for loader/decompression routines ("byt4", .KMD/.BIN file-open strings, INT 21h ah=3Dh)

## 4. DAT/DATA*.BIN format (DECODED from the FURY.EXE 1000:1d4c.. routine, fury_decomp.c ~2740-3100)
- The file name is built at runtime: "dat\" + number + ".bin" (NN = level/room number).
- 4-byte tag: "byt4"(172 files) / "byte"(3) / "byt3"(3) / "byt1"(3) / "comp"(0 here, variant with 16-bit elements). Each tag performs different initialization after decompression (byt4: clearing the entity-slot tables, records of size 10x10x0x9e).
- Compression (tools\unrle.py): 16-bit LE counter n: 0 = end; n>32000 -> (n-32000)x repeat of the next byte; otherwise n literal bytes.
- ALL 188 files decompress flawlessly (each file ends exactly at the 0 counter). byt4 decompressed is almost always 25518 bytes (fixed-size record).
- Decompressed header (hypothesis, from data): u16 width, u16 height (e.g. 78x13, 46x21, 20x13), then width*height 2-byte cells (tile id + attribute). The remainder (~23 KB) is entity/enemy/object data - still unknown.
- Output: extracted\DAT\DATAnn.raw
- Next: clarify the tileset (DEC*.LBM tile size) and the meaning of the cells; find the KMD loader (0x3c create/0x3d open around 1000:1d4c, 1000:2f35).

## 5. Level rendering (CONFIRMED)
- DATAnn.raw: u16 w, u16 h, then w*h cells in ROW-MAJOR order, cell = 2 bytes (col,row) on the DECORxx.png sheet, 16x16 tiles (sheet 320x400 = 20x25 tiles). (0,0) = empty.
- tools\render.py <DATA number> <DECOR number> -> extracted\level_NN_decMM_r.png ; DATA01 + DECOR01 = recognizable desert/rock level (78x13 tiles).
- Still unknown: which DATA uses which DECOR sheet, background (sky), the remaining ~23 KB (entities), CDATA.BIN (collision), meaning of KMD (sound/music? 22 files, "KMD" = music module?), animated tiles.

## 6. Further findings
- KMD = music module (FURY.EXE contains a "kmd\*.kmd" list: desert, forest(foret), village, montagne, chateau, machine, intro2, fin...). Not level data!
- DAT\MESSAGES.ENG/FRA/DEU/ESP/ITA/FRE = text files ("TINIES II" - the game's working title), plain text.
- CDATA.BIN (8373 B), FDATA.BIN (600 B), SDATA.BIN (708 B): signed byte pairs (dx,dy) -> probably motion paths (enemies/jump/fall). NOT collision (my earlier guess seems wrong). Not proven.
- DEMO1-3.BIN: demo recording (keyboard playback?), GAMEDAT.BIN 20 bytes (0xe9 fill).
- The decompressed DATAnn.raw is a memory image (file offset = memory offset in the loader segment): 0: map (w,h,cells), 2032..7962 zeros (for DATA01; the buffer behind the map), from ~7962 158-byte (0x9e) records (entity-like, with ffff fields). The loader clears 10x10 records of size 0x9e from 0x5cfe -> this is the runtime entity table.
- Still missing: collision, entity record fields, DECOR assignment (the DATA files do not clearly carry it), physics, AI -> these require line-by-line reading of the FURY.EXE game-logic routines (373 functions, 16-bit, unnamed).

## 7. Engine structure (while reading)
- FURY.EXE: hand-written assembly, ~370 functions according to Ghidra, code segments: 1000 (243 funcs), 89fa (87), 9c1f (24), 8dd3 (16), 2353 (data+self-modifying code: 0x9090 NOP patching).
- Global flags, no parameter passing: input (keyboard/joystick port 0x201) -> [0x1f91..0x1f97] directions, [0x26e8] fire; 1000:4302 collects it, 1000:43bf is the joystick reader.
- EMS (INT 67h) paging + sound far calls (9000:cb5a) -> the port cannot be 1:1, behavior must be replicated instead.
- tools\allmaps.py: renders every level (extracted\levels\*.png, levels_index.txt) - DECOR sheet selection is heuristic, UNRELIABLE (level_005 garbled) -> the level->sheet assignment must be read from code/table.

## 8. DYNAMIC ANALYSIS (emu\run.py) + the level memory map
- emu\run.py: Unicorn-based 16-bit DOS emulator for FURY.EXE (venv: tools\venv, unicorn+capstone). Stubbed INT 21h (files), 10h, 16h, 67h (no EMS), ports 0x3da/0x201/0x60, timer IRQ (INT 8) injection per slice, old vector = IRET stub (f000:0). Runs through the intro up to the demo (demo1.bin, data53.bin, spr, decor06).
  Usage: cd emu; ..\tools\venv\Scripts\python.exe run.py <max instructions>
  Memory-write watcher: Emu(watch={linear address: label}) -> prints who wrote it (cs:ip).
- LEVEL MEMORY MAP: according to the loader (1000:1f26) the decompressed DATAnn (25518 = 0x63ae bytes) is copied to offset 0x5595 of the DS (0x2907) segment. => raw offset X = DS:(0x5595+X), i.e. Ghidra DS offset − 0x5595 = field in the level file.
- E.g. [0x74ad] = raw[7960] (u16) = WORLD INDEX 0..9 -> DECOR = index+1 (1000:1c6b), music (08be), sound/misc (f88f). Value 0..9 in all 188 files. 0x74af = raw[7962] = start of the entity records (SI=0x74af in many routines).
- tools\allmaps.py now uses the correct DECOR: extracted\levels\level_NNN.png -- VERIFIED (level_053: factory level flawless, including the background).

## 9. Emulator status / to-do
- emu\run.py in fast mode (debug=False) ~7M instructions/s; by 300M instructions the demo (data53) loads, but level play does not start yet: sampling shows ~87% of the time is spent in the 1000:fb04-fb29 timer-sync loop (17a counter mod 0x72 == 0x6d). Suspicion: the PIT reprogramming/timer model or the missing keyboard IRQ (INT 9 / port 0x60) blocks the demo/menu from advancing.
- To-do: INT 9 injection (keyboard), PIT (port 0x40/0x43) modeling, then identify the map-reader routines (collision) with probe1.py.
- Android: the final C++/SDL2 reimplementation can also be built for Android (SDL2 supports it); until then a DOSBox-based solution (Magic DOSBox, DOSBox Pure) or js-dos in a browser can be used.

## 10. Emulator fixes + first gameplay findings
- Emulator bugs fixed: (1) the timer IRQ never saw IF=1 within a slice round (CLI/STI aliasing of the sync loop) -> single-step until IF=1; (2) Unicorn native crash due to self-modifying code -> mu.ctl_flush_tb() after every slice (slower: ~0.7M instructions/s). Now the demos (demo1,demo2: data53, data36...) run through 400M instructions. Run: emu\probe6.py <instructions>, map readers: emu\probe1.py.
- INT 0 (divide error) occurs at 1000:70de (IDIV BX, BX=0 - 70c0 vector-length routine) - may be an emulation discrepancy, keep an eye on it.
- ENTITY TABLE: DS:0x7613 .. 0xb803, 10 records, stride 0x698 (=1688 B) -> level-file raw offset 0x7613-0x5595 = from 8318. Fields (within a record): +0x00 byte (direction/type flag), +0x01 byte, +0x0c word (state: 0=inactive, 1..3 active), +0x48/+0x4a (x,y top-left?), +0x4c/+0x4e (x,y for the other direction), +0x56 word = frame index; the frame records start at record +0xb2, every 0x9e (158) bytes: [0]=x0 (−1 = none), [2]=y0, [4]=x1, [6]=y1 (bounding box).
- PLAYER-ENEMY COLLISION: 1000:757b (byte[SI]==0 branch) and 1000:75eb (byte[SI]==1 branch): the player's (DS:0x21ef, DS:0x21f1) position is compared with the record's bounding box -> AL=1 on a hit. This must be ported.
- Further map readers (tile collision/rendering candidates): 1000:0ef1, 1000:1433, 1000:f7d3, 1000:236d(init), 1000:f851.
- Next: analyze 0ef1/1433/f7d3 (tile collision?), player physics (writers of the 0x21ef/0x21f1 movement routine), enemy movement (CDATA/FDATA paths).

## 11. MAP ROW LENGTH = 78 (fixed!)
- The map buffer is a fixed 78 (0x4e) cells wide (1000:5cb2: index = y*0x4e + x, base DS:0x5599, 2 bytes/cell); the header w,h is only the level's real size. Max 78x51 = 3978 cells = raw[4..7960). The earlier render (stride=w) was wrong for levels not 78 wide; tools\allmaps.py fixed (extracted\levels\*). level_050 (46x21, ice) verified.
- 1000:5c91 = tile renderer: cell(a,b) -> (col,row) on the DECOR sheet (16x16).
- 1000:0dd9 (+0ef1...) is NOT tile collision: it checks the enemies' (DS:0x74d3) line pixel by pixel in the VGA planes (segments 4092/4892/5092/5892) for a color index ([0xb8e9]).
- Tile-collision candidates: 1000:f7d3 (7500 reads), 1000:5ebe, 1000:0abf (to be analyzed).

## 12. GAMEPLAY RULES (read from code)
- Tile identifier = the cell's 2 bytes: AL = column, AH = row on the DECOR sheet (the cell content is the tile itself).
- COLLECTIBLES (1000:5eab, cell at tile coordinate [0x2188],[0x218a]): AL==0 and AH==1 = COIN (replaced with the empty tile [0x518d]; counter [0x1837]++, at 100 coins +1 life ([0x1ef7], max 99) and [0xc]=1; sound 2); AH==3 = bonus (score [0xb8eb] += 900 (0x384)); AH==2 = extra life (lives [0x1ef7]++, max 99). Other cell: no pickup.
- COLLISION (1000:f78e "is the pixel at (x=[0x21ef], y=[0x21f1]) solid?" -> AL=1 solid, 0 free): out of bounds: x<0, y<0, x>=[0x2194] -> solid; y>=[0x2198] -> free (falling). Tile rules (AL=column, AH=row): AH==3: AL<=4 -> free, otherwise pixel test; AL==0: AH==0 -> pixel test, AH 1..6 -> free, AH>6 -> pixel test; AL==1: AH 4..6 -> free, otherwise pixel test; everything else: pixel test.
- PIXEL TEST: the 4-bit color c of the tile pixel (DECOR sheet): c==0 -> SOLID; c 1..7 -> free; c>=8: free if c < [0x74b3] (raw[7966], byte), otherwise solid. (The (0,0) tile is entirely color 7 = transparent "sky" -> an empty cell is free.)
- Screen/helpers: [0x2194]/[0x2198] = level width/height in pixels; [0x2196] = screen row length in bytes.

## 13. Level header fields and collision check
- raw[7960] u16 = world (DECOR=+1); raw[7962] u16, raw[7964] u16 = PLAYER START POSITION (x,y in pixels; DATA01: 48,144 - on the left ground, verified); raw[7966] byte = solidity threshold (9..13); raw[7968..] = (x,y,type) triple records (exit/checkpoint? - to be analyzed).
- tools\solidmap.py <n> -> extracted\solid_NN.png: using the extracted rules, solid pixels in red, start point in green. solid_01: ground, floating blocks, pedestals are solid, columns/background are free -> the rules are plausible.

## 14. PLAYER PHYSICS (partial, 1000:77fe and around)
- State structure (DS): position in pixels [0x2078]=x, [0x207a]=y; fixed-point [0x2070]=x, [0x2072]=y (pixel<<5, i.e. 1/32 pixel); velocity vx=[0x2060], vy=[0x2062] (1/32 px/frame); [0x2064] = copy of vy/jump helper, [0x2090] = animation/jump step.
- Input flags (collected by 1000:4302): [0x1f91]=left, [0x1f93]=right, [0x1f95]=up/jump, [0x1f97]=down; [0x26e8]=fire.
- 1000:77fe (velocity update, if [0x209a]==0): if not "on ground" ([0x206e]!=1) -> vy += 8 (gravity). Right: vx += 9, left: vx -= 9 (on a slope [0x557d]!=0 -> ∓6 correction). Jump: [0x1f95]==1 and [0x206e]==1 -> vy = -(|vy|) ... vy -= 0x5a (90) (if [0x140e]!=0: vy = -0xba); on a slope +0x43.
  Damping: vx,vy,[0x208a] *= BX/100, BX=0x62 (98%), on ground ([0x206e]!=0) 0x5f (95%), on a slope 0x62. If on ground and |vy|<0x20 -> vy=0.
  Limits: vy ∈ [-0xb0, +0xd0], vx ∈ [-0xd0, +0xd0] (except [0x558b]==1 -> vy is not limited).
- 1000:77b1 (slope check): is the point (x>>5, (y>>5)+8) solid? if so: x+1 free -> vx += 6; x-1 free -> vx -= 6.
- 1000:5733: vertical downward scan (column from x=63, y increasing) - ~10000 calls/demo: ground search/shadow.
- 1000:7045-7091: moving platform carries the player (record +0x48/+0x4c, +0x4a/+0x4e difference -> [0x2078]/[0x2070] += difference (<<5)).
- Still missing: position integration (vx,vy -> [0x2070/72]) and the order of horizontal/vertical collision resolution, state machine ([0x1fb9] state code, [0x1fbf], [0x1875]).

## 15. COLLISION RESOLUTION AND POSITION (emu\probe8.py: who writes [2070/72/60/62/6e])
- The player is a ~16 px wide BALL-like creature with an 8 px radius: it checks the ground at +8 px below the center (f78e).
- 1000:5733 / 5712 / 5828: setting the GROUND FLAG [0x206e]: tests points x, x+1, x+2 ... along the foot row (y>>5)+8 with f78e; 5828 -> [206e]=1 (on ground), 5712 -> 0.
- 1000:7e00 VERTICAL RESOLUTION (if vy>=0, falling): checks the ground with 5712; if it penetrated: y_fix = (((y_fix>>5)-1)<<5)+0x10 (1 px upward to the half-pixel center, repeats while not free), then BOUNCE: vy = -vy (if positive) * 80/100 (restitution 0.8); [0x557f/0x5581] side-contact flags.
- 1000:7ee1.. HORIZONTAL RESOLUTION: 81ff = push-out distance (max [18ab]=8 px) in the [18af],[18b1] direction (1,0 / -1,0 / ...), after a hit x_fix = ((x_fix>>5) ± push)<<5 + 0x10, vx = -vx*80/100 (0.8x rebound off walls too).
- 1000:81ff: "how deep is the penetration" meter: steps with f78e in the given direction for max [18ab] pixels.
- The fixed-point position pixel center = (pixel<<5)+0x10 (i.e. half a pixel): x_px = x_fix>>5.
- Moving platform (1000:7045), pushable block (1000:3d8b, entity @0x204f), launch/throw (1000:ce6d: angle [0x2066], sin/cos tables d25e/d27f, vx=cos*..., 0x280=640 scale) are separate routines.
- Not found yet: the exact location of the vx,vy -> x_fix,y_fix integration (probably 1000:79c6/7a..., the "fx 79f0 / fy 79fa" writers, or the 8062/807d vertical branch), and the state machine.

## 16. POSITION INTEGRATION = 1000:79c6 (FOUND)
- If the state [0x1fb9] <= 5 (alive/normal): x_fix += vx ([0x2060]); y_fix += vy ([0x2062]) (per frame, no dt); [0x208a] += [0x2088]; [0x2068] = [0x2066] + [0x208a] (the last three are rotation/angle-like helper values).
- If vy != 0: done (vertical resolution happens on the 7e00 branch). If vy == 0 and the old position (x, y+8) is solid (was standing on ground): SLOPE FOLLOWING: scans downward at the new x (y+8, y+9, ... y+15, 8 probes); at the first free point it moves k px down (y_fix += 0x20*k), so it sticks to the ground going down a slope; if all 8 are solid (steep incline), side probes (x±1..3 at the old point); if solid there: vy = |vx|, y_fix += |vx|.
- Summary frame order (player): input -> 77fe velocity (gravity/acceleration/jump/damping/limits) -> 79c6 integration + slope following -> 7e00 vertical resolution+bounce -> horizontal resolution+bounce (7ee1..) -> 5733 ground flag -> 5eab collectibles -> 757b/75eb enemy hit.

## 17. GAME STATE [0x1fb9] (partial; ✔ = directly from code, ? = inference)
- 0 = initial state (1000:6d6e, after level load) ✔; 6 = level start/entry (1000:68c5) ✔; <=5 = normal play (physics runs only then: 77fe/79c6 `[1fb9] <= 5`) ✔; 0xa = death animation (4a20/696f, collision) ?; 0xb = falling off the bottom of the level (6623: (y>>5)-7 >= [0x2198]) ✔; 0xc = [0xb8eb]==0 AND state==5 -> "expired" (2839); [0xb8eb] is probably a TIME/ENERGY counter (the row-3 bonus tile adds +900: TIME BONUS?) ?; 0xd (2846), 0xe (69a2), 0x10 (4d8d), 0x11 (4cb9) = further end/transition states (level end, game over) ?
- [0x21ed] = 0x3f (63) before every death/transition: fade/wait counter ✔. [0x1fbf], [0x1fc1], [0x1875] = further state flags (animation running / input disabled) ?.
- State-changing functions: 2825, 49a4, 4c87, 4d4e, 65f8 (in 4 places), e1f6 (8 INCs: the state stepper).
- To-do: line-by-line reading of 1000:65f8 (586 instructions, main level state machine) and 1000:e1f6; damage/lives: [0x1ef7] (lives), [0xc] byte (life-pickup flag).

## 18. 1000:65f8 = PER-FRAME WORLD INTERACTION (✔ from code)
- Player bounding box: top-left (x=[0x5591], y=[0x5593]) in pixels, size 16x16 (+0xf). ([0x2078/7a] is the center; [5591/93] = the box corner.)
- Only if [1fb9] <= 5 and the entity@0x204f +0xc byte != 0 (player alive). Order:
  1. FALL: (y_fix>>5)-7 >= [0x2198] (level height px) -> call 54ff, state [1fb9]=0xb, [21ed]=0x3f.
  2. 5 rectangles DS:0x754b..0x7573 (8-byte record: x0,y0,x1,y1 u16 = pixel) = LEVEL FILE raw[8118..8158): if the player box intersects -> [1fbf]=4 (presumably EXIT/goal zone), [1efb]=y1 saved.
  3. 20 rectangles DS:0x7573..0x7613 = raw[8158..8318) (8 bytes/record, -1 in the first field = none): intersection -> [1fbf]=1 (DAMAGE/deadly zone: spikes, water...) and if [208c]/[208e]!=0 then [208c]=3.
  4. 8 projectiles/moving hazards DS:0x51bb..0x521b (12 bytes/record; [+8]>0 active; position/4+3 tolerance ±9 px) hit -> [+8]=-1 (consumed), [1fbf]=1.
  5. ENTITY TABLE (DS:0x7613..0xb803, 10 entries, stride 0x698): active ([+0xc] 1..3), [+1] byte flag nonzero, [+0x34]!=0; vulnerability depends on the player's direction ([0x558d]: 1..4): [+1] bits 2/8/4/1 required (1=up? 2=down? ...) -> box intersection with the frame box ([+0xb2 + [+0x56]*0x9e]) and the [+0x48],[+0x4a] position -> pixel collision with f78e (6805).. (continuation: 1000:6808+ not read).
- Level-file map extended: raw[7960] world; [7962..7966] start pos+threshold; raw[7968..8118) = ? (probably more records: checkpoints/ collectible list); raw[8118..8158) = 5 goal zones; raw[8158..8318) = 20 hazard zones; raw[8318..) = 10 entities (0x698 B).
- [0x1fbf] = the player state flag: 1 = hurt/dying ✔, 4 = goal zone ✔ (assumption about the meaning).

## 19. DETAILED LEVEL-FILE MAP (raw offset = DS offset - 0x5595)
- 7960 u16 world | 7962,7964 u16 start x,y (px) | 7966 byte solidity threshold
- 7968..7998: 5 PORTAL/DOOR records (6 bytes: x, y, target; DS 0x74b5..0x74d3; the 16x16 player box intersects the (x..x+15?, y) point): if target bit15=0: NEW LEVEL/TRANSITION: [0x558f]=target, [1fb9]=6 (level load), vx=0; if bit15=1: ROOM CHANGE via [0x5373+idx] (512-byte "visited" flags): if not visited yet -> flag=1, [0x558f]=target&0x7fff, the start position (74af,74b1) = the associated saved point (DS 0xb923 table, -1 = none) or the player position aligned to 8 px (CHECKPOINT), if [BX(0xb937)]!=0 -> death animation [1fb9]=0xa ([558c]=1) otherwise [1fbf]=0xa. (Here [5225]!=0 -> [1fb9]=0xe.)
- 7998..8038: 5 records of 8 bytes (DS 0x74d3..): examined by the 1000:0dd9 pixel line (x,y,x_end,..): YELLOW/color-based lines (laser/rope?) - to be analyzed
- 8038..8118: 10 records of 8 bytes (DS 0x74fb..0x754b): handled by the 65f8 branch around 6a20 - to be analyzed
- 8118..8158: 5 goal zones | 8158..8318: 20 hazard zones | 8318..: 10 entities x 0x698.
- DATA01: portals (1208,136)->1, (1224,136)->1, (8,168)->0x8063 (at the left edge: bit15 -> room 0x63 = 99 - "back/start room"?).

## 20. MORE ZONE TYPES (1000:65f8 continued ✔)
- raw[8038..8078) = DS 0x74fb..0x7523: 5 TELEPORT zones (8 bytes: x, y, target_x, target_y; the player box contains the (x,y) point): [1fbf]=3; target = (target_x-8, target_y-8) -> [0x1f01],[0x1f03]; vx=vy=0 (the player is moved to the target). raw[8078..8118) (DS 0x7523..0x754b) = still unknown records.
- raw[25432..25482) = DS 0xb8ed..0xb91f: 5 WIND/CONVEYOR zones (10 bytes: x0,y0,x1,y1,flags): if the box intersects (and flags bit15=0): [21ae]=1 and velocity changes EVERY frame according to flags&7: 0: vy+=6 (down), 1: vx+=6 (right), 2: vy-=6 (up), 3: vx-=6 (left), 4/5/6/7: the same with 12 (strong). -> fan/air current/conveyor.
- raw[25218..25432): DS 0xb817..0xb8ed: three kinds of 8-byte zone groups -> [0x187d] = zone identifier (group0: 0..4, group1: 5+idx, group2: 10+idx, group3 0xb88f..: ...): probably switches/pickup items (if [187d]==-1, i.e. none active yet).
- End of level file: raw[25432..25518): wind zones; DS 0xb923.. (not in the file? the 0xb937/0xb923 tables are the exe's own data).

## 21. BROWSER PROTOTYPE (port\) - FIRST PLAYABLE PORT
- Files: port\index.html, port\game.js, port\data\ (levels.json = 166 levels, decorNN.png/.idx = sheets + 4-bit color indices). Export: tools\export_web.py. Launch: port\start.bat (local server http://127.0.0.1:8765), ?level=N in the URL.
- Implemented: tile rendering (row length 78), pixel collision (f78e), physics (77fe: gravity 8, acceleration 9, jump -90, damping 98/95%, limits), integration+slope following (79c6), bounce 0.8 (7e00 / horizontal), coin/life/bonus pickup, hazard/goal/teleport/portal zones, wind zones, fall death; dbg: solid area + zones visible. Touch buttons for Android (pointer:coarse).
- COORDINATE CONVENTION (experimentally verified): position X = the LEFT edge of the 16 px wide box, Y = the vertical CENTER of the box (ground probe y+8). The prototype's internal (cx,cy) = (X+8, Y). So the start point (48,144) on level 1 is in mid-air and falls ~24 px to the ground.
- Known discrepancies/gaps: sprite/animation (placeholder ball), enemies (entities), projectiles, switch/item zones, sound/music, exact frame rate (30 fps assumed), jump/state machine, the order of vertical/horizontal resolution is approximate (ground flag with a +9 px probe), level-change target (meaning of the portal target).

## 22. ENTITIES / ENEMIES (emu\probe9/10.py observation + level data)
- Max 10 entity slots per level (raw[8318 + i*0x698], record = 0x6c header + 10 sub-records of 0x9e). Header: +0 u8 TYPE (0/1/2), +1 u8 VULNERABILITY/DANGER mask (15 = enemy that kills from all sides, 0 = harmless), +8 u16 (20/30 for walkers, 0 for stationary ones), +0xa u16 (3 for walkers), +0xc u16 STATE (0=inactive, 1=active, 2-3=?), +0x10..0x16 / 0x18..0x1e activation rectangles (-1 = none), +0x48/+0x4a = x,y (top-left, px), +0x4c/+0x4e = previous x,y, +0x56 = current sub-record (frame) index, +0x6a = 1.
- SUB-RECORD (0x9e B, +0x6c + idx*0x9e): [0],[2] = x,y (sprite-sheet source/start pos), bbox (collision box) at +0x46..0x4c: DATA53 #3: (56,64)-(87,79) = 32x16 px.
- Activation (1000:2fc9, per frame): if [+0xc]!=1 and the player is inside the [+0x10] rectangle (or outside the [+0x18] one, or the condition on the [+0x20] entity is met) -> [+0xc]=1, position = sub-record[0..2], frame=0, counters 0.
- Frame rate: the emulated game logic takes ~330 000 instructions/frame (the emulator is slow; 364 frames / 120M instructions).
- MOVEMENT (DATA53, observed, per frame): #3,#7 (type 1, b1=15): WALKING ENEMY, 2 px/frame horizontally on the floor (y=160), turns around at a wall/edge; direction frame [+0x56]: 0 = left, 1 = right. #2 (type 0, b1=0): 3 px/frame horizontally moving object (platform/lift), turns back at a wall. #4 (type 1, b1=15): slow (−0.5 px/frame x, −0.2 px/frame y) enemy floating along a curved path, animation frame 3. #0,#1,#6,#8,#9: stationary (platform/object). The exact movement comes from the (+0x34.. +0x66) fields and the sub-record script - not fully decoded yet.
- The enemy hit (757b/75eb) uses the sub-record bbox; the enemy branch of 65f8 ([+1] bits depending on the player's direction: [558d] 1..4 -> bit 2,8,4,1) gives the kick/stomp rule.

## 23. ENEMY PROTOTYPE VERIFICATION
- port\game.js: walking enemy (type 1, +8 != 0): 2 px/frame, turns at a wall/edge (f78e test at the leading edge at y+bh/2 and on the ground at y+bh). Entity set from export_web.py (ents: i,type,b1,w8,x,y,bw,bh); dangerous (b1!=0) -> death; placeholder rectangles (red = dangerous, green = harmless).
- Verification against emulator observation (DATA53): #7 range emulator 96..312, prototype 96..310 -> MATCHES. #3 (720..554 in the emulator) turns back immediately in the prototype (it stands on the crates: the leading-edge test treats the crate tile as a wall) -> the walker's wall/edge test still needs refinement (probably a different point/height in the original 3b..3d routines: f78e calls of 1000:33bf/38af/3c06/3cbb).
- Next: line-by-line reading of the 33bf/38af/3c06/3cbb movement routines (entity movement) for the exact test points; rules for moving platforms (#2 kind: 3 px/frame) and curved path followers (#4).

## 24. ENTITY MOVEMENT DECODED (waypoints) ✔ verified with the emulator (DATA53)
- The sub-records' (0x6c + k*0x9e) [0],[2] = WAYPOINT (x,y px); for a moving entity sub-record0[4]==1 and the waypoints follow each other in order (the list ends at a -1 / (0,0) entry); the entity travels back and forth (ping-pong) between the waypoints in a straight line. DATA53: #3: 720<->552, #7: 312<->96, #2: 471<->49 (y=29), #4: 1200,144 -> 1167,157 -> 1155,159 ... (curved). Matches the emulator observation.
- Speed: observed 2 / 3 / 0.5 px/frame, sub-record [6] values 4 / 5 / 2 -> heuristic sp=[6]/2 (>=4) otherwise 0.5 (NOT a certain formula; the exact one should be looked for around 1000:33bf/4196/45c8).
- HEALTH: u8 [+8] = max health (HP), [+9] = current (on 2fc9 activation [+9]=[+8]); the player's projectiles (table DS:0x1ec5..0x1ef5, 4 x 12 bytes: x,y,..,[+8]=damage,[+0xa]) decrease it in 1000:2481: [+9] -= damage; <=0 -> state 2 (dying), score [+0xa] added to [0x5587]; [+4]!=0 -> state 0xa (blinking). HP 0 = invulnerable (e.g. #4).
- Pushable crate (type 0?): 1000:3b16/3c06/3cbb/3d8b: the player pushes it ([1f91]/[1f93]); 3c06: f78e + 757b test at the crate's left edge at points y+h/4, 2h/4, 3h/4 -> if free, x-1.
- port\game.js: waypoint ping-pong, touching a dangerous enemy kills. export_web.py: ents: wps, sp, hp.

## 25. SPRITES (enemies) ✔
- The entity sprite sheet: SPR{world+1:02d}B (DATA53: world 5 -> SPR06B; the emulator also loaded spr06b.lbm). The player's sheet: SPR00.
- Sub-record +0x46..+0x4c = the sprite source rectangle (x0,y0,x1,y1) on the sheet; MASK = the same rectangle directly BELOW (y + height): white = opaque, black = transparent. The other four rectangles (+0x4e.. +0x64: every 32 rows) are pre-shifted copies for planar mode (0..3 px horizontal shift) - not needed in a native engine.
- Current frame = the index of the waypoint source (i.e.): for the walker 0 = heading left (wp0->wp1), 1 = heading right.
- port\game.js: sprite() masked drawing with cache; export_web.py: ents.frames + data\sprNNb.png. Verified: the DATA53 mouse enemy (32x16) appears and moves correctly.
- Remaining: player sprite (SPR00 + animation tables), animated tiles, A variants of sprites (spr0NA), projectiles.

## 26. PLAYER SPRITE (SPR00) ✔ (partial)
- [0x2190] = the player's frame code = byte offset in planar sprite memory (80 bytes/row): code = block*0x500 + column*3, where block = 16-row band (y = block*16), column = 16 px wide frame (x = column*16); [0x2096]*3 is added (rotation/animation phase). Codes above 0x4ec0 come from the second half of the sheet (offset +0x2580; 1000:8318).
- SPR00.LBM: yellow 16x16 furball frames, the MASK 16 rows ABOVE the sprite (BELOW for entity sheets). Rolling (face-rotating) frames on block 14 (y=224), 12 columns (x=0..176); airborne variant on block 16 (y=256).
- Codes (1000:85f4..86f3): 0x4603 (block14,col1), 0x4618 (c8), 0x4615 (c7), 0x461b (c9), 0x4621 (c11), 0x4624 (c12), 0x53e1/0x53e4 (block16-17), 0x4ec0.. (block15+), 0x191b, 0x1e24, 0x2321, 0x3700, 0x500 ... = further poses (death, cheering, staring). The state->code mapping is not fully mapped yet.
- port\game.js: the player uses block 14, column = (x/4)%12 (rolling), block 16 when airborne (approximation).

## 27. SOUND (effects)
- The sound function is 1000:428f (AX = sound id 0..24; >=25 other branch); id n corresponds by load order to SAMPLE{n+1} (11127 Hz, 8 bit). Context-based mapping (call sites): 2 = collectible pickup (5eab), 8 = death animation (49a4), 1 = 4d4e (state 0x10), 12 = 4c87 (state 0x11), 9 = 65f8 in 4 places (hit/zone), 15/16/17 = launch routine (ce6d), 21 = projectile hit (2481, 45c8), 22 = 45c8, 24 = 2825 (time expired), 3 = 4a88, 4 = 5f5a, 5 = 4ace, 6 = 4db9, 7 = e539, 10 = 44ea, 11 = 399b, 14 = 5a36, 18 = 2428, 19 = 59b5, 20 = 191d, 0 = e1f6.
- Prototype: sfx(2) on pickup, sfx(8) on death (WAV: port\data\snd\SAMPLEnn.wav, the browser plays it after the first key press/click). Music (KMD) not yet: custom music module format.

## 28. PLAYER SHOOTING (1000:2428 spawn, 1000:2481 movement/hit) ✔ from code
- Projectile table DS:0x1ec5..0x1ef5: 4 x 12 bytes; free slot = x==-1. Spawn (2428): x=y=player (x_fix>>5), when facing left ([0x1861]==-1) x-16; [+8] = damage = [0x1897]; [+0xa] = vx = +7 / -7 (0xfff9) px/frame; sound 18 (0x12).
- Movement (2481): x += vx every frame; enemy hit: projectile (x,y) inside the box [+0x48]-16.. and [+0x4a]-7.. and within the record's frame box (bbox) -> [+9] -= damage; <=0 -> state 2, score; sound 21. Expiry: outside the screen window ([0x21a4]-16 .. +0x150=336 px, max level width-16), or the point (x+4,y+3), (x+8,y+4), (x+12,y+3) is solid (f78e) -> spark (191d) and the slot is freed (x=-2/-1).
- port\game.js: F / Ctrl / Enter / ● button: max 4 projectiles, 7 px/frame, disappears at a solid wall or after 168 px, 10 damage (the value of [0x1897] is not known yet!), HP 20 -> 2 hits (DATA53 #7 verified). Projectile sprite: placeholder white rectangle.

## 29. PORTALS = EXIT + CHECKPOINT (interpretation, verified in the prototype)
- Target field of the portal records: bit15 = 0 -> EXIT (target = the level's own number, e.g. DATA01 (1208,136),(1224,136)->1; at the right edge of the level, 2 adjacent points) -> level complete, [558f]=target, [1fb9]=6 (new level). bit15 = 1 -> CHECKPOINT (0x8063 etc. = identifier/index into the 512-byte "visited" flag table): on first touch the position aligned to 8 px (((x+4)&~7)-8) becomes the respawn point (74af,74b1) (1000:6937..).
- PIC\CHOOSE.LBM: probably the level-select map; the level order/branches come from [558f] and the select-screen logic (not decoded).
- port\game.js: exit -> the next level number (sequential in the prototype), checkpoint -> respawn there. Test: DATA01: cp (0,152), respawn (8,152); exit (1210,140) -> level 2.

## 30. MUSIC (.KMD) - first analysis
- KMD = tracker module with AdLib/OPL2 instruments: header [u8 number of patterns/instruments+1?][u8 order list length+1][0x7f][u8], then the order list (b-1 bytes, pattern numbers), padded with zeros up to 0x83; from 0x83 instrument records with text names ("shortbass", "bassdrum", "snaredrum", ...) + OPL2 operator registers (e.g. f0 f0 03 b6 00 01 04 00: attack/decay, sustain/release, waveform...). Then the patterns and the trailing parts of the file (zero padding around 26124).
- Playback requires: (1) decoding the pattern format, (2) a tracker player, (3) OPL2 emulation (e.g. Nuked-OPL / JS: opl.js). The game plays digital effects (AIFF) on SB and music on OPL.
- Status: NOT started; music should be done in the final native engine (SDL2 + embedded OPL emulator), not in the browser prototype.

## 31. NATIVE ENGINE (SDL2/C++) - first skeleton ✔ compiles and runs
- Location: native\ (src\data.hpp = data readers: ILBM, RLE, level; src\game.hpp = rules; src\main.cpp = SDL2 window/drawing). Build: native\build.bat (MinGW g++, SDL2 from msys64), run: native\run.bat [level]. Reads the original files directly (DAT\DATAnn.BIN RLE decompression, DEC\DECORnn.LBM, SPR\*.LBM) - no conversion.
- Keys: arrows/WASD move, space/up jump, F/Ctrl/Enter shoot, F1 solid area, PgUp/PgDn or [ ] change level, R restart, Esc quit.
- Headless check: `SDL_VIDEODRIVER=dummy fury.exe <folder> <level> <frames> <out.ppm>` runs N frames (right after the 40th), saves a PPM image and prints the player position.
- CHANGE compared to the JS prototype: movement is split per axis (horizontal movement+resolution first, then vertical) - so the player does not "climb up" onto the block at a wall (the old order jumped 50 px). The JS prototype does not contain this yet.
- Missing from the native engine: sound (AIFF -> SDL audio), HUD text (it is in the window title), music (KMD + OPL), pushable crates/solid entities, menu/level select, exact frame rate.

## 32. NATIVE ENGINE: SOUND + HUD
- src\audio.hpp: loading SND\SAMPLEnn.IFF (AIFF, 8 bit), 8-voice mixer (SDL callback, 22050 Hz S16). Events: pickup->2, death->8, shot->18, hit->21, kill->22. MUTED BY DEFAULT (at the user's request): M key = sound on/off.
- HUD: 3x5 bitmap digits in the top-left corner: C<coins> L<lives> (verified with headless image save).
- Remaining: music (KMD + OPL2), pushable crates/solid entities, menu/level select, wiring up more sounds.

## 33. ENTITY MOVEMENT EXACTLY (1000:3e6a) ✔ matching the emulator
- The entity record does NOT contain a script; behavior comes from the 10 sub-records (0x9e B) and the code. Sub-record fields: [0],[2] = waypoint (x,y); [4] = index of the NEXT sub-record (waypoint); [6] = speed; [8] (byte) = MOVEMENT TYPE; +0x46..0x4c = sprite rectangle. The current sub-record index is the record's +0x56 field (= also the displayed frame).
- Movement: the entity travels from the current sub-record's waypoint toward the waypoint of the sub-record pointed to by [4]; when the (x,y) matches there, that sub-record becomes the current one. next==own index and type<2 -> STATIONARY (non-moving objects). It looks like ping-pong when 0<->1 point to each other; a chained path (e.g. #4: 0->1->2->3...) loops.
- Speed ([6]=sp): sp<3: 1 px every (4-sp)th frame (timer [+0x50]: start 5, -1 per frame, moves when <2+sp, then 5); sp>=3: (sp-2) px/frame. (Observed 0.5 / 2 / 3 px/frame <-> [6] = 2 / 4 / 5.) For type 5 the step is x3.
- Movement type: 0 = per axis: first x, then y (snaps exactly by reducing the step); 1 and 5 = straight line toward the waypoint (direction table DS:0xc46f, 15a8 angle function); 2 = follows the player's y (y -> player_y-16), 3 = follows the player's x (x -> player_x-8), 4 = follows both (CHASER); followers move 'step' times 1 px per frame.
- Sprite = the current sub-record's rectangle (+ mask). Bounding box = its size.
- Native engine: native\src\game.hpp implements this; verification DATA53: #2 49..471, #3 552..720, #7 96..312, #4 (1057..1200, 131..159), the rest stationary = MATCHES the emulator observation (the speed formula is exact too).
- Open: what triggers switches/cages/doors (state [+0xc] 2..0xa and the activation rectangles +0x10..0x1e, +0x20 dependency), key mechanics, moving-platform solidity for the player (757b/75eb: type 0 / b1==0 entity: the player stands on it).

## 34. SOLID ENTITIES AND PLATFORM CARRYING
- Sub-record +0xa (byte) == 1 = SOLID entity (platform, crate, gate): 765b checks a point with the [DI+0xa]==1 condition based on the sprite box (+0x46..); 757b checks type 0 / danger 0 entities (pushable/colliding objects), 75eb the dangerous type 1, 76c9 any active entity (state 1..3), 7731 the moving platform (where [+0x48],[+0x4a] differs from the previous [+0x4c],[+0x4e]) -> 7045: passes the platform's displacement to the player standing on it.
- Statistics over all levels (sub-record0): solid (+0xa==1) = ~53 entities, almost all type 0 (danger 0); movement types: 0 per-axis (384+), 5 straight x3 (46), 1 straight (23), 3 horizontal follower (17), 4 two-axis follower (8), 2 vertical follower (2).
- Native engine: Game::entitySolid() is included in every pixel collision; the player standing on a solid entity (feet on top of the box) takes over its displacement (game.hpp). The box width is approximate (the code has x + (x1-x0) - 8, interpretation open).
- Remaining: pushable crates (3b16/3d8b), switch/cage state changes (+0xc), key, doors.

## 35. NEW MECHANIC DISCOVERED: SURFACE SWITCHING ([0x558d] orientation, [0x1875] state machine) - 1000:5f5a
- [0x558d] = the player's current ORIENTATION / "gravity direction" 1..4 (the entity vulnerability bits also depend on it: bit 2,8,4,1 <-> 1..4; the entity branch of 65f8). [0xb803],[0xb805],[0xb807],[0xb809] = 4 flags (0/1): in which direction there is a surface to stick to (the 4 "adjacent" slots; 1000:5f8c sums them and if exactly 1: only the corresponding orientation is valid).
- The 1000:5f5a state machine ([0x1875] = 0..5): when standing still ([2060]==[2062]==0, on ground, no animation/death) DOWN button ([1f97]) -> 490f pixel/surface test under the player's feet (x+7, y+16) -> [1875]=1, [1fbf]=5 -> on release 2 -> direction button (left [1f91]/right [1f93]) -> sound 4, [1879]=old orientation, [1875]=4 and stepping the orientation (4->3->2->1, checking the corresponding flag [b805],[b807],[b809]) = THE FURBALL CLIMBS ONTO THE WALL/CEILING ("climb/rotate"); state 3 (up/fire/down button, [1871]) = jump/release from the surface.
- Consequence for the port: the player does NOT only walk on the floor: the direction of the 'floor' changes according to the [558d] orientation (the physics/collision probes rotate too). The current native engine implements only the 'down' (1) orientation.
- Open: the exact meaning of 490f, the source of the 4 flags (b803..b809 = fields of the 11th entity slot's header?), rotating the physics per orientation (7e00 branches 8029 etc.), animations. This is the biggest game mechanic still missing.

## 36. [0x558d] = FURBALL TYPE (1..4) - CORRECTION to chapter 35 ✔
- NOT wall climbing: 1000:5f5a is the FURBALL TYPE SWITCH. The 4 furballs have different colors: f393/f40c sets VGA palette entry 5 (the body color) from the 2353:01e8 + type*3 RGB table (6-bit; the [0xb920] flag halves/doubles the brightness). The table is zero in the file and filled at runtime (I have not found its source yet) -> the colors in the native engine are a GUESS (yellow, red, green, blue).
- Types available per level: raw[25198..25205] 4 x u16 = [b803]=type 4, [b805]=type 3, [b807]=type 2, [b809]=type 1 (1 = available). Common: (1,1,1,1) 43 levels (all 4), (0,1,0,0)=type 3, (0,0,0,1)=type 1 only (e.g. levels 1 and 2) etc.
- Starting type (1000:edfe..ee63): the current one stays if available; otherwise the first available in the order 1,2,3,4. At the start of the game [558d]=1 (494c).
- Switching (5f5a): while standing (vx=vy=0, on ground, no animation/death/shot), DOWN button held + LEFT edge: sound 4, type -1 (4->3->2->1->4, available ones only); RIGHT edge: +1 (1->2->3->4->1). The [490f] zones (raw[7998..8038) and raw[25378..25418), 5+5 rectangles) forbid switching (if standing inside and the [b8e9] threshold does not allow it) - exact condition open.
- VALUABLE CONSEQUENCE: ONLY TYPE 4 CAN SHOOT (1000:45d8 `[558d]==4`, and checking the availability flag [b803]==1). For type 1 the FIRE button disables movement (7846: `[558d]==1 && [26e8]` -> skips horizontal acceleration = "stops/holds on"). The abilities of the other types (5a36 = type 2, 59b5 = type 1, ce9e/def8 = type 3, 89fa:007f/01dc.. etc.) are not decoded yet.
- Enemy vulnerability: bits (1,2,4,8) of the entity's danger byte <-> type (4,1,3,2) or by 1..4 (6768..6792): a given type is only hurt if the corresponding bit is set.
- Native engine: type switching (S/Down + Left/Right), shooting only with type 4, body color (guess) on palette index 5.

## 37. FURBALL TYPE ABILITIES (corrects the shooting claim of chapter 36) ✔ partial
- Type 1 (1000:59b5, condition [b809]==1): CHARGED SHOT: FIRE held -> [0x2205]=1, [0x1897]=0, sound 0x13; every frame [1897]++ (max 12); on release 2428 -> projectile (7 px/frame), damage = charge (0..12). While charging the player does not accelerate/jump (1000:7846: `[558d]==1 && [26e8]` -> skips the input block; gravity remains).
- Type 2 (1000:5a36, [b807]==1): DIGGER: on pressing FIRE sound 14 (0xe); target: left button -> (x-15,y), right -> (x+15,y), otherwise (x, y+15) (clamped to the bottom boundary); animation [2094]=0x55/0x54/0x53; on the target tile 5b16: if row(AH)>=3 or column(AL)==0 -> nothing; row==2 -> the tile disappears (0,0), [189f]=600 (regrow timer?), otherwise row+1 (cracking: 0->1->2->disappears); 5b56 redraws it.
- Type 3 (1000:ce6d, [b805]==1): LAUNCH / GRAB: on pressing FIRE, if standing on ground and at point (x+9 or x-9, y) there is a 765b solid entity whose sub-record +6 field is 0 -> GRABS ON ([208e]=1, [2078/7a]=the entity's point, sound 0x11); otherwise (d080..d1fd) PARABOLIC LAUNCH according to press/angle ([2066] angle with the left/right button, sin/cos table d25e/d27f, [2064] force, sound 0x10/0x0f). Not decoded in detail.
- Type 4 (1000:45c8, [b803]==1, [26e8]==1, no state disturbance): weapon entity pool (DS:0xc445 list, records +0xc==0 = free; dbde call; sound 0x16/0x15; launch point tables 0x1c97..0x1cb7 depending on the [2094] animation frame). Probably a fireball/thrown object. Not decoded.
- Native engine: type 1 charged shot, type 2 digging, type 3 hook (ch. 39), type 4 flame (ch. 40) implemented.

## 38. QUALITY CHECK (native engine, all 166 levels, 300 frames/level)
- Run: every level loads, no crash. On 30 levels the player died within 300 frames (seems expected: enemies/hazards near the start point, the bot does not move); on 2 levels (12, 46) a bug: the player flew out at the top edge of the level (y<0) (everything out of bounds is 'solid' -> the horizontal push-out loop kicked 16x32 fixed-point units) and the negative tile indices generated 'pickups'.
- Fix: the player's center stays inside the level (x: 8..w*16-8, y>=8); 12 and 46 OK. The start point of level 12 is (0,0): the player drops in from the top-left corner. At the bottom of level 12 there are 1 px high UPWARD wind zones (flags=10 -> direction 2): they blow the player out of the pits.
- Note: the initial value of the [0x558d] type and the level-start animation (state 6) are not in the engine yet.

## 39. TYPE 3: HOOK / PENDULUM (1000:ce6d, 7092, 70f0, 7149, 79c6) ✔ implemented natively
- States: [208c] 0 none, 1 = pendulum (hook attached), 3 = end; [208e]=1 side "rope" to a stationary solid entity. Start: type 3, [b805]==1, FIRE EDGE ([2205] latch), [209a]<2.
- Side grab (cef5..d067): if standing on ground ([206e]==1) and at point (x+9 | x-9, y) there is a solid entity whose current sub-record +6 (speed) == 0: [208e]=1, sound 0x11. While FIRE is held the player's x stays within ±16 px of the anchor (6e14), and if |y - anchor y| > 4 or FIRE is released: lets go.
- Otherwise a vertical RAY from the player's point: y-- per pixel while f78e is solid; LEFT/RIGHT held: also x∓1 (diagonal), after 70 px height it switches to straight (restarts); 100 px or level edge -> miss (sound 0x0f). Hit: sound 0x10, [208c]=1.
- Pendulum parameters (d080): radius [2064]=[2090]=max(10, ceil(dist)); initial angle [2066]=0, left: +0x1680, right: -0x1680 (half degree * 64 units; 0x5a00 = 180°; the angle is normalized to ±0x5a00); initial angular velocity [208a]=[2088] = (vy*dx - vx*dy)*360/r² (dx,dy = anchor - player; the tangential component of the instantaneous velocity).
- Tables: d25e(a)=640*sin(a/2°), d27f(a)=640*cos(a/2°) (a = angle>>6, DS:c4ff / ca9f, 720 words; d27f is the negation of ca9f). Position (70f0): x = anchor*32 + r*sin/20, y = anchor*32 + r*cos/20 (angle 0 = BELOW the anchor).
- Per frame (5552..5584): 77fe forces (gravity, left/right acceleration, 98% damping; the angular velocity also x0.98 (0.95 on ground)) -> 7092: the tangential component of the velocity vector is added to the angular velocity ([2088]), velocity is zeroed -> 79c6: [208a]+=[2088], [2068]=[2066]+[208a] -> 70f0 position from the angle -> 7b50 wall collision -> 7149: if the position deviated due to collision: [208a] = -0.8*[208a] and step back to the old angle; otherwise [2066]=[2068]. UP button: radius-- (min 10), DOWN: radius++ (max 100).
- Release (FIRE up, or the anchor is no longer solid; d1b1): v = [208a]*r/232; vx = v*cos/640, vy = -v*sin/640 (1/32 px/frame) -> free fall/launch.
- NOT adopted: the rope node list ([0x1412..], the rope wrapping around corners: c7c1/cca6/cc14), pendulum hooked to a moving entity (6e5a, 71ec), hook animation ([2094]).
- Native engine: `fireHook`, `swingStep` (game.hpp), rope line in main.cpp; headless test: `FURY_HOOK=<release frame> fury.exe <dir> <level> <frames> <ppm>` (level 10). The pendulum damps out and stops, release shoots in the tangential direction.

## 40. TYPE 4: BUBBLE STREAM (according to the user it is bubbles, not fire: upward-accelerating particles) (1000:45c8 spawn, 4772 update, 490f zone test) ✔ implemented natively
- Condition: type 4, [b803]==1, FIRE held ([26e8]), normal state. Every frame a new particle goes from the DS:0xc445 pointer list into a free record (+0xc==0); sound 0x16 (the [13f4] countdown every 5..8 frames).
- Particle record: +0/+2 pixel x/y, +0x13/+0x15 half-pixel x/y (the player's point*2), +0xf/+0x11 velocity. Initial velocity = direction table (depends on the [2094] animation frame: 1c97..1cb7: (0,0), (0,-17) up, (25,0) right, (-25,0) left, (0,17) down, diagonals (±15,±15)) + random -5..5 value from the c41b table (0x9c terminator).
- Per frame: vy -= 1 (accelerates upward), vx decreases toward 0 by 1, position += velocity, pixel = half-pixel>>1. f78e solid -> the particle dies (state 3). No lifetime: ends at the top of the level (y<0 = solid) or in a wall.
- Enemy hit (47d1..48dc): if the entity +8 (hp flag) != 0, its state is 1..3 and the particle is in the [x-3 .. x+width-9] x [y-3 .. y+height] box: sound 0x15, +9 (health)--, 0 -> state 2 (dies); +4 != 0 -> blinking (state 0xa). A hit in the 490f rect list ([74d3..]) gives +5 points ([1eaf]).
- Native engine: `flames` (game.hpp), 1 damage/particle, max 24 particles (the list size is unknown), direction from the UP/DOWN/left/right buttons (the original uses the animation frame); test: `FURY_FLAME=1 fury.exe <dir> <level> <frames> <ppm>`. I use the first 40 bytes of the c41b table cyclically.

## 41. DANGER BITS AND WINDOWLESS TEST
- Fix (mistake in chapter 36): the bits of the entity's danger byte (+1) specify WHICH furball type is killed by touching it (1000:6768..6792): type 1 -> 0x2, 2 -> 0x8, 3 -> 0x4, 4 -> 0x1 (15 = all, 13 = all except type 1). Not the enemy's vulnerability. Natively: `dangerBit()`. I did not adopt the [SI+0x34] != 0 condition (meaning unknown).
- Type 4: according to the user it is a BUBBLE (the upward-accelerating particle supports this), the drawing became a bubble.
- Headless mode (argc>4): SDL dummy video/audio, software rendering, no 60 fps cap: all 166 levels with 300 frames in ~60 s, without a window.

## 42. PHYSICS VERIFICATION WITH THE EMULATOR DEMO (partial)
- Tools: emu\probe16.py (IRQ sampling during the demo -> emu\demo_trace.txt), emu\probe17.py (code hook at 1000:5587: only 56 hits, the demo uses another loop), emu\cmp.py. In the native engine `FURY_REPLAY=<file>` (per line: left right up down fire) + `FURY_REPLAY_START=<xf>,<yf>` replays the input and prints the state (R<frame> xf yf vx vy).
- MATCHES: horizontal acceleration while standing on the ground: vx = trunc((vx+9)*95/100) -> 8,16,23,30,37,43,49,55,60,65,70 exactly the emulator's [2060] sequence (the demo uses 95% damping on the ground).
- FAILED: full level-by-level comparison. The demo samples contain noise from the level intro (state 5, y decreases by 32/IRQ) and half-finished frames, and there is no jump (UP) in the demo. A possible next step: the exact address of the demo's frame loop, or feeding our own input in the emulator (writing port 0x60 / [1f91..1f97]).
- Vertical measurement (probe18/19/20): the 77fe/5587 code hook only catches the first 56 calls (the code is in place, lin 0x177fe, but most of the execution runs in the 89fa segment). The jump injected via IRQ sampling fell into the level intro (y -32/IRQ, vy=0), so it does NOT measure physics. The vertical rules from the 77fe disassembly match the engine (gravity +8 in the air, jump vy=-|vy|-0x5a, 95%/98% damping, vy limit +0xd0/-0xb0); discrepancy: if [140e]!=0 the jump is a fixed -0xba (0xff46), and [557d]!=0 modifies it (+0x43 / damping 98%) - not in the native engine.
- [140e] and [557d]: the disassembled code ONLY clears them (1000:055d, 1000:efdf), nothing sets them -> practically always 0 (disabled option/cheat); correctly absent from the native engine. This closes the physics discrepancy list.

## 43. MENU AND LEVEL SELECT (native engine) ✔
- Flow: TITLE SCREEN (PIC\CHOOSE.LBM, the four furballs: yellow, red, green, blue - this confirms the type-color guess, the type-color assignment is still a guess) -> WORLD MAP (PIC\PLANET.LBM, 9 markers, arrows + Enter) -> LEVEL LIST (PIC\INTER.LBM wooden board, 5 columns, Enter starts) -> game. During play Esc = back to the list; after completing a level the next level in the group follows, at the end of the group the map.
- Level groups (from the DATAnn.BIN number): 1-10, 11-20, 21-30, 31-40, 41-50, 51-60, 61-70, 71-80, 81-92 (9 worlds) + BONUS: the 100+group*10 series (100-109, 110-117, 120-129, 130-137, 141-149, 151-153, 161-165). The level's "world" field (7960) gives the DECOR/SPR set, NOT the group (e.g. 11-20 -> world 2, 31-40 -> world 1).
- I did not decode the original map hit points/unlock logic ([558f], select screen): the marker positions are a guess, every level is available immediately; completed levels are marked with a star (only during the current run).
- Menu font: custom 5x7 bitmap font (I do not use PIC\FONT.LBM). Test: FURY_SCENE=0/1/2 (title/map/list) + headless image save.

## 44. MUSIC: OPL LOGGING FROM THE EMULATOR (partial)
- KMD header (based on FIN.KMD): [0]=number of instruments (9), [1]=order list length+1, [2]=0x7f, then the order list up to 0x83; instrument record 28 bytes (7 parameter bytes + ~13-15 byte name + OPL parameters: AR/DR, SL/RR, waveform, feedback). The pattern/event format is NOT decoded.
- The game's timer: PIT divisor 0x5d37 = 50 Hz (1000:0900). The game writes to ports 0x388/0x389 (AdLib), detects it by reading the status (0xC0).
- emu\probe21.py logs the OPL writes (emu\opl_log.txt): 15484 writes, 783 note-ons (B0..B8, bit5) -> the ORDER of notes and the instrument settings can be extracted. THE TIMING IS NOT USABLE: the emulator's IRQ scheduling (every 120 instructions) is not real-time, the distances between notes (1764, 802, 957 ticks...) are not musically proportional. To-do: decode the music player's time base (who calls it, with what tick divisor) or a real-time IRQ model.

## 45. FRAME RATE: ~35 frames/s (corrects the earlier 30)
- 1000:fb04 (frame sync): waits until the counter [2353:017a] >= 0xc8 (200) AND [017a] mod 0x72 (114) == 0x6d (109) -> the next such value is 223. The 114 ticks are the 70 Hz VGA retrace (the counter steps at the rate of the 1000:0900 PIT divisor/sound interrupt: ~8000 Hz / 114 = 70.2 Hz). 223 ticks = ~1.96 retraces -> the game runs at ~35 frames/s (70/2). The native engine's FPS set to 35 (was 30, a guess).
- Uncertain: the exact place where the counter is reset and the tick frequency (8000 Hz inferred from 0x1f40, not verified).

## 46. SAVING PROGRESS
- Completed levels are written to `native\build\progress.txt` next to the executable (one level number per line) and loaded at startup; they are marked with a star on the map/list. Only level completions (no saving of lives/coins/checkpoints). Does not save in headless mode.

## 47. CAMERA (1000:e9c0, e96a) ✔
- Target (top-left corner) = player - (152, 92) (computed from the top-left corner of the player box; for the center: x-160, y-100). Per-frame movement: d = target - camera; 8 thresholds (10, 25, 50, 75, 80, 85, 90, 95): it moves as many pixels toward the target as the number of thresholds |d| exceeds (dead zone +-10, max 8 px/frame). Then clipped to the level size ([0 .. width-320], [0 .. height-200]); a level smaller than the screen stays at 0. At startup the camera jumps to the target.
- Natively: main.cpp `follow()`; on a large jump (teleport, respawn after death, >100 px) the camera jumps to the target (this is a guess).

## 48. PLAYER ANIMATION (from the original state machine) ✔
- The [2094] state points to the DS:28f0:0 function table (90 entries; the routines were NOT in the Ghidra list, I read them from the emulator's memory: emu\probe23.py, emu\seg1000.bin, emu\disasm16.py). 1000:8318 computes the sprite address: v = [2096]*3 + [2190]; sheet coordinate x = ((v % 0x500)/3)*16, y = (v / 0x500)*16 (40 bytes/row, 16 rows = 0x280 units); the mask 16 rows ABOVE.
- Main poses (SPR00 sheet, x,y): STANDING (144,80) [0x191b], MOVING RIGHT (176,80) [0x1921, state 0xd], MOVING LEFT (192,80) [0x1924, state 0x17], turning (128,80) and (160,80) [0x1918, 0x191e], fast fall (192,0) [state 0x26]. NO rolling/rotation: while walking a single pose is shown (the eyes look in the direction of movement); I did not adopt the additional frames of jump/other states (e.g. 0x1e: (0,96),(0,128)).
- The earlier native drawing (x = px/4 % 12 column rotation) was a mistake. Fixed in main.cpp.
- Open: the 'spider' at the start of level 1 (entity 3, 64,134, movement type 3 = horizontal follow): maybe following is controlled by some condition (not found), or the player's pose may have misled the user.
- Correction to chapter 48: the computed sheet y is NOT directly the sprite row: sprite rows are every 32 pixels, the MASK 16 rows BELOW them; the computed y (e.g. 80) falls on the mask row, sprite = y-16 (64). The y of the (192,0) fall pose is a special case (0). In the first version white fragments were visible (I was drawing the mask).
- Entity 3 on level 1 (spider, movement type 3, danger 0, hp 0) floats next to the start position and follows the player horizontally: harmless (danger 0); the engine follows the data, the original behavior is not verified.

## 49. COMPARISON WITH THE ORIGINAL SCREENSHOT (the user's DOSBox image, level 1)
- Playfield: 320x176, below it a 24-row green STATUS BAR (4 furball icons with the selected one, clock + time (4:57), coin ring 00, heart 05). So the camera uses a 176-high view (target = top of player box - 92 -> the player ~12 px below the view center). Natively: VH=176, status bar (types, coins, lives; the TIMER is still missing - its rule is unknown).
- Sheet row computation FIXED: sheet y = (VRAM row + 80) mod 256 (the SPR00 sheet starts at VRAM row 176); sprite rows every 32 px, mask 16 rows below. Poses: standing (144,160) [front-facing smiling ball, with feet], right (176,160), left (192,160). The idle animation (state 0xb: VRAM (0..80,176) = sheet (0..80,0): the ball's eyes look right) is not in the engine yet - the original screenshot shows such a frame.
- STARTING sub-record of entities: +0x56 (not always 0): entity 3 of level 1 starts with sub-record 1 (the spider is not visible), entities 6/7/9 with 9. Fixed natively (EntityDef.cur0). So the 'spider' was not part of the starting picture.
- The pointing HAND (at the start of level 1 above the player, pointing right) is not a level entity: the pointing-hand sprites of FONT.LBM (drawn by the game, a guide). Not in the engine yet.

## 50. WALK ANIMATION (state-machine chain) - partial
- The states switch into each other EVERY frame while the button is held: right 0xd (p=0x1921, sheet x=176) -> 0xa (p=0x1918, x=128) -> 0xd ...; left 0x17 (p=0x1924, x=192) <-> 0x14 (p=0x191e, x=160); on release 0xb (rolling/idle), then state 0 (standing, x=144). Natively: the two poses alternate per frame (sheet row 160).
- State 0xb (1000:a022): [2098] accumulates vx (+0x20 if right button), every 0x80 the [2096] frame steps by 8 -> SPEED-DEPENDENT rolling animation; p=0 (pushed against a wall: p=0x3700 = sheet row 0, the ball's eyes look right). The sheet row of p=0 is UNCERTAIN (the (y+80) mod 256 sheet-row mapping gives a mask row for y=0) - not in the engine.

## 51. STATUS BAR FROM THE ORIGINAL SHEET (SPR99.LBM)
- SPR99.LBM = HUD set: 4 furball icons (x=8,24,40,56; y=64; brown, red, green, blue = types 1..4; mask 16 rows below), framed variant of the selected type (x=16*k, y=96), clock (80,64), coin ring (140,64), heart (168,64), digits (194+8k, ~98) and other effect sprites (spark, projectile trail). Unavailable type: black silhouette.
- Layout per the image (for a 320 px wide game): icons x=24,41,57,74; clock x=134; time x=154; coin x=234, number x=254; heart x=266, number x=285; the bar y=176..199.
- TIMER: the screenshot shows 4:57 a few seconds after start -> COUNTDOWN from 5:00 (guess: the per-level time limit is unknown, the effect of reaching 0:00 is not implemented). The type colors (yellow, red, green, blue per CHOOSE.LBM) match the icon order (brown, red, green, blue).

## 52. TYPE 2 ENTITIES = 'A' SHEET (SPRnnA.LBM)
- The sheet of level entities depends on the type: type 2 (danger 0: decoration/harmless) is drawn from the SPR{world+1}A sheet, type 1 from the SPR{..}B sheet (type 0 so far B; not verified). Level 1: entities 0/1 are the dry branch (A sheet (80,160)), entity 3's sub0 frame (72,64)-(103,87) on the A sheet is the POINTING HAND (on the B sheet it was a spider - this is the cause of the 'spider' misunderstanding).
- Open: in the screenshot the pointing hand follows the player above them (~-32 px), the y from the level data (134) is 24 lower than that, and the frame of the starting sub-record (+0x56 = 1) (-1,72,79,119) is not a hand - the interpretation of the starting sub-record/position is still wrong: the hand is not visible now.
- 52. cont.: the sub-record 1/2 frames of entity 3 on level 1 are not valid images (x0=-1 / 40x48 object far to the right), so an entity with an invalid starting frame starts with sub-record 0 (native: EntityDef.cur0 only for a valid frame). Result: the POINTING HAND (A sheet (72,64)) is visible, follows the player horizontally and floats at about the height seen in the screenshot (~105 vs 110).

## 53. IMPORTANT: the user's reference screenshot was from the AMIGA version
- The comparisons in chapters 48-52 (HUD, number of dry branches, pointing hand, furball pose) were based on an image of the Amiga release; the DOS data (which the engine reads) may differ. Matching the Amiga image is not a goal in itself: a difference (e.g. 1 vs 2 branches) is NOT necessarily a bug. An exact DOS reference requires a DOSBox screenshot.

## 54. DOS REFERENCE IMAGE (squakbert, level 1) - this one IS DOS
- The status display is NOT a green bar: it is painted over the full 320x200 playfield at the bottom, with a transparent background (icons x=8,25,42,58; clock x=144; time x=160; ring x=249/number 265; heart x=280/number 296; y=184). Of the Amiga findings in chapter 53 this HUD bar is invalid; VH=200 restored, the green bar removed.
- Level 1: THREE dry branches (entities 0/1/2), the pointing hand follows. Sheet selection: type 2 from the A sheet, otherwise from the B sheet, and if its rectangle is empty, from the A sheet (entity 2 of level 1 is type 1 and is on the A sheet).
- Sheet check (emu\sheetcheck.py, all 166 levels, the entities' first sub-record): for most frames BOTH sheets have content (A+B: ~600), so the sheet selection cannot be decided reliably from the type; only ~54 entities have an empty frame on both sheets (invalid, x0=-1). The 'type 2 -> A, otherwise B (A if B is empty)' rule is verified on level 1 and on the DATA53 enemies; to be checked in other worlds.
- Fixes (user report): the coin-ring image was offset (the edge of the '00' label next to it overlapped) -> x=138, width 14. The POINTING HAND disappears after a while (guess: 525 frames ~15 s; the real condition is unknown: could be a timer or the player's progress).
- Disappearance of the pointing hand (user description): it blinks, then stays visible, then blinks again and disappears that way. Native: after frame 525 it blinks for 30 frames (every 3), 30 continuous, 30 blinking, then disappears. The start time and the duration are estimates.

## 55. ENTITY LIFECYCLE (1000:2fc9 and around) - partial
- [+0xc] state: 1 = ACTIVE (runs on the 32cf branch: sprite update, movement 3e6a, solid logic 3b16/3d8b, waypoint arrival 4036, 361e, 33a5); 2..3 = SLEEPING: restarts when the entry zone triggers ([+0x10..+0x16] player rectangle, [+0x18..+0x1e] alternative zone, [+0x20..+0x28] wake-up based on another entity's position): position := waypoint of sub-record 0, [+0x56]=0, counters cleared, state=1; >=4 disabled. 33a5: if the entity's bottom >= [0x2198] (level bottom), state=2. On arriving at a waypoint (4036..): if the new sub-record's [+0x36] byte != 0 -> state 2.
- Level 1 entity 3 (pointing hand): sub-record 0 (64,134), movement type 3 (horizontal follow, speed 5); sub-record 1 (344,134), mtype 5, the first word of the frame is -1 (invalid); sub-record 2 (1072,128) mtype 0, frame (40,72,79,119). The cause of the hand disappearing/blinking is NOT identified (not the level bottom, no zone).

## 56. FULL ANIMATION STATE MACHINE (1000:9c0f..b56b) ✔ partially native
- CORRECT sheet mapping (corrects chapters 48/50): p = [2190]+3*[2096]; sheet x = ((p%0x500)/3)*16, sheet y = (p/0x500)*32 (the 0x500 unit is 32 sheet rows: sprite+mask pair; the mask 16 rows below); p>=0x4ec0: second bank, sheet y = 480 + ((p-0x4ec0)/0x500)*32 (the red separator band on the sheet).
- States and poses: 0 standing (144,160); 0xd (176,160) -> 0xa (128,160) -> 0xb rolling right (0,0)+16*k (k: [2098] accumulates vx (+0x20 if right button), +1 every 0x80, 8 images); left: 0x17 (192,160) -> 0x14 (160,160) -> 0x15 rolling left (0,32)+16*k; on stopping backwards 0xb -> 0xa -> 0xd -> 0 (TURNING or run-out); 0x26 fall (192,0): if vy>=0x80 -> 0x23 (128,128), if ground -> 0, if vx>=0x10 -> 0x1f (airborne right, (0,64)+16*k), vx<=-0x10 -> 0x20 ((0,96)+16*k); on landing 0x1f -> 0xb, 0x20 -> 0x15; 0x1e swinging (208c): (0,192)/(0,256)+16*k (k 0..11 from the angle); 0x28 damage/hit (192,0); 0x1: long wait (after 60 frames) random idle animations (not adopted); 0x58/0x59: shooting poses (not adopted).
- Natively: S_IDLE/S_A/S_B/S_D/S_L14/S_L15/S_L17/S_FALL/S_AIRR/S_AIRL/S_LAND/S_SWING (main.cpp). The left/right transition conditions mirrored from the right-side code (the left branch is its mirror image).
- The disappearance of the POINTING HAND is tied to POSITION (user): native: when the player's x reaches the 2nd waypoint's x - 16 (level 1: 344-16), the hand blinks (30 frames), stays visible (30), blinks again (30), then disappears. The exact threshold is a guess (derived from the waypoint data); the time-based version removed.
- The POINTING HAND (newer user description): it ALWAYS blinks (toggles every 4 frames), and disappears before the first rock (rock arch): native: player x >= 140 -> disappears. The threshold is an estimate (the arch is in the x~150..215 band).

## 57. TYPE 1: CHARGED SHOT - LOOK AND POSES (1000:2746, 85c5, 8656)
- Projectile sprite (2746): SPR99.LBM, size = damage>>2 (0..3, every 8 rows): right (8, 32+8k), left (256, 19+8k), 24x8 px, the mask 24 px to the RIGHT of the sprite. The tail is behind the movement.
- Charging/shooting poses (SPR00): from the ground and airborne right/left states (9c94, 9e17.. etc.) FIRE held + type 1 -> 0x59 (facing right) / 0x58 (left). While charging: [1897]<4 -> right (128,448), left (192,448); >=4 -> right (112,448), left (176,448).
- Release: the pose steps +3 cell index/frame: right 112,128,144,160 (y=448), left (176,448),(192,448),(176,512),(192,512); the last pose stays for 8 frames, then right 0xa (A), left 0x14. Pressing FIRE again in between -> back to the charging pose.
- Native: main.cpp S_CHG / S_REL states, the projectile uses the renderer above. Test: FURY_SHOT=<release frame> fury.exe <folder> 1 <frames> out.ppm

## 58. IDLE ANIMATIONS (state 1, 1000:8710) ✔ measured with the emulator
- Entry (state 0, 9c4c): vx=vy=0, ground under the feet (f78e at point y+8) -> [513d]++; after 60 frames state 1. Exit: movement, airborne or FIRE -> 0.
- State 1: [2098]++; base pose (144,160) for 60 frames, meanwhile [18a3] = pseudo-random (sine table, position) mod 9 (mod 10 for type 3); then the [18a3] variant plays, at the end [2098]=0 (60 frames of waiting again).
- emu\probe25.py calls the variants directly (875c) per type; output: emu\idle_anim.txt -> native\src\idle_anim.hpp (x, y, frame count). Variants 0/1/3/8 of type 4 end immediately (tied to another condition: [1899]/[189b]).
- FIX: the real y of the 2nd sheet bank (p >= 0x4ec0) is 504 + 32*sheet (not 480+): 0x4ec0 is not a sheet boundary (15.75 sheets = +24 rows). So the left-shooting poses are at (176/192, 536).
- The type 2 variant (192,416) 6 frames, then (16,448) permanently (the measurement was cut at 400 frames).

## 59. JUMP - VERIFIED WITH THE EMULATOR (emu\probe26.py) ✔
- Calling the original 1000:77fe directly per frame (from the ground, UP on frame 1): vy = -85,-75,-65,-55,-46,-37,-28,-19,-10,-1, then +6,+13,..,+72. Peak 421 units = 13.16 px, 10 frames up, ~21 frames until landing.
- The native engine (FURY_JUMP test) gives exactly the same per frame (yf 5360 -> 4939 = 421).
- The only write to [0x140e] (fixed -0xba jump) in the EXE is clearing it (0x055d) -> this branch is never live; [557d] was always 0 before too.

## 60. TIME LIMIT (1000:2825, 28bd, 2dd5) ✔
- Counter [b8eb] = byte 25430 of the (decompressed) level file (DS base: 0xb803 - 25198). The main loop (1000:066d) calls it every frame: -1. Display: sec = t/30 (min = sec/60), updated every 35 frames, so the game clock is ~17% faster than real time.
- Values: level 1 9028 (5:00), many levels 9602 (5:20) / 9002 / 9572; shortest 222 (0:07), longest 18028 (10:00).
- t/35 <= 9 and t%35==0 -> sound 24 (warning tick). t < 0x134 -> spinning clock (SPR99 (208 + 16*((t%28)/4), 64), drawn on odd frames). t < 300 -> the time blinks ((t/15) even: hidden).
- t == 0 and state 5 -> [1fb9] = 0xc (or 0xd if [5225]) = expired. Native: death + full time again (the exact consequence of 0xc is not decoded).
- Time bonus: the (0,3) collectible tile [b8eb] += 900 (= +30 displayed seconds).
- HUD digits: SPR99 (192 + 8d, 96), 8x16, mask 16 rows below (black outline).

## 61. TIME EXPIRED AND BONUS LEVELS ([5225] depth) - partial
- Time expired: [1fb9]=0xc (main level) or 0xd (if [5225]!=0, i.e. we are in a bonus level). Both wait 0x3f (63) frames, the player stands still (vx=vy=0). After 0xc 6ceb: no lives -> game over (6d79); otherwise reload (5db). After 0xd 6d43: [5225]--, the parent level state is reloaded from a temporary file (e90a: 0x63b6 bytes from DS:558d, then deleted) -> continues in the parent level.
- [5225] = bonus-level depth; e7c7 increments it (end of state 0xa, e79a: the current level state is saved to a file (e8d5), then the [558f] target level is loaded).
- The bit15 portal (1000:68ec): on first touch [5227] = current level, [558f] = target & 0x7fff, respawn point = from the b923+4i table (if not -1), otherwise the aligned position. If the b937+2i word (file: 25506+2i) != 0 -> state 0xa (0x3f frames), then TRANSITION to the target level (bonus); otherwise only a checkpoint ([1fbf]=0xa). A nonzero flag only on 6 portals: level 62 (-> 160/161/162) and 81/183/285 (-> 84). The other bit15 portals' targets (100+) behave as checkpoints; what the [558f] overwrite affects (e.g. reload after death) is not decoded.
- Native: time expired = 63 frames of waiting without input, then death (lives -1) and full time. Bonus transition not yet.
- IMPLEMENTED (native): bonus portal (flag != 0) -> 63 frames of waiting (physics paused) -> the parent Game state is pushed on a stack (main.cpp `parents`), the target level is loaded (coins/lives/type are kept). In a bonus level an exit portal (0xe) or time expiry (0xd) -> 63 frames -> the parent is restored, respawn at the point belonging to the portal (b923 table / aligned position). Test: FURY_TP=968,200 FURY_TP2=144,16 fury.exe <folder> 62 300 out.ppm (62 -> 162 -> back to 62, (576,151)).
- FIX: start/respawn position as in the original (1000:eda8): [2070] = (x+16)<<5, [2072] = (y+16)<<5 (the top-left corner of the player box is (x+8, y+8)). Previously it was 8 px to the left and 16 px higher -> the start point of level 162 overlapped the exit portal. 181 levels run flawlessly without a window.

## 62. EVERY bit15 PORTAL IS A BONUS ENTRANCE (correction to section 61) ✔
- 697b branch (flag == 0): [1fbf]=0xa -> 49e8: sound 8 + the player bursts into particles (4a27: 177 particles on the (dx,dy) paths of segment 0x365a, until all have y<0), then [1fb9]=0xa, 0x3f frames -> e79a: save the parent, load the [558f] target level. The visited flag stays (one-time entrance). Flag != 0: immediately 0xa, the flag is cleared (can be entered again).
- So there are NO "checkpoints": all 77 bit15 portals lead to a bonus level; the return point (b923 table or aligned position) overwrites [74af] (start position) in the parent's saved state.
- File name: DATA([558f]+1) (1000:1e56). The exit portal's target is also [558f] = the index of the NEXT level (file +1); <= 80 -> world map + save (20e4 table), > 80 -> direct load.
- Native: flag 0 -> 63+40 frames of waiting + sound 8 (the particle animation is missing), flag != 0 -> 63 frames. Test: FURY_TP=1240,152 fury.exe <folder> 2 200 -> DATA101.

## 63. BURST (1000:4a27) - PARTIALLY DECODED, NOT NATIVE
- Particle table: 0x2a0c, 177 (0xb1) records, 10 bytes each: [+0] x, [+2] y (word), [+8] movement flag (byte), [+9] state (0 = not moving/done, !=0 = moving; set to 3 when y<0), [+0xa]... the record is 10 bytes.
- Motion table: segment 0x365a (emu\seg365a.bin, signed dx,dy byte pairs). Every frame [1eff] += 4; the k-th particle reads its offset at [1eff]+2k: position += (dx,dy) -> a different push every frame (that is why it scatters).
- Start: 49e8 -> 50ca (start position from the player, [21f1]=x/40, [21ef]=..., this spawn routine is 50ca..54fe), sound 8, [1fc1]=1.
- End: 4d9a: if every particle has [+9]==0 -> [1fbf]=0 (done). Drawing: the sprite of the 2a0c records has not been looked up yet.
- MISSING: the full formula for the spawn positions (50ca..5160), the particle sprite, and the exact effect of the 4a27 y<0 rule.
- ADDENDUM (63): spawn 50ca: every nonzero-color pixel of the 16x16 pose on screen is a particle (row-major, max 177), its position is the top-left corner of the box ([5591],[5593]) + (x,y), its color [+8]. Drawing 5060: 1 pixel in its own color, if inside the level. y<0 -> [+9]=3, the eraser (4ff3) sets it to 0; when all are 0 -> end. The start of the table (2048 bytes) natively: src\explode_tab.hpp (even on the deepest level <90 frames, offset < 360).
- IMPLEMENTED natively: on death and at the one-time bonus entrance (Game::explode 1/2, main.cpp parts). After death respawn, after the entrance 63 frames, then transition. The origin of the source table (which file / whether generated) is unknown.

## 64. DEATH: BURST (1000:4d4e) ✔ - the spiral (63) is only for the secret entrance
- [1fbf] death kinds (49a4 dispatcher): 1 = 4d4e burst (sound 1; enemy/crushing etc., 649e/6507/6570/65d6/66ae/6720/6838), 3 = 4db9 (sound 6, 69e1), 4 = 4c87 (sound 12, the 0x754b = file 8118 "goal zone" rectangles, 6657 -> then state 0x11), 5 = 4a88 (sound 3, 607a), 0xa = 49e8 spiral (sound 8, secret bonus entrance). 3/4/5 are not native yet.
- 4d4e: spawn (50ca, the pose's pixels), copying the 0x211a:0x162 table (177 x (vx,vy), ±20) to 0x211a:0; 4f7d per frame: pos += v, vy += 1 (byte); y >= level height -> done. End -> [1fb9]=0x10, 63 frames. Table: emu\probe29.py -> seg211a_162.bin -> src\explode_tab.hpp DEATH_TAB.
- Falling off the bottom of the level (0xb): no burst, 63 frames. Time expired (0xc): no burst (the 63 frames have already elapsed).

## 65. TELEPORT AND LIQUID ANIMATION ✔ (kinds 3 and 4 from section 64)
- The 5 rectangles at file 8118 (DS 0x754b) are NOT goal zones but LIQUID (6630): overlap -> [1fbf]=4, surface [1efb] = the rectangle's y0. 4c87: spawn, sound 12; 4cc6 per frame: y+1; y == surface -> color 3 (5 for odd [1efd]+k); y >= surface -> x += tab[t+k] + c (c = +1/-1 alternating per particle); ends when y == (push + surface + 15) or y >= ... + 21. Then [1fb9]=0x11, 63 frames, lives -1, restart. Table: 0x1ffa:0 (LIQUID_TAB). 20 levels have liquid.
- Teleport (69c3): [1fbf]=3, target top-left corner = (tx-8, ty-8). 4db9: spawn, sound 6 (and again on frame 0x35); over 65 frames the center moves to the target according to the DS:0x1f0d weight table (0..512, soft start/arrival), the particles get the 0x2147 swirl table ((k>>5)*256 + ((8k + 2t) & 255)); at frame 0x41 the player is at the target (center = corner + 7). Natively: Game::explode 3/4, main.cpp.
- Kind 5 (607a, 1875 state machine, sound 3) not decoded yet.

## 66. TYPE-SWITCH ANIMATION (kind 5: 1000:5f5a/6041 + 4a88) ✔ (without the gradual redraw)
- Start (5f5a): at least 2 available types (or 1 that is not the current one), no FIRE, vx=vy=0, on ground, no hook, [1fbf]==0, normal state, DOWN button -> 6041: is the point under the feet (x0+7, y0+16) on the forbidding surfaces (490f: DS 0x74d3 = file 7998, and 0xb8b7 = file 25378, 5+5 rectangles)? If so: allowed only if [b8e9] (file 25428) != 0 and the threshold [74b3] > [b8e9]. Allowed -> [1875]=1, [1fbf]=5 (animation, sound 3).
- 1875: 1 = waits for DOWN release -> 2; 2: LEFT -> sound 4, type backwards (4->3->2->1->4, available only) -> 4 (waits for LEFT release, then 2); RIGHT -> forward -> 5; while orbiting ([1871]==1) DOWN/UP/FIRE -> 3 (confirm, [1867]=1, [1871]=2); 3: on DOWN release 0. On switching (620d) particles with the old type's color index get the new type's color index (the body color index = type number).
- Animation (4ace, [1871] phase, [1873] = 2*step): 0 = spreading out (12 frames), the k-th particle gets [(t+k) mod 24] of the 24 (dx,dy) pairs at DS:0xd2a3; 1 = orbiting (24-step cycle, until chosen); 2 = orbiting until step 12, there sound 5 and phase 3; 3 = reassembly: 11 frames, double step (4b38), at the end every particle is done -> the player is visible again.
- MISSING: 62fb (in phase 3 the gradual, pixel-by-pixel drawing of the new sprite, [1863],[1865] scanning).
- 62fb does NOT draw: according to the 0x36ce offset list (3000 pixels/frame) it rewrites the body-shadow pixels of the in-memory SPR00 sheet to the type's color index (1..4).
- TYPE COLORS ✔ (f393): the screen palette is the level's DECOR palette (2353:0x1e8 target palette, 6-bit). Body shadow = palette[type] (1..4), body light (DAC 5) = palette[type] * 2 (max 63), on a dark level ([b920] = file 25483 == 1) / 2. Native: the player's sheet is drawn with the DECOR palette, pal[1] = shadow, pal[5] = light. (The enemy sheets still use their own LBM palette.)
- ENTITY SHEETS ALSO use the screen palette ✔: DECOR palette 0..15, entry 5 = the furball's light body color. Differences from their own LBM palette: world 2 (8,15), 3 (7,8), 5 (2,7,8), 6 (3), 7 B sheet in 11 colors, 8 (5). The mask still uses the sheet's own palette (Canvas::blit pal parameter).

## 67. EXIT TARGETS = NEXT LEVEL ✔
- The exit portal's target ([558f]) gives the continuation, file = DATA(target+1). Levels with multiple exits: 11 -> 12 or 21, 21 -> 22 or 31, 31 -> 32 or 41 (hidden jump to the next world), 73/74/75/77 -> 174/175/177/178 (bonus branch), world 9 (81..92, 181..190, 281..285) is a labyrinth: several exits with different targets; 85 -> 1 (end?).
- Native: Game::nextLevel; within the same world (or > 81) it starts directly, for another world the world map comes (the original shows the map and saves at <= 80).
- The status bar (SPR99) is also drawn with the screen palette (the mask with its own palette).

## 68. OPL3 EMULATOR DOWNLOADED (for music)
- Nuked-OPL3 (nukeykt, LGPL 2.1): `third_party\nuked-opl3\opl3.c`, `opl3.h` (GitHub master, 2026-11-22). Not wired into the native engine yet; the KMD music player is being built for it.

## 69. MUSIC DONE ✔ (KMD player, segment 8dd3 -> src\kmd.hpp, Nuked-OPL3)
- Time base: INT 1Ch (1000:0892) -> 8dd3:32bf -> 34d2 tick, PIT divisor 0x5d37 = 50 Hz (enabled by [13fc]==1). Song change (1000:08be): if the file name differs, 32c9 load + 33cc start. In a level DS:b9cf[world] (desert2, pyramid2, lagon2, foret2, fin2, souster2, village2, montagn2, chateau2, machine2), if [20ee]==1 the variants without "2" (b9e3); menu/map: intro2 (0912, DS:beea).
- Format: header 0x8a bytes ([0] instrument count, [1] order length, [3..0x82] order, [0x83..0x86] BD/SD/CY/HH instrument, [0x87..0x89] note of channels 6/7/8), instrument 0x1c bytes (from +0x10, 11 OPL bytes: 20/40/60/80 mod+car, E0 mod+car, C0), patterns 64 rows x 30 bytes (6 x (note, instrument, effect, parameter) + 6 percussion bytes: BD bits, HH/CY/-/SD/BD volume). ProTracker-like: Amiga periods (cs:0x2139), period -> OPL word table (cs:0x139, computed by 3ded), volume table cs:0x315d, effects 0..F and E0..EF.
- Faithful port including the original's bugs: arpeggio phase 0 aborts the remaining channels of the tick (pop di/ret), E1x always slides by 2, EC does not write, tremolo looks at the sign of the vibrato position, a negative period indexes into the segment's channel structures, a 0/0xff percussion instrument reads from the register cache, after a B jump the remaining channels of the row still read from the old pattern (les di), the speed [8b] is kept on song change (initially 6).
- VERIFICATION: emu\probe32.py calls the original player (3d4c, 32c9, 33cc, 32bf) and logs the OPL writes; native\tools\kmdlog.cpp does the same with the native player. All 22 songs for 6000 ticks (2 min/song) in sequence: 374416 writes, BYTE-IDENTICAL.
- Native: audio.hpp (SDL 22050 Hz, 50/22050 tick accumulator per sample, OPL3_GenerateResampled), build.bat compiles third_party\nuked-opl3\opl3.c separately. M = sound/music on/off (muted by default). Trial: tools\kmdwav.cpp -> build\desert2.wav, intro2.wav.

## 70. THE ORIGINAL MENU AND INTERMISSION SCREENS (segment 89fa) ✔ native (src\frontend.hpp)
- Main flow (1000:049a..05d6): intro2 music (0912) -> 12af TINIES.LBM + ZOOM.LBM logo (4 frames, 132x72, (96,16), 5 retraces each), 1242 KALISTO.LBM, 1457 MADEBY.LBM (credits) - each 600 (madeby 1200) retraces or a button ([140d]); on a button [15d]=0, the rest is skipped and the menu comes (89fa:06e5); without a button the demo (DEMO1-3, [558f] = 0x34/0x23/0x18) - the demo is NOT implemented (the native one restarts the intro).
- Timing: every step is one VGA retrace (35be, 70 Hz); fade in/out 64 steps (2d70/2df1: DAC = palette * bl >> 6, from the fa00 palette of the 0x5092 buffer = the last loaded image).
- Texts: DAT\MESSAGES.ENG (LANG.EXE leaves the language in VGA memory, [145], 1 = English), "txxt<key>" + CR LF + line(s); for lists the n-th element wrapping around (1f7e). Large font (1d26): FONT.LBM 10x10, DS:0x175 table (a-z 0.., A-Z 32.., 0-9 64.., space 58), centered per line ((32-length)*5), '|' line break (first line -9, +14). Small font (1b3b/1c21): from row 97 of the MADEBY image, 5x6, x = (c-0x40)*5+0x2f, then the font row is erased.
- Main menu (06e5): blank page + FONT.LBM; "Replay previous game" (y20), Game A-D: "<name> <level name from the txxt***l*** list>" (y40,55,70,85), New game (120), Sounds setup (140), Choice of music (155); pointer = FONT.LBM (0,32) 56x48, y = {25,40,55,70,105,125,140,155}[cursor]; 7200 retraces of inactivity -> back to the intro. The 8th (hidden) item only if [16a] >= 10 (epilepsy test / Sausage / Black screen / Noise, 0d91) - in the running original [16a] = 0, so it does not appear.
- New game (08c4): "Restart game:" + Game A-D + Return to menu; the chosen slot's progress becomes 0 and it starts. Sounds (0bf6, SONS.LBM) / music (0ac1, MUSIQUE.LBM): left/right = [20ec] sound on/off, [20ee] Classic ("2" songs) / Fun (the ones without "2"); pointer FONT.LBM (88,32) 16x20, x 0x68 or 0x128, slides 8 px/retrace, the background from the 0x9600 page.
- Save DAT\GAMEDAT.BIN (1000:1d46/1dfe): 10 words [20e2..20f4] (slot, 4 progress values, sound off, Fun music, menu cursor, restart cursor, epilepsy flag), per byte ror 2 ^ 0xe9. Native: GAMEDAT.BIN next to the exe, same format.
- Start: [558f] = (progress / 5) * 5 (0510), 494c: 5 lives (the native engine started with 3 so far - fixed). Level end (e72d): <= 0x50 -> progress = next index, save; then 0580: 217d (world-start WORLD MAP animation, PLANET.LBM + SPRITE2/3, 230f - NOT native yet), 225a: PRESENTn.LBM (n = index/10+1, only when index%10==0) 360 retraces or a button, then "Press any button" (y180) and waits for a button; 1e54: index < 0x50 -> INTER.LBM + "***v***|***a*** ***l***|level ***x*** !" (the FONT pixels with the INTER palette, y95), on a button.
- Game over (6ceb: after death [1ef7]==0 -> 6d79 -> 89fa:2170): INTER + element ([558f]+[2070]+[2072]) of the txxtgameover list, then again from the slot's 5-block with 5 lives (0506). Time expired in a bonus level: 215f (txxttimeout) - not native.
- Not yet: demo, the hidden menu item. (89fa:0/e7/142/23b are NOT tutorial images but intermission animations - 72.)
- Test: FURY_FRONT=1 FURY_KEYS="200:k,430:f" fury.exe <folder> 1 <retraces> image.ppm (u d l r f k = up, down, left, right, fire, any).

## 71. WORLD MAP (89fa:217d -> 230f) ✔ native (frontend.hpp planetScreen, tables: src\map_tab.hpp from 89fa:3603..3993)
- Only when index % 10 == 0 and <= 0x50, BEFORE the level load and the music change (the previous song plays). PLANET.LBM -> both pages + 0x9600 background; SPRITE2.LBM (via the PIC\ANI.LBM temporary file into the 0x4092 buffer) = animations; SPRITE3.LBM (0x5092) = the machine's large frames + the palette.
- Double buffering: page flip per frame, 35be + 27fc (with 3 retraces inside) + 2b2c = 4 retraces/frame (+1 during fade-in, 2e38). Fading from 1 in steps of 4.
- 27fc: 11 looping animations (CS tables (srcx,srcy), target position/size in code), restoring the old positions of the shooting star and the marker from the background; [51a5]++.
- 2b2c: shooting star ([51a5] >= 0x64: the 0x36c3 table, -1 -> 0), static decorations, the PATH: points (x,y) of the 0x3993 table (y=-1 segment boundary, y=0 skipped) in color 0xef; the segments before [51b9]=index/10 fully, the last one (index/10-1) one point per 4 frames; the marker (SPRITE2 (frame*8+direction, 0x88) 8x8) follows the last point at 1 px/frame (-3,-3); fixed (65,109) in world 1.
- 0x50 (machine): 25d4 - during fade-in and for 100 frames 266d copies the SPRITE3 frames to (216,152) / (184,120) onto the page AND the background (the machine rises), plus an animation ([1401]).
- On a button it fades out; then the world-start image (225a) and the level intro (1e54).
- Test: FURY_FRONT=1 FURY_PROG=30 FURY_KEYS="200:k,430:f" fury.exe <folder> 1 1400 image.ppm.

## 72. INTERMISSION ANIMATIONS (89fa:0 TIME, e7 VIE, 142 EXP, 23b ACIDE) ✔ native (frontend.hpp cinematic)
- Triggers (1000:e1f6 state dispatch, [1fb9]): 0x10 (end of burst) -> e7f1 -> EXP; 0x11 (liquid) -> e828 -> ACIDE; 0xc (time expired) -> e858 -> TIME; 0xb (fall) -> no animation; after each of them 6ceb (restart / game over). Level end (e70b) and bonus exit (0xe, e8a6): if [0xc] == 1 (gained a life: 100 coins 5ee2 or extra life 5f2f) -> VIE. Time expired in a bonus level (0xd -> 6d1e): 89fa:215f INTER table with the txxttimeout text. None in the demo.
- Player (0296): X1 = PIC\xxx1.LBM (0x4092), X2 = xxx2.LBM (0x5092, the palette too), X3 = xxx3.LBM (0x6092); frames 104x100 from positions (0|0x68|0xd0, 0|0x64), image in the (108,20) window, double-buffered, 6 retraces per frame. X1 6 + X2 6 frames, then the first 4 frames of X3 in a loop, meanwhile one 2e7f per frame: brightness down from 64 by 1 (immediately 0 on a button), < 0 -> end.
- Text (black background, y=0x8c, FONT.LBM): TIME = element ([558f]+[2070]+[2072]) of the txxttimeout list; EXP = "GAME OVER" (txxtgogo), if [1ef7] == 0.
- Palette: TIME rewrites colors 96..111, EXP colors 32..63 to the type's color (1 = (62,62,0), 2 = (62,0,0), 3 = (0,62,0), 4 = (0,0,62)), per element the nonzero components -2 (TIME -3 for type 3).
- Native: Game::cine / deathCine / lifeGained / bonusTimeout; main plays it, then Game::afterDeath(). Test: FURY_FRONT=1 FURY_CINE=1..4 FURY_FURRY=1..4 [FURY_NOLIVES=1] fury.exe <folder> 1 <retraces> image.ppm.

## 73. DEMO ✔ (playback) + LEVEL START + VGA-PLANAR EMULATOR (physics oracle)
- Demo (1000:052e, 0842, 0802): DAT\DEMOn.BIN, 1 byte per frame (bit0 left [1f91], bit1 up [1f95], bit2 right [1f93], bit3 down [1f97], bit4 fire [26e8]), max 0xfa0 bytes to DS:0434; [433] = 0,1,2 cycling -> [558f] = 0x34 (DATA53), 0x23 (DATA36), 0x18 (DATA25); 5 lives, type 1; no world map/presentation/level intro (0594, 05af). A button during the demo (4210): [3]=1, the furball bursts ([1fbf]=1); after death (6cef) 6d79 -> 049a: if a button was pressed -> menu, otherwise the intro again and the next demo. No EXP animation in the demo (e819). Native: main.cpp startDemo/endDemo, Game::demoMode/demoOver; test: FURY_DEMO=0..2 fury.exe <folder> 1 5000 x.ppm (per line "D<frame> byte xf yf vx vy type").
- LEVEL START (1000:e1f6 states, measured with the emulator): 0 (1 frame), 1 (63 frames, e317: crossfade of 18 colors 0970), 2 (1), 3 (e354: entry animation, the DS:1fc7 table 8,12,..,28,0x46,0x64 every two frames; at 0x46 the player is put in place: [2070] = ([74af]+8+7)<<5 - so +15, not +16), 0x64 -> 4 -> 5. Physics (550d, [1fb9] <= 5) counts from frame 78. The clock (2825) runs throughout. Runs on every (re)load (5db, 6d6e). Native: Game::intro (78 frames), the player is not visible until then; respawn (x+15)<<5.
- EMULATOR: in the full run the player's collision reads VGA memory (before 550d es=a000, f78e point collision) -> in the plane-less emulator the player did not move. Fix: emu\vga.py (A000 MMIO: 4 planes, latch, map mask, read plane, write modes 0..2, bit mask, logical function) + short-circuiting the 1000:fb04 frame sync (2353:017a := 223). emu\probe36.py <instructions> <output>: per frame (at 0802) xf yf vx vy state ... -> emu\demo_oracle3.txt (DATA53, 1200+ frames).
- COMPARISON (demo 1): frames 78..86 match frame by frame (falling). FIRST DISCREPANCY on landing (frame 87): original y 2328 -> 2352, bounce vy=-53 and vx=+6 (slides off the ledge, on frame 109 a +162 unit jump in x = sideways push-out), the native one stops at 2288 (2 px higher), vy=-48. The native vertical/sideways collision (game.hpp 340-364) is an approximation; the faithful port: 79c6 (integration + slope following: below), 7b50, 7e00, 5733, 6dc3, f78e. Because of this the native demo dies on frame 272 (enemy).
- 79c6: x += vx, y += vy; if vy == 0 and the point (x>>5, (y>>5)+8) is solid: searches downward 1 px at a time up to 8 px (y += 0x20..0xe0), if there is nothing under the feet either, looks 1-3 px sideways and vy = |vx|.

## 74. PLAYER PHYSICS VERBATIM (1000:550d chain) ✔ - demo 1 matches frame by frame up to frame 234
- Order (550d): 582f, 5a36, 5d78, 59b5, 73cf (under a moving platform: 757b, carrying 748e/7529/7552), 6e5a, 5733 (ground), 77fe (velocity), 71ec (spring: only entity 0), 77b1, b890, 7092, 79c6 (integration), 70f0, 6dc3 (edges), [206e] saved -> 7b50/7e00 -> back, 6e14, 7149, 7292 (platform collision with 757b), 55a5, 82f9.
- f78e = terrain pixel (the VGA 16-color bit-planar level image; the native solid() gives the same). 81ff = meter: steps from (X,Y) in (dx,dy) steps while FREE (free: tile rule, y >= level height, or a solid pixel that is passable according to 75eb); returns the remaining step count.
- 75eb: inside the box (x <= x0+(x1-x0)-8) of an active type-1 entity with a nonzero [+1] flag the terrain is passable. 757b: a type-0 entity with flag 0 at its OLD position ([+0x4c],[+0x4e]).
- 5733 / 5712: the X point in the foot row (Y+8 or Y+7); if free, from the first solid among X+1..X+15, 16 points backwards -> [206e].
- 77fe: the native version was already exact; 77b1 (NEW): if (X,Y+8) is solid and (X+1,Y+8) is free: vx += 6, otherwise if (X-1,Y+8) is free: vx -= 6 (rolling off the edge).
- 79c6: (Xo, Yo+8) from the old position; x += vx, y += vy; if vy == 0 and (Xo,Yo+8) is solid, and the new (Xn,Yn+8) is free: downward Yn+1..+7 to the first solid y += 0x20*k; if none, on a hit at (Xo+-1..3, Yo+7) (to the right if vx <= 0) vy = |vx|, y += |vx|.
- 6dc3: x < 0x100 -> 0x100 (vx <= 0 -> -vx); y < 0x100 -> 0x100; x > width*32-0x100 -> clamp there (vx >= 0 -> -vx); 16-bit unsigned comparison.
- 7b50 (vy > 0): loop: 5712 ground -> y-1 px, vy = -|vy|*0.8, while ground: y-1 px; otherwise 81ff(0,+1,8) = n: n == 0 -> done; y -= n px; next to the found point (ex,ey) (ex+1,ey) free: (ex+2,ey+1) solid -> bounce, otherwise vx = vx*7/10 + vy*7/10, vy = 0 (slide right) and again; (ex+1,ey) solid: (ex-1,ey) or (ex-2,ey+1) solid -> bounce, otherwise vx = -((-vx)*7/10 + vy*7/10), vy = 0; bounce: vy = -|vy|*0.8 and again. Then 81ff(-1,+1,3) x+=n, (+1,+1,3) x-=n, (+1,0,8) x-=n, (-1,0,8) x+=n (vx sign away from the wall, *0.8), (0,-1,6) y+=n.
- 7e00 (vy == 0): as above, but 557f/5581 flags from the (ex-1,ey-1)/(ex+1,ey-1) points (with 75eb), then (+1,0,8)/(-1,0,8) depending on the flags, (-1,-1,5): x+=n,y+=n,vx=-vx*0.8; (+1,-1,5): x-=n,y+=n. vy < 0 (8029): (0,-1,6) repeated: y += n, vy = |vy|*0.8; (+1,0,8), (-1,0,8); (-1,-1,4): y+=n, x+=n, vx = -vy*0.8, vy = -vx*0.8; (+1,-1,4): y+=n, x-=n, vx = vy*0.8, vy = vx*0.8.
- LEVEL START: 78 frames (the 0x46 value of state 3 repositions the player for 2 frames, physics counts from frame 78). ENTITIES move during this too (and during death/burst) -> Game::moveEntities() every frame.
- Result (emu\probe36/37/38 + native\tools\democmp.sh, entcmp.py): the player matches frame by frame for frames 79..234; the jump is still exact; 181 levels run.
- REMAINING (further demo discrepancies): faithful port of the entity update 2fc9..33a4: arrival/sub-record switch (4036?, e2 turns one frame later), diagonal movement (mt 1/5: DS:c46f direction table + 15a8 angle, 1/4 px fixed point [+0x5e],[+0x60]; e4 deviates from frame 4), the projectile hit (e7 gets hit on frame 193 in the original, not in the native one), walkers' wall/edge tests (38af, 399b), crates (3b16, 3d8b).

## 75. TRANSFORMING BEAMS ✔ (reported by the user on level 2; present on 24 levels)
- Data: DS:0xb817 (file 25218), 20 rectangles x 8 bytes (x0,y0,x1,y1; -1 = none). By index: 0-4 -> type 2 (red), 5-9 -> type 3 (green), 10-14 -> type 1 (yellow), 15-19 -> type 4 (blue). (The table starting at 25378 is already the next one, b8b7.)
- Passing through (1000:6ad8 / 6bf5, in the 65f8 zone handling): if [187d] == -1, the first rectangle overlapped by the player box ([5591],[5593] .. +15) -> [187d] = index; otherwise (no overlap) the box corner goes into [183f],[1841] (the position before entering). Inside: if the box exited to the right (x0 > r.x1) and the entry x+15 < r.x0 (came from the left), or left / down / up from the corresponding opposite side -> availability of the given type ([b807]/[b805]/[b809]/[b803]) = 1 - value, sound 9, HUD (29d0); if it exits where it entered: nothing. In both cases [187d] = -1.
- Sparks (0b52 at level load, 0cce per frame, only if the rectangle is visible on screen): 30 per beam (1ffa:0258, 6 bytes: x, y, dx, dy); start position = corner + DS:d03f table (x,y) wrapped to the size (x += x0 - x1, while > x1), direction by (30-k) & 3: 0 (+1,+1), 1 (-1,+1), 2 (+1,-1), 3 (-1,-1); per step x += dx, if > x1 / < x0: dx = -dx and clamp to the edge; same for y. Drawing: d422 one pixel on the level image, its color is the type's palette index (1..4, [26e6]).
- Native: Level::beams, Game::beamStep / initSparks / sparkStep (sparks stepped for beams on screen), main.cpp drawing (below the entities), EvBeam -> sound 9. Test: level 2, FURY_REPLAY (right + jump) FURY_REPLAY_START=3088,1808 -> the green type appears on the HUD.

## 76. ENTITY SYSTEM VERBATIM (1000:2fc9 and its subroutines) ✔ - src\entities.hpp, on the raw 0x698-byte records
- The native port works with the original DS addresses (EntCore::m = DS:7613..b803, W(si + 0x48) etc.); Game derives from it and provides the globals (virtual F = f78e, inWater = 490f, PX/PY = [2070]/[2072], hook, keys, camera, teleports, water rectangles). The old EntityDef-based approximation is gone (it even skipped the entities that start inactive - on 41 levels).
- Record and sub-record fields: see the header of entities.hpp. States: 0 inactive, 1 active, 2 disappears (the next frame's d93f sets it to 0), 4 teleporting, 0xa hit flash (one frame: d6d7 draws the mask in white and resets it to 1).
- Main loop order (0627..071f): 198c/178e clear -> d93f (old position = current, [36]=[34]) -> 2fc9 update -> 5361 entity teleport -> 1974 debris -> 1506 enemy projectiles -> d546 draw: type 0 -> 550d player physics -> 09a5 burst -> 643f crushing -> d5a9 draw: type 1 (harmless, then dangerous) -> 2481 shots -> 45c8 flame -> 65f8 zones (66d8 projectile, 6740 touch) -> 185e/1a4c/d67a draw: projectile, debris, type 2.
- f78e reads the VGA page: the terrain pixel + the pixels of the entities drawn SO FAR (for masked drawing per the mask, for [+4]==0 the full byte-rounded rectangle). So the physics sees type-0 entities (platforms, crates), the shots and the touch test see type 1 as well, 2fc9 / 1506 see neither. On empty tiles (e.g. coin) the pixel does not count. Native: Game::entLayer + entPixel.
- 2fc9: activating an inactive entity: player box inside the +0x10 rectangle / outside the +0x18 rectangle / position of another entity (+0x20..0x32; the original uses the sub-record +0..+6 fields as the box here - wrongly, but that is how it is). When active: water level ([522b] += / -= sub-record +0x38..0x3b), wind switch (+0xb: bit6 = disable, otherwise enable), 37e7 animation (period 6 - speed), 3e6a movement, for a gravity sub-record (+0xa) 3b16 pushing / 3d8b rope pull / 38af support / 399b falling (water: 0.5 braking + splash, landing 0.8 rebound, sound 11) / 3555 teleport, 143c shooting, 4036 arrival, 361e goal conditions, 33a5 falling out.
- 3e6a: speed < 3: [50] countdown (from 5, steps 1 when below 2+speed); otherwise step = speed-2. Type 0: per axis (x first), the step decreases down to 1; 1 and 5 (x3): the DS:c46f 24-direction table (15a8 sectors: dx > dy*4, *3, *2, /2, /3, /4) in quarter pixels ([5e],[60], x = [5e]>>2); 2/3/4: following the player 1 px at a time + 33bf push-out from the terrain.
- 4036 arrival: tolerance max(speed-3, 0), for type 5 (tolerance+1)*3; the target = [66] (forced) or sub-record +4; snaps to it, sub-record = target, [58]=0, [50]=[52]=5 (the [53] timer also 0), [66]=-1; the new sub-record's +0x36 -> state 2 (the rest of the frame is skipped); +0xc -> activates an inactive entity.
- 361e (if [66] == -1): player in (+0x10 -> target +0xe) / out (+0x1a -> +0x18), other entity in (+0x24 -> +0x22) / nowhere (+0x2e -> +0x2c), timer (every 3rd frame [53]++, = +0x9a -> target +0x9b), water surface in the sub-record's +0x40 rectangle -> target +9.
- Shot (2481): x += vx; the first entity in state 1 with nonzero health, if x in [e.x-16, e.x+(x1-x0)-8], y in [e.y-7, e.y+(y1-y0)] (the frame rectangle is sub-record frame 0) -> with [+4] 0xa, sound 21, health (byte) -= damage, <= 0 -> state 2 + burst (09a5: over 10 frames one debris cloud each per the DS:d3cf table, size = +0xa); otherwise outside the screen band, terrain (x+4,y+3), water (x+4,y+3) -> disappears; terrain (x+8,y+4), (x+12,y+3) -> debris (191d, sound 20).
- Enemy shot (143c): timer (6-[68])*16-12 frames, the shot point relative to the sprite rectangle (sub-record +0x3c), kind [6a]: 2 right, 3 left, otherwise a direction aimed at the player (4: double, 5: triple speed). 1506: movement in quarter pixels, debris at a wall, disappears off screen. 66d8: within the player's 18x18 surroundings -> death. Image: SPR99 (256,0) 8x4, mask 4 rows lower; debris SPR99 (frame*16, 0) 16x16, mask +16 rows.
- 6740 touch: state 1..3, danger bit for the type (1->2, 2->8, 3->4, 4->1), [34] != 0 (drawn), box overlap, AND one of the player's 4 extreme points (L,T+8), (L+15,T+8), (L+8,T+15), (L+8,T) is solid on the page. 643f crushing: a type-0 entity above the head / below the feet / at the side moved toward the player and according to 81ff there is no room there -> death.
- Teleport of a gravity block (3555/5361/53ff): one at a time; 31 frames between source and target center (weight = frame/32), z = DS:d34f, the pixels with perspective (40000/(z+400)/128). Rope (7045): the anchor in a moved entity -> anchor and player move with it.
- Verification: tools/democmp.sh 0 -> demo 1's player path matches up to frame 388 (previously 234); tools/entcmp.py with the probe38 (0..240) log: every entity matches in every frame (including the 0xa flash on frame 193). The discrepancy at frame 388 is the approximate port of the hook (type 3).
- Still missing: the splash droplets (44ea, only the sound is there), the idle "pushing" poses (pushPose), the effect of the water-level shift ([522b]) on the water rectangles (0deb).

## 77. INVISIBLE ENTITIES, ENTRY ANIMATION, SPIRAL (reported by the user) ✔
- BUG (after section 76): the DS address of [34] (visible frame) is above 0x8000 from the 2nd record on; read back as signed, the drawing and the entity-layer collision got a 0 rectangle -> entities after record 1 (e.g. the passable / disappearing secret walls, plants) were not visible. Fixed: UW(si + 0x34).
- Entry animation (e354, state 3 of the level start): in frames 65..76 the SPR99 32x32 frame of the DS:1fc7 table (8,12,16,20,24,28 -> x = value*8) (y=0, mask y=32), every two frames, at the top-left corner of the start position (or checkpoint, [74af]); at 0x46 (frame 77) the furball appears ([204f+0xc], AFTER 2fc9, hence playerOn = intro == 0). Quick entry ([558c]=1, re-enterable bonus entrance, 6975): in state 0 immediately in place, state 3 (animation) is skipped -> native intro = 65, entryAnim = false.
- Spiral (secret bonus entrance, 49e8/4a27): the k-th particle in frame t gets the (dx, dy) pair at byte [4t + 4k] of segment 0x365a (si = 2k, di = [1eff] + 2k, the sum of the two); the native one used 4t+2k so far (which did not give a spiral). The table is now the full 8 KB (emu\seg365a.bin).
- Before the entry animation (frames 0..64) the furball is not visible (the native one drew it in the particle branch so far); after the spiral (49e8 -> 54ff) also not until the transition (Game::hidePlayer).
- Not yet: the "ghost image" on the page of entities with [+6] == 0 (never erased) when their state changes.

## 78. EXIT EFFECT (1000:e539, state 6) ✔
- After the exit (68a6: [1fb9]=6): sound 7; 41x25 displacement map (byte column x, 8-row block y; u = x-20, v = y-100): offset = (-u - (v>>6)) rows + ((v>>3) - (u>>3)) bytes. Over 63 frames ([21ed] 0x3f -> 0): the page window (41 bytes x 200 rows, at the camera position) is cleared to black, every byte of the previous frame's image (8 pixels, 4 planes: write mode 2, bit mask 0 = latch copy) goes to the place given by the map (the map row changes every 8 rows), 7+7 bytes of the middle column (byte 20) shift by one row (up toward 0x70, down toward 0x64); meanwhile the palette darkens (10970, DAC = color*[21ed]>>6). Then: VIE, save, next level.
- Native: main.cpp in the first frame of levelDone (on the screenshot); test: FURY_EXITFX=<frame> FURY_TP=1208,136 fury.exe <folder> 1 300 x.ppm.

## 79. TYPE-SWITCH ANIMATION FIX + BODY-COLOR REPAINT
- 4ace: spreading out (1871=0) uses the 4b1c loop, which adds the push TWICE (d2a3 table, (t+k) mod 24) -> steps 0..10 are double, step 11 (transition into orbiting) single; orbiting (1, 2) single; the 2->3 transition frame (step 11) and the reassembly (12..22) double, done after 22. The native one only doubled the reassembly so far.
- 6229 / 62fb: the index-1 (body) pixels of the 208x336 part of the player sheet (SPR00) are put into a list once (5489 pixels); in the reassembly frames 3000 pixels/frame get the new type's color (62fb, 4ae9), at level start all of them (ee98). Native: main.cpp recolOrd/recolT (gradual repaint over 2 frames).
- The beam (6bf5) only toggles availability, it does NOT switch type: the furball's transformation is always the DOWN-button switch.
- The crumbling rocks of level 2 (entities 1..6): sub-record 0 -> player in the (x+8..x+24, 79..80) rectangle -> 1 (5 frames, anim. speed 3, timer 4 -> 2) -> 2 (+0x36: disappears); the terrain below them has holes. Native test: FURY_TP=912,60 -> disappears by frame 100, the player falls.

## 80. ROPE (type 3) - SURVEY, drawing done
- Drawing (d1fe -> d33a / d422): the rope point chain (DS:1412, 10-byte records: x, y, angle, ?, length; [1410] = number of wrap points); the segments are Bresenham lines, pixel colors 13 / 14 alternating ([26e6] = 0x0d0e, xchg per pixel and per segment); not below the level bottom. Erase: d2a2 (the previous chain from the DS:1606/1608 copy, with background restore). Native: main.cpp (still only anchor -> player, y+3 for the side rope).
- Full physics (NOT yet verbatim in native): ce6d launch (gravity entity standing 9 px to the side -> [208e] side rope; otherwise ([208c]) the rope flies up / diagonally), c68e wrapping (b9d6: searches for a terrain pixel in the triangle of the old and new player position and the anchor, with self-modifying code), c7c1/cca6 unwrapping (centroid of the 4x4 terrain pixels around the corner point and the sign of the rotation direction), 6e5a/7045 a moving entity carries the anchor, 7092 tangential velocity, 70f0 position from the angle ([2068], [2090] length), 7149 back on collision (-0.8 angular velocity), 6e14 side rope: max 16 px, 7292 platform collision, d12c..d1fd release (shot from angular velocity). Variables: [2078]/[207a] anchor, [2064] length, [2066] angle (1/64 half degree), [208a] angular velocity, [208c] 0/1/2/3 (3 = release), [208e] side rope. Sin/cos: DS:c4ff / ca9f (d25e / d27f).
- Gaps found along the way: b890 swimming (water: [209a] 1..3, buoyancy, 0.8 braking, splash), 71ec spring (sub-record +0x37: vy = -300, -390 with UP).
- DOTTED BLOB (the user's video, level 2, after the second green beam) = df2d: after drawing the player, if the current type is no longer available ([b805]/[b807]/[b809]/[b803] == 0, e.g. the beam took it away), the all-color-0 16x16 image at SPR99 (272, 96) or (296, 96) is drawn onto the furball through the (…, 112) checkerboard mask (the two masks alternate with the parity of the clock [b8eb]) -> every second pixel black, a flickering dotted disc. Native: main.cpp; test: FURY_UNAVAIL=1.

## 81. ROPE VERBATIM ✔ (src\rope.inc) + moving platform, spring, swimming
- Launch (ce6d, at the end of the frame, 0707): on FIRE edge ([2205] latch), type 3, normal state, no switching, [209a] < 2. On the ground first a side rope (X+9, then X-9: stationary gravity entity -> [208e], the player's point y+3), otherwise the anchor steps upward from the player's center while solid (f78e); RIGHT/LEFT: diagonally, after 70 rows both buttons are cleared and it restarts vertically; 100 rows / level edge / y < 0 -> none (sound 15). Hit: [208c] = 1, sound 16 (side rope: 17). Length = ceil(sqrt(d²+1)), min. 10; 7092; angle 0 (LEFT +0x1680, RIGHT -0x1680).
- Holding (d12c): without FIRE, or if the anchor is not solid (for the side rope |y - anchor y| > 4) -> release: pendulum: v = w*r/0xe8, vx = cos*v/640, vy = -sin*v/640 (DS:c4ff / ca9f tables: src\sincos_tab.hpp), [208c] = 3; the next frame's d2a2 erases everything.
- Swinging in the physics: 77fe (no jump, w *= 0.95 / 0.98, [2090] = r; UP: shorter (> 10), DOWN: longer (< 100)), 7092 (the tangential velocity component -> [2088], v = 0), 79c6 (w += [2088], [2068] = angle + w), 70f0 (position = anchor + r * (sin, cos) / 20), collision resolution, 7149 (if it moved it: back to the old angle, w = -0.8w), 6e14 (side rope: max 16 px), 7292 (the player's corner inside ANOTHER moving solid entity -> release), 6e5a (the chain's points with a moving entity; mixed -> release).
- Wrapping (c68e, 06e0) after the 06a3 angle change: b9d6 rasterizes the triangle of anchor / current / previous player position (two branches by angle: downward left to right, or upward right to left; 8.8 fixed-point edges, with bp per half-triangle), the candidate pixel's color is 0 or >= threshold, > 4 from the anchor (Manhattan), not an "empty" tile, and the cross product with the rotation-direction sign; selection via self-modifying code: min/max cx (position within the row) or min/max bp (the row) according to the angle quadrant and rotation direction. New point if the length > 6; the point stores the old angle, the angle change and the old length; w *= old/new length.
- Unwrapping: cca6 (rotation opposite to that at wrapping, and the angle passed the wrap angle) and c7c1 (centroid of the solid points of the 24-pixel ring around the anchor and the player on the two sides of the anchor-previous point line) -> old angle / length restored, w and the angle remainder scaled by the length ratio.
- Drawing (d1fe): the chain segments, color 13/14 per pixel, one more swap per segment.
- 73cf moving platform: the foot point (Y+8) inside a moving (speed != 0) solid entity -> x and y move with it (when carried upward the rope releases); Y+9..13 -> y with it; Y+14..19 -> half of y. [26dd] forbids type switching. (The native one only had an invented "carry" so far.)
- 71ec spring: entity under the feet (Y+9), sub-record +0x37 -> vy = -300 (UP: -390), [558b]: no vy limit until the next landing.
- b890 swimming: (L+7, T+6) inside a water rectangle -> [209a] 1 (surface) / 2 / 3; 77fe does not run; buoyancy -3, LEFT/RIGHT +-9, UP -8 (not at the surface), type 4 DOWN +8, 0.8 braking; splash on entry (sound 10).
- End of teleport: 4d9a clears it in the next frame -> one more frame without physics (p.cool = 2). End of death: vx = vy = 0.
- RESULT with the demos (emu\demo_oracle4.txt, all three demos): DATA53 matches frame by frame up to frame 883 (previously 388), DATA36 up to death (frame 2763), DATA25 up to death (556). DATA53 frame 883 (emu\probe39.py: the VGA page on entry to 550d; natively FURY_PIXDBG=<xf>): in the original 3 pixels on the page differ from the clean level image - a 14 (solid) at (349,56) and two 4s -, "garbage" left over from earlier drawing (particle / spark / rope), which the collision also sees. The logic of 81ff and 7e00 is identical. Imitating it exactly would require a full drawing/erasing model of the two VGA pages - not implemented.

## 82. CLIMBING OUT OF WATER + DIGGER POSE (reported by the user: on level 3 the red one cannot get out of the water; rock breaking has no animation) ✔
- 582f (start of the 550d chain): at the surface ([209a] == 1), LEFT (vx < 0) / RIGHT (vx >= 0) held, if (X-8..X-12 / X+8..X+12, Y-2) are all solid and above them (Y-3) is free -> [2094] = 0x56 / 0x57. In that case 550d runs only the animation instead of the physics (5522 -> 55a1 -> 8390): 83ee / 846a, 12 frames, in the first 7 the sprite climbs 1 px diagonally each; at the end the player = sprite + 7 (y - 3), on ground, [209a] = 0, vx = -/+ 0x20, then rolling (0x15 / 0xb). Sprite: 0x56: [2190] 0x3c03 + 3*i; 0x57: 0x3718 + 3*i, at the 5th 0x3c00 (i = (frame-1)/2).
- While swimming 77b1 does not run, and the upward checks (7dd5, 803b) have 8 steps instead of 6.
- End of death (4d4e): because of the particle erase (4ff3) and the end check (4d9a), [1fb9] = 0x10 (vx = vy = 0) happens 2 frames later -> every frame of the DATA36 and DATA25 demos matches.
- Digging (5a36): on FIRE edge ([2205]), sound 14, the pose ALWAYS ([2094] 0x53 down / 0x54 right / 0x55 left), 2 frames: 84f4/8539/857e - frame 1 [2190] 0x67c6/0x67cc/0x67d2, the sprite 8 px toward the digging direction; frame 2 +3, 4 px; then 0. Codes >= 0x4ec0 come from the lower part of the sheet: x = ((v-0x4ec0) % 0x500 / 3) * 16, y = (v-0x4ec0) / 0x500 * 32 + 472 (measured on the sheet; the pose rows at 600, 632, 664).

## 83. SWIM ANIMATION (reported by the user: the blue furball has no swim animation) ✔ - main.cpp
- Swimming states of the state machine (28f0:0 table): 0x28 (floating, [2190] 0x24) -> DOWN 0x50 / UP + deep ([209a] >= 3) 0x32 / LEFT 0x4a / RIGHT 0x40. Animated: 0x33 (up, 0x18, [2098] += -vy, a frame every 0x80, 4 in a cycle), 0x3c (right, 0x1400, += max(vx, 0x20), 8), 0x46 (left, 0x1900, -= min(vx, -0x20), 8), 0x51 (down, 0x518, += vy, 4). Transitions (one frame every 3 frames, forward to the 3rd/5th or back to -1): 0x3e/0x41 (0x2d00), 0x3f/0x42 (0x2d12), 0x48/0x4b (0x2d09), 0x49/0x4c (0x2d1b), 0x32/0x34 (0x3200), 0x40/0x43 (0x3209), 0x4a/0x4d (0x3212), 0x50/0x52 (0x1418). At the start of every state: if no longer in water ([209a] == 0 and rope or not a water point) -> 0x26 fall. Sprite: x = ((v % 0x500) / 3) * 16, y = v / 0x500 * 32, v = base + 3 * [2096].

## 84. LEVEL SELECT (native addition, requested by the user) ✔
- In the main menu the L key (the "L LEVEL SELECT" caption at the bottom of the menu) opens the selector: LEFT/RIGHT +-1, UP/DOWN +-5 (repeats when held), ENTER/FIRE/SPACE starts, Backspace goes back. Level index 0..0x50 (the main levels with world map, DATA01..DATA81); the default value is the current slot's progress. Starting is the same as a new game (world map, presentation, 5 lives); it does not overwrite the save. Native: Front::levelSelect, Front::pickLevel -> main.cpp beginLevel. Test: FURY_FRONT=1 FURY_KEYS="…,<t>:L,…" (the script also knows the L and b keys).
- (85) The bubble blowing of type 4 (blue) (45c8) works only in water: [209a] >= 2 (not at the surface); the native one blew anywhere so far. The bubble's start position varies with the swim pose (DS:1c97.. tables) - not ported yet.

## 86. SPLASH DROPLETS (1000:44ea / 4555) ✔
- Start (44ea): if the impact velocity [2062] >= 0x40: sound 10, the number of droplets [199b] = (((vy-0x40)>>4)+1)*4. Into the free (+0xc == 0) slots of the 40-slot table (DS:199d, 0x13 bytes/record, end 0x1c95): vx/vy = DS:c3cb (signed byte pairs, by slot index, advances on occupied slots too), y = [1999]-1, x = [5591] (+15 if the remaining count is odd). The counter also decreases on occupied slots.
- [1999] = y0 of the WATER RECTANGLE (after 490f si points to the rectangle; [si+2]). Callers: player b904 (only if it was not in water in the previous frame, [18ab]==0; [5591] = left edge of the box), entity 3a18 (x = center of the sprite - 7). Fixed: the native one passed the entity's +2 field before.
- Movement (4555, in the main loop 0688, after 4210, before 49a4): x += vx, y += vy, vy++. Ends if y+2 >= level height, solid entity (757b), terrain (f78e) or water (490f).
- Drawing (the general draw list at 1fd7, dd8d): +8 = 0x250 (SPR99 256,14), +0xa = 1 byte (8 px), +0xb = 2 rows, +0xd = 0x2a0 mask (2 rows lower). Row length 40 bytes (calibrated with the 0x20/0xc0 pair of the 185e projectile).
- Native: Game::drops / splash / dropsStep (game.hpp), drawing main.cpp; cleared on respawn (db1d). Test: FURY_TP=80,300 fury.exe <folder> 3 99 image.ppm (the droplets after frame 97). FURY_WATERDBG=1 prints the water rectangles. The demos are unchanged.

## 87. THE BLUE FURBALL'S BUBBLES (1000:45c8 / 4772) ✔ - verbatim
- Start (45c8): [26e8]==1 (FIRE; otherwise [13f4]=0), [558d]==4, [b803]==1, [209a]>=2 (underwater), [1fbf]==0, [1fb9] 4/5. A free slot on the DS:c445 pointer list (20 records, 0x19 bytes, +0xc==0), dbde (onto the draw list, state 1).
- Sound 0x16 if [13f4]==0; then [13f4] = 5 + (([2070]+[2072]+[b8eb]) & 3); always [13f4]--.
- Direction: DS:1c97..1cb7 (dx, dy) according to [2094] (swim pose): 0x28 (0,0); 0x32-34 (0,-17); 0x3c/40/43 (25,0); 0x46/4a/4d (-25,0); 0x50-52 (0,17); 0x48/4b (-15,-15); 0x49/4c (-15,15); 0x3e/41 (15,-15); 0x3f/42 (15,15). In other poses si points to the record ([si],[si+2] = the slot's old x,y).
- + random: DS:c41b byte pairs (40 of them, terminated by 0x9c), index [1c95] += 2. Start position ([5591]+7)*2, ([5593]+7)*2 (half pixel), +0x17 = 0.
- Movement (4772): vy--, vx toward 0 by 1; x = x2>>1, y = y2>>1. Hit: entity +8 != 0, state 1..3, x >= ex-3, y >= ey-3, x <= ex+width-8, y <= ey+height -> +4 != 0: state 0xa; sound 0x15; +9--; <=0: state 2, 2608, score. Otherwise f78e(x+1, y+1) solid -> end; 490f in water -> +0x17 = 1, stays; without water -> end. End: if +0x17 == 1: [1eaf] += 5; state 3.
- Drawing (1fd7 list): +8 = 0x160 (SPR99 256,8), 8x3, mask +0xd = 0x1d8 (256,11).
- Native: Game::flames[20] / flamesStep(in) (game.hpp), pose2094 from main's swim pose; replaces the earlier approximation (direction computed from the buttons, without leaving the water, drawn ring). The meaning of [1eaf] is unknown (bubbleScore). Test: FURY_FLAME=1 FURY_TP=80,360 fury.exe <folder> 3 101 image.ppm (prints the bubbles).

## 88. WATER-LEVEL CHANGE (1000:0deb / 0f28 / 0a28) ✔ - verified with the emulator
- Used by 24 levels (FURY_WATERDBG=1 prints: "wlv ent ... sub ..."). The entity sub-record's +0x38/0x39 (+) and +0x3a/0x3b (-) fill the [522b+2k] budget every frame (32cf).
- Init (0deb, part of ed82 -> ef7c: level start, respawn, return from bonus): budgets 0; for every water rectangle the file's y0 ([523f+2k]) is saved, then the surface = the first (row-major) point where 11 adjacent page pixels have color [b8e9]; y0 = its row (if none: y1+1). 0db8 (before the bonus save): y0 = file value.
- Per frame (0667 -> 0f28, k = 0..9, rectangle -1 skipped): budget > 0 -> draining: if y0 > y1, budget = 0; otherwise the number of page pixels of color [b8e9] in row y0 x0..x1-1; if <= budget: budget -= count, 12fe (screen: row [b8e9] -> [b8ea]), 09ef (row onto the b943 list, 0), y0++. Budget < 0 -> rising: if y0 <= file y0, budget = 0; otherwise the pixels of color [b8ea] in row y0-1; if count <= -budget: budget += count, 139d (screen [b8ea] -> [b8e9]), y0--, 0a04 (list, 1).
- The page (collision, planes 1405..140b) is updated in the NEXT frame (0664 -> 0a28 -> 10fa / 11fc, with the same color condition).
- [b8e9] = file 25428 (switchByte), [b8ea] = file 25429 (waterAir). The rectangle indices (0..9) are in Level::waterIdx (the -1 ones skipped).
- Native: Game::waterInit / waterStep / waterApply, ovRam (page) / ovDisp (screen) pixel overrides; solid / pixColor read the page, main draws the screen.
- Verification: emu\probe40.py (py 3.14, unicorn) -> emu\water_oracle.txt; natively FURY_WATERLOG=1 (W lines). All 53 changes of demo 2 (DATA36) match frame by frame (2418..2471), as does the surface at the start of the level in all three demos. The run is slow (~1 hour to the end of demo 2).

## 89. IDLE STATE (1, 1000:8710..9c0e) BY MACHINE TRANSLATION + pushPose ✔
- native\tools\asm2cpp_idle.py: emu\seg1000.asm 8710..9c0e (1526 instructions, 234 labels) -> native\src\idle8710.inc (Game::idle8710). Per instruction: ax/cx/dx, cmp -> (ca, cb), jcc -> goto, div cx 32/16; the DS variables via Game::IR/IW (members 2094/2096/2098/2190/18a3/189d/189f/18a1/1899/189b/513d/21ef/21f1; 2070/2072/2060/2062/209a/558d/b805/26e8 from the game state). call 8318 = nothing (main draws), f78e = F with entLayer=1 (55a1: after d546), d25e = sine table.
- The variant ([18a3]) is deterministic: d25e(position + [189d]) mod 9 (type 3: 10); for type 4 [1899] / [189b] (560a: active entity nearby, left / right; the 2nd branch uses +0x4e in the original) override it; [189f] (600 after digging) and [18a1] (600 after swimming) - both decrease every frame (83aa/83b5).
- Type 2 next to a wall (8ce2): if (x-8|x-9|x-10, y) is solid: 1 px toward the wall, 6 frames 0x4124, then 0x4603 ([2098] jumps from 0x65 to 0xc9, and stays there while the wall is solid); if the wall moves: 0x4606..0x4612 pushing, then back. To the right 0x5dc0 / 0x5dc3.. likewise.
- pushPose (3b51..3bcc): [2094] == 1 and [2098] >= 0xc8 -> [2190]; the 3b16 push in pose 0x4603 / 0x4609 (x-1) and 0x5dc3 / 0x5dc9 (x+1) pushes even without a button, and does not move the player.
- Main: S_SLEEP = [2094] == 1 (9c81: [2098] = [2096] = 0), g.idle8710() every frame, exit if [2094] != 1; drawing v = [2190] + 3*[2096] (>= 0x4ec0: the second band, y = 472 + ...). The old idle_anim.hpp (rand) removed from the build.
- Verification: variant 7 of type 1 (0a27/0a2a/0a2d) and the wall sequence of type 2 (6 x 0x4124, then 0x4603) match the probe25 emulator measurement; demos unchanged. Test: FURY_IDLE=<type> FURY_IDLEDBG=1 [FURY_WALK=+-N] fury.exe <folder> 1 900 x.ppm. Pushing next to a pushable block not yet tried live.

## 90. LAUNCHER, DISPLAY SETTINGS, FILTERS, CONTROLLER (requested by the user) ✔ - src\video.hpp
- Settings (fury_settings.ini next to the exe, key=value): mode (0 window, 1 borderless fullscreen, 2 fullscreen at the given resolution), width/height, aspect (0 4:3 as on the original monitor, 1 8:5 square pixels, 2 integer scale, 3 fill), filter (0 nearest, 1 bilinear, 2 sharp bilinear, 3 scanlines, 4 CRT = bilinear + scanlines), scanlines (0..100), vsync, launcher, pad_jump, pad_fire, pad_deadzone.
- Video: window + SDL renderer + 320x200 streaming texture; present() computes the target (aspect), filters: bilinear = SDL linear texture scaling; sharp = integer-scale (ceil, max 8) nearest upscale to a target texture, linear from there; scanlines = a 1 x 800 pixel alpha overlay texture (4 samples per row, the bottom of the row darker) stretched linearly. Resolutions: predefined 4:3 ones + the SDL display modes (>= 640x480).
- Hotkeys (in the launcher, the menu and the game): F11 / Alt+Enter toggle fullscreen, F10 cycle filter (saved).
- Controller (SDL_GameController, hot-plug): D-pad or left stick (dead zone 40%) = directions; jump = UP or the configured button (default A), fire = the configured button (default X) or right trigger; Start = Esc (menu); in menus A / fire / Start = ENTER, B = Backspace, Y = L (level select); any button = "any key" (intro, demo).
- Launcher (Front::launcher, with the game's font): before starting, if there is no level number argument (run.bat without parameters), not in test mode and launcher=1. Rows: start game, display, size, aspect, filter, scanlines, vsync, pad (name), jump, fire, launcher at start, quit. UP/DOWN selects, LEFT/RIGHT adjusts (applied immediately, live preview), FIRE = start / step. Esc = quit. Settings are saved when the launcher closes and on F10/F11.
- Test: FURY_FRONT=1 FURY_LAUNCHER=1 FURY_KEYS="120:d,128:r" fury.exe <folder> 1 200 image.ppm (launcher image); FURY_VIDEOSHOT=<ppm> saves the final, filtered output (even without a window). The default aspect ratio is now 4:3 (previously it filled the window at 8:5).

## 91. WIDE ASPECT RATIO (16:9 / 21:9) WITHOUT STRETCHING ✔
- Settings::aspect 4 = 16:9, 5 = 21:9; the playfield draw width is 240 * aspect ratio (with 4:3 pixel aspect): 426 / 560 (Settings::canvasW, main MAXW = 560). Menus and intermissions stay 320x200 (4:3, black at the sides).
- The game logic sees the 320-wide camera: camxL (g.camX2: projectile boundary, sparkStep: sparks move only in view) - the demos are unchanged. The draw camera = camxL - (w-320)/2, clamped to the level edges; if the level is narrower than the draw width: centered ((lw - w) / 2, may be negative; the tile loop starts from 0).
- HUD: centered with an hx = (w - 320) / 2 offset. Exit effect (e539): runs on the middle 320 columns, black at the sides.
- Video::present(px, w): the streaming texture width follows w; the target rectangle ratio is 4/3 * w / 320 (1.6 for 8:5 = square pixels); sharp bilinear: k = ceil(target / w).
- Test: fury_settings.ini aspect=4/5 + FURY_VIDEOSHOT; the PPM image width is the draw width.
- FIX (reported by the user: on a wide screen the disappearing rocks are only visible up close): the original does not draw active entities outside the 320-wide view ([34] = 0, d6d7/d7ef, markDrawn). On a wide screen main draws them in the side bands with their own current frame (frameRect); [34], the entity layer (collision) and the game logic are unchanged. Demos unchanged.

## 92. CURVED CRT FILTER (filter = 5, requested by the user) ✔
- Video::drawMesh: 32x24 grid (SDL_RenderGeometry, SDL 2.0.18+), vertices with barrel distortion: pos = c * (1 - K * c_other^2), K = 0.065 (the middle of the edges on the rectangle, the corners 6.5% inward); the texture is the sharp (integer-scale) upscale, stretched linearly. The scanlines on the same grid, the vignette (64x48 alpha texture, 0.7 * r^1.6) on the rectangle. Adjustable: scanlines (0..100); F10 / launcher "crt curved".
- Test: fury_settings.ini filter=5 + FURY_VIDEOSHOT.
- The amount of curvature is a separate setting (Settings::curve 0..100, default 40; K = 0.16 * curve / 100; fury_settings.ini "curve"): a new "curve" row in the launcher (active only with crt curved, steps of 10); row spacing 13 px (from 20) so that 13 rows fit.

## 93. GAME FOLDER LOOKUP (asked by the user: is it enough to put the folders next to the exe) ✔
- Order: 1. the 1st command-line argument (if not empty), 2. the "gamedir=" line of fury_settings.ini (if it contains DAT\DATA01.BIN), 3. the exe's folder (if DAT\DATA01.BIN is next to it), 4. the old installation (D:/ai/visszaforditasok/Fury of the Furries). run.bat now starts with an empty argument (fury.exe "" %1), so the automatic lookup decides.
- Needed next to the exe: the DAT, DEC, KMD, PIC, SND, SPR folders (from the original installation). The save (GAMEDAT.BIN) and the settings (fury_settings.ini) go next to the exe. FURY_PRINTDIR=1 prints the folder found (stderr).
- Tested: data next to the exe (junctions), ini gamedir, fallback, argument.

## 94. THE ORIGINAL INTRO (INTRO.EXE + INTRO.DAT) - ANALYSIS IN PROGRESS (requested by the user: faithful native port, at startup, before the menu)
- GO.BAT: intro -> lang -> fury.exe. INTRO.EXE (51 819 bytes, Borland C++ 1991, MZ, 0 relocations) is a standalone program; LANG.EXE is the language selector (the port is always English: DAT\MESSAGES.ENG).
- INTRO.DAT (1 351 205 bytes) container: per entry "2 bytes (size/flag?) + name\0 + data". Names: INTRO.KMD (the music, compressed after the name: flag-byte LZ - the "strings", "hard synth" texts are visible partially compressed), KALISTO.PAM / KALISTO.IMM (image), KAL.SND, KALA.SND, ATMO.SND, VAISSEAU.SND, PRECRASH.SND, CRASH.SND, GROGN(2).SND, PAFORT.SND, PAMOYEN.SND, BIP.SND, TINY..TINY6.SND, GRAT(2).SND, TINYBYE.SND, BAD(2,3).SND, BAYON.SND, MOVIELI.LMO / MOVIELI.LMH, MOVIELO.LMO ... The SNDs are raw AIFFs (FORM...AIFFCOMM ~22 bytes after the name); the KMD / images / movies are compressed.
- INTRO.EXE requests a VESA SVGA mode (INT 10h AX=4F00), handles the mouse (INT 33h), looks for an Adlib ("Adlib Card or FM shi?p not found!"). emu\run.py now runs it with the FURY_EXE=INTRO.EXE environment variable; emu\probe41.py (E2 class: INT 21h 2a/2c/44, Adlib detection 0x388) - by 8 M instructions it had not opened INTRO.DAT yet (handling of the VESA response / the 4F00 call is missing).
- Next steps: (1) decode the container and the LZ compression (the tool extracts INTRO.DAT into raw files); (2) the image (PAM/IMM) and movie (LMO/LMH) format; (3) the emulator with VESA support, reference frames + OPL / sound timing; (4) native player in the Frontend; (5) launcher switch.
- STEP 1 DONE (tools\introdat.py, tools\intro_lz.py, extracted: intro_extract\): INTRO.DAT record = name (12-byte field, the 13th NUL may overwrite the 'v' flag) + flag (0x76 'v' or 0) + u32 decompressed size + u32 compressed size + 1 mode byte (0 = LZSS, 1 = raw) + data; the next record follows directly after the data. 52 records, exactly to the end of the file. LZSS (Okumura): flag byte LSB-first (1 = raw byte, 0 = 2-byte reference), ring buffer 4096, initial write position 4078, pos = b0 | ((b1 & 0xf0) << 4), length = (b1 & 0x0f) + 3; the initial buffer content does not matter. Every compressed entry decompresses to exactly the given size (INTRO.KMD 9962: KMD header 08 05 7f 00 01 02 03 04 ...).
- Formats: .PAM = 768-byte VGA palette (6-bit); KALISTO.IMM = "LIBN" + u16 width + u16 height + 1 byte (0x20) + w*h raw pixels (the Kalisto logo 320x200, verified); .LMH = movie header: u16 frame count, u16 width (320), u16 height (200 or 48), u16 0, then per frame a u32 offset into the .LMO; .LMO = the frames (flag-byte RLE / delta - the frame decoder still needs decoding). Movies: MINTRO1..7 (.LMO raw, .LMH, .PAM) + MOVIELI / MOVIELO (compressed .LMO). Sounds: KAL, KALA, ATMO, VAISSEAU, PRECRASH, CRASH, GROGN(2), PAFORT, PAMOYEN, BIP, TINY..TINY6, GRAT(2), TINYBYE, BAD..BAD3, BAYON (raw AIFF).
- Remaining: the .LMO frame decoder; the INTRO.EXE main program (order and timing of movies / sounds / music); VESA / mouse / Adlib handling in the emulator (after opening "LIBSYS.ERR" INTRO.EXE starts a long computation, it has not got as far as opening INTRO.DAT: probably the PSP environment / the program name or memory allocation is missing).
- STEP 2 PARTIAL (tools\intro_lmo.py): frame = u8 type + u16 size + data. 0x10 = LZSS full image (the LZSS above, consumes exactly the given length), 0x00 = raw (MOVIELI / MOVIELO image 0), 0x02 = the previous image unchanged (1 byte), 0x01 = delta image: op bytes: 10nnnnnn = skip n pixels (consecutive skips add up; 0xbf = 63), 00nnnnnn = n raw pixels follow, 01nnnnnn v = n pixels of color v (n = 0: taken as 64). The sparse delta follows the rows with a stride of 320 (verified on the MINTRO7 diamond image: inter-row skip = 5*63 + 1 = 316 etc.). Fully consistent (the image ends exactly at the end of the bytes, only a skip at the end): MINTRO1, MINTRO2, MINTRO7, MOVIELO; for several other frames (MINTRO3/5/6, MOVIELI) the output overruns - there is another unknown op / condition. Running it in the emulator (INTRO.EXE) gives the exact semantics.
- STEP 2 DONE (INSTEAD of the previous "fill" assumption): INTRO.EXE is compressed with LZEXE 0.91 (header 0x1c: "LZ91"); tools\unlzexe91.py unpacks it (emu\intro_unpacked.bin, 116 352 bytes: code + data; DS = 0x156b0 in the unpacked image = 87728; from the start of the program: Borland C++ startup code, "mov dx,156b"). In the unpacking the flag word is reloaded IMMEDIATELY after taking out the 16th bit (per the stub), the "01" reference: distance = ((ah >> 3) | 0xe0) << 8 | al, length = (ah & 7) + 2 (if 0, the next byte: 0 = end, 1 = continue, otherwise +1).
- The delta-image decoder from the original routine (unpacked image 0x153a0..0x15489; intro_unpacked.asm; tools\intro_lmo.py apply_delta): op b0, n = b0 & 0x3f, b1 = the next byte; if the previous op was "01" (flag): skip n (the flag is cleared); otherwise b0 & 0x80: skip n; b0 & 0x40: ONE pixel = n + (b1 & 0xc0) (b1 is not consumed), flag = 1 (the next byte = skip); otherwise n raw pixels. The loop runs until the pixel counter >= width*height. EVERY frame of ALL 9 movies is consumed flawlessly (byte-exact, pos == total at the end), the MINTRO6 scene (three furballs) verified.
- LIBSYS: INTRO.EXE is built on Kalisto's LIBSYS library (LS_NbrAnims / Scenes / Blk / Sound / Mod / Music, FL_ANIM, FL_SCENE ...); "LIBSYS.ERR" is the error log. The table of sound names and the order of the movies are in the data segment (DS:0x1405 "MINTRO1.." names, 89133). Emulator: INTRO.EXE gets stuck at the LIBSYS memory allocation (No enough memory...), even a 120 M instruction run did not open INTRO.DAT - the main program logic has to be extracted by statically reading the unpacked image.
- STEP 3 DONE - THE ORIGINAL INTRO PLAYER (src\intro.hpp: IntroDat / introUnpack / IntroMovie; Front::originalIntro in frontend.hpp; audio: addSample / playSample / musicMem / musicGain; kmd: loadMem; Settings::intro + launcher "intro" row; main: before starting, if there is no level number argument and intro=1; test: FURY_FRONT=1 FURY_ORIGINTRO=1 fury.exe <folder> 1 <vsync> image.ppm, virtual time = vsync*1000/70):
  - The script from the main function of the unpacked INTRO.EXE at 0x3528..0x40bc (emu\intro_unpacked.asm): c9a:731(n) = n frames/s (period 1000/n ms), c9a:752 = wait until the next frame (ref = now), 72c:11eb = linear palette crossfade over ms (null = to black), c9a:685 = key (0x11b Esc = abort), 3388(frame, scene) = sound event table (DS:0x94 sound names, DS:0x2c4 (frame, sound) pairs per scene), 40b:3d3 = play sound, 476:109 = music (INTRO.KMD).
  - Sequence: (1) Kalisto: KALISTO.IMM (320x200, +9 header) + .PAM, fade-in 500 ms, sound KAL, MOVIELO (36 frames, 20 frames/s) then MOVIELI (21 frames, 15 frames/s, color 0 transparent, KALA at frame 4) at screen row y = 160 (the 48-row strip; in the original mode-X page flipping y = 160 / 460), 2 s wait + up to 2 s for a key, fade-out 1000 ms; (2) MINTRO1 (image 0, fade-in 500 ms, frames 1..n-1 THREE TIMES, 20 frames/s), then MINTRO2 (1..99, sound events from scene 0: 1 -> VAISSEAU, 79 -> ATMO), fade-out 500 ms; (3) MINTRO3 (20 frames/s, scene 1), MINTRO4 / 5 / 6 (15 frames/s, scene 2 / 3 / 4), MINTRO7 (3 frames/s, scene 5), at the end up to 3 s for a key; closing: 2000 ms fade-out (music volume along with it), the movie decodes into the screen buffer (delta images build on the previous state). Esc / Start: aborts (300 ms fade).
  - INTRO.DAT must be in the game folder next to the exe (A.dir/INTRO.DAT); if missing, the intro is skipped. "intro on/off" in the launcher. Verified: the Kalisto logo (letters, sparkle), the planet, the desert, the wreck, the furball scenes appear; the full intro is ~55 s.
- FIXES (reported by the user: black arc around the planet; the sound is not right):
  - Initial content of the LZSS ring: the original decoder (f50:797) fills the first 0xfee bytes of the ring with SPACES (0x20) (rep stosw 0x2020); because of the previous 0, 256 pixels in image 0 of MINTRO1 became black (the arc at the planet's rim: the references pointed into the not-yet-written ring). intro.hpp / intro_lz.py: init 0x20. (It did not matter for the DAT entries.)
  - .SND entry: u32 size (BE) + u16 sample rate (BE: 11000 / 8363 / 5563 / 4283 Hz) + u16 (0xffff) + sample; the KAL.SND sample is an AIFF ("FORM"), all the others are RAW signed 8-bit PCM (the previous AIFF reader discarded them, only KAL played). Audio::addRaw. The music tempo is the same (PIT divisor [63c] = 0x5d39 ≈ 50 Hz, as in the game).
  - FURY_DEBUG=1 prints the loaded intro sounds (name, sample count, frequency).

## 95. ANDROID PORT (requested by the user, 2026-11-28) ✔ (compiles, not yet tried on a device)
- Finished APK: `D:\ai\compiled\Fury of the Furries\FuryOfTheFurries.apk` (arm64-v8a, armeabi-v7a, x86_64; signed with a debug key, directly installable; ~8.4 MB, including the game files).
- Build (without Gradle, offline, using the Tristan port's method; NDK r27c, SDL2 2.30.11 source: `D:\ai\workdir\tristan\SDL2`):
  `sh native/android/build_native.sh` (libSDL2.so + libmain.so -> android/app/jniLibs), then `sh native/android/build_apk_manual.sh` (javac, d8, aapt2, zipalign, apksigner).
- Package: `org.furyport.fury`, `FuryActivity` (SDLActivity), landscape orientation (sensorLandscape), fullscreen.
- Game files: in the APK's `assets/fury` folder (DAT DEC KMD PIC SND SPR + INTRO.DAT, list: `files.txt`, last line is a timestamp). On first start (and with every new APK) they are copied to internal storage (`<internal>/game`, marker: `.files`). If `Android/data/org.furyport.fury/files/DAT/DATA01.BIN` exists, that folder is used.
- Settings (`fury_settings.ini`) and save (`GAMEDAT.BIN`): `userDir()` = internal storage on Android, the exe folder on desktop.
- Touch buttons (`video.hpp` Touch, merged into Pad, so they work in the menus, the launcher and the game): bottom left an 8-way cross (up = also jump), on the right stacked fire (red) and jump (blue, also selects in menus), top left menu (= Esc). Touching during the demo / "press a button" screens = button. The Android back button = Esc (SDL_HINT_ANDROID_TRAP_BACK_BUTTON).
- On desktop the touch buttons appear at the first touch (on a touchscreen machine); test: `FURY_TOUCH=1` + `FURY_VIDEOSHOT`.
- Open: not tried on a device (no connected phone / emulator system image); the launcher "display" and "size" rows have no effect on Android.

## 96. ROPE ABOVE 1024 PIXELS (reported by the user: level 2, green furball, gets stuck at x=1023, then the start of the level is shown) ✔
- Cause: rope.inc wrote the player position with `s16()` (signed 16 bit). For x*32 > 32767 (x >= 1024) it became negative (e.g. -965), the camera and the collision computed for the start of the level.
- In the original the position is an unsigned word (up to 2048 pixels). Fix: `u16()` in the p.xf / p.yf writes (rope.inc), and the 0x2070 write (idle8710) `(uint16_t)`.
- Test: `FURY_ROPE=x,y [FURY_ROPE_END=n]` (type 3, placed there on frame 30, RIGHT+FIRE). Level 2 980,140: the swing passes 1024 (x 1037..1087), the camera follows. Demos unchanged (DATA53 up to 883, DATA36, DATA25 to the end).

## 97. DARKENING ON BONUS TRANSITIONS (asked by the user: is there an effect at the bonus level exit) ✔
- In the original the bonus exit (689c/69a2 -> [1fb9]=0xe, e8a6) is NOT the exit effect (e539, only state 6). During the 63-frame wait 10970 runs every frame: the entire palette darkens (DAC = color * [21ed] >> 6), the player stands still. The same for entering a bonus (0xa, e79a) and time expiring in a bonus (0xd, e888).
- The native engine only had the wait so far. Now main.cpp darkens the full image (including the status bar) during pendWait with 6-bit DAC precision.
- Test: FURY_TP=968,200 FURY_TP2=80,8 fury.exe <folder> 62 <frames> (62 -> 163 bonus, f79 entry, f208 exit, f271 back to 62).

## 98. VERSION NUMBER (requested by the user) ✔
- The only place: `native/src/version.hpp` (`FURY_VERSION "1.0.0"`, `FURY_VERSION_CODE`). It appears in the launcher title ("fury of the furries v1.0.0"), in the window title (during play too: "Fury v1.0.0 - palya ...") and in the Android APK versionName / versionCode (build_apk_manual.sh reads it from here). For a new release change it here, then build.bat + the android build_native.sh / build_apk_manual.sh.

## 99. PUBLIC RELEASE (v1.0.0, GitHub) ✔
- Repository: https://github.com/ewing002/fury-of-the-furries-native (public, source only, English). Release v1.0.0: `FuryOfTheFurries-1.0.0-windows.zip` (exe, SDL2.dll, libwinpthread-1.dll, README.txt, licenses) and `FuryOfTheFurries-1.0.0-nodata.apk`. No game data in either.
- Android without data: `SetupActivity` (launcher activity) checks Android/data/org.furyport.fury/files, files/game and assets/fury; if none has the data it shows "Select game folder" (ACTION_OPEN_DOCUMENT_TREE, no permission), finds the folder with DAT up to two levels down, copies DAT DEC KMD PIC SND SPR + INTRO.DAT (names upper-cased) to files/game, then starts FuryActivity. `NODATA=1 sh build_apk_manual.sh` builds this APK; without NODATA the data is bundled (private build).
- Windows without data: message box (no hard-coded fallback path any more). `fury_settings.ini` keeps `gamedir=` when saved.
- Release folder (not in git): native/release.

## 100. LAUNCHER (PC + Android), LANGUAGES, MANUAL, OWN ART (v1.1.0) ✔
- Built after the shared port launcher of Walker (`D:\ai\workdir\walker-amiga`, `docs\launcher-howto.md`). One exe: `fury.exe` without arguments (or `--launcher`) opens `src\launcher.c` (on `src\port\lui.c`); Play starts `fury.exe --play`. Options: `--benchmark`, `--tune <fps>`, `--touch-edit` (Android: only the touch button editor), `--import <folder|zip>`, `--template`, `--game-template <code>`, `--import-texts <file>`.
- Settings: `fury.ini` (section `[fury]`, key=value; the old `fury_settings.ini` is carried over once). The same keys on Android (`files/fury.ini`, written by `org.portui.Ini`).
- Shared code copied from Walker into `src\port`: `lui`, `lang`, `osd`, `crt`, `bicubic`, `touchart` (touchart got TA_UP / TA_DOWN). lui change: a long title is shrunk to fit (measured once: lui's font cache holds only 12 sizes).
- Languages: `T()` (lang.c) for the launcher, the port's messages and the game. The game's MESSAGES.ENG lines are looked up in `lang\game\<code>.txt` (spaces around a line are kept for the menu alignment, `Messages::tr`); for de/fr/es/it the original MESSAGES.DEU/FRA/ESP/ITA (CP437) are the fallback. Accents: `fontLetter` (UTF-8 -> base letter + mark), `Front::accent` draws the marks in the glyph's brightest colour; the small 5x6 font shows the base letters only.
- Benchmark: demo 0 at full speed, frames 61..1560 measured, `benchmark.txt` gets "average, slowest 1%". Tune: 225-frame steps (25 skipped), filters bicubic -> nearest, effect from the chosen one down; `tune.txt` = "done target filter effect fps".
- Pictures: `tools\make_art.py` (Pillow, from code) draws `art\launcher_scene.bmp`, `art\fury.ico` and `art\android\res` (adaptive icon). Nothing is cut from the game's pictures any more (the old launcher_art.hpp, make_icon.py and the sprite-based Android mipmaps were removed).
- Android: `LauncherActivity` (extends `org.portui.PortLauncher`; pages Display, Sound, Touch controls, Controller, Game, Language, Game files; import routes the files by name into `files/game/<folder>` like launcher.c `target_folder`), `PlayMenu` (drop-down menu during the game), `FuryActivity` (own process, `renderText`, `openMenu`), `src\android.c` (JNI `nativeSetting` -> SDL user event `setting_event`, registered in main.cpp). PortLauncher got "Add a language" (phone language first, then all ISO 639-1) and the save buttons save the current language's file. `android\build_apk.sh` (was build_apk_manual.sh) packs the drawn icon, `assets\data\launcher_scene.bmp`, `assets\lang`, `manual.html` and the translators' lists (`tools\lang_templates.py`). minSdk 24.
- The port's own name is **OpenFury** (the picture rule: a logo uses the port's name, not the original's). `make_art.py` also draws `art\launcher_logo.bmp` (on black, which the launchers make see-through); the launcher title, the Android app name and the manual header use it; the subtitle names the original game.
