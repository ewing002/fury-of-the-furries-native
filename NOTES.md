# Fury of the Furries - átírás (reverse engineering) jegyzetek

Forrás: D:\ai\visszaforditasok\Fury of the Furries (csak olvasni, nem módosítani)

## Fájlformátumok (1. felmérés)
- PIC/, SPR/, DEC/ *.LBM : szabványos IFF ILBM (FORM....ILBM, BMHD 320x200/700, CMAP) - Amiga eredet, könnyen dekódolható
- SND/ *.IFF : szabványos AIFF (FORM....AIFF, COMM/INST) - 8 bites minták
- PIC/ANI.LBM : nem FORM fejléc, egyedi (később megnézni)
- KMD/ *.KMD : pályaadatok, egyedi, fejléc 2-3 bájt méret/paraméter + csempetábla (még ismeretlen)
- DAT/DATA*.BIN : 188 db, "byt4" fejléc (mind), egyedi tömörítés/szkript - még ismeretlen
- DAT/CDATA.BIN : 8373 bájt, ütközési/csempe-attribútum tábla (sejtés)
- LANG.DAT : szövegek/betűtípus nyelvenként, ENG/FRA/DEU/ESP/ITA az DAT mappában
- FURY.EXE : 16 bites valós módú MZ (580 KB), DOS/4GW nélkül

## Eszközök
- Python nincs telepítve (csak a Store-alias). Disassembler (Ghidra/ndisasm) nincs.

## Következő lépések
1. Python + Pillow telepítése, ILBM->PNG és AIFF->WAV konverter
2. KMD és DATA*.BIN formátum megfejtése (+ FURY.EXE disassembly Ghidrával)
3. Új motor: C++/SDL2 vagy Rust, először csak pályamegjelenítés

## 2. felmérés eredménye
- Python 3.12 + Pillow megvan: %LOCALAPPDATA%\Programs\Python\Python312\python.exe
- tools/convert.py: ILBM->PNG, AIFF->WAV  (kimenet: extracted\PIC|SPR|DEC|SND), 106/108 fájl OK
- SND/SAMPLE28.IFF valójában ILBM kép (extracted\SND\SAMPLE28_is_image.png)
- PIC/ANI.LBM nyers 320x200 8 bites kép, paletta ismeretlen (ANI_raw.png csak tipp)
- SPR*.LBM: sprite-lapok (320 széles), maszk-sprite-ok fehér alakkal, helyes dekódolás
- KMD fejléc: [a][b][0x7f|0x78][c] + b-1 db bájt tábla (értékek <= a+1, valószínű decor/csempe-index), utána adat.
  Méret nem egyszerű a*b függvénye -> a formátumot a FURY.EXE betöltő rutinjából kell kiolvasni.
- DATA*.BIN: "byt4" + 16 bites mezők (méret/szélesség?), tömörítés ismeretlen.
Következő: Ghidra (letöltés ~400MB + Java kell) a FURY.EXE betöltő/tömörítő rutinjaihoz.

## 3. Ghidra
- Ghidra 12.2 + JDK 25 (Temurin) telepítve; Ghidra: tools\ghidra-dl\ghidra_12.2_PUBLIC
- FIGYELEM: a Claude app AppData-t virtualizál -> Ghidra OSGi hibát ad. Megoldás: JAVA_TOOL_OPTIONS -Dapplication.settingsdir/cachedir (D:\ai\workdir\ghidra-settings, ghidra-cache), lásd tools\ghidra_import.bat
- ghidra-project\ : FURY.EXE importálva+elemezve. tools\ghidra_export.bat -> decomp\fury_decomp.c (373 függvény) és fury_asm.txt
- Következő: betöltő/tömörítő rutinok keresése ("byt4", .KMD/.BIN fájlnyitás stringek, INT 21h ah=3Dh)

## 4. DAT/DATA*.BIN formátum (MEGFEJTVE a FURY.EXE 1000:1d4c.. rutinjából, fury_decomp.c ~2740-3100)
- A fájlnév futásidőben épül: "dat\" + szám + ".bin" (NN = pálya/szoba száma).
- 4 bájtos tag: "byt4"(172 db) / "byte"(3) / "byt3"(3) / "byt1"(3) / "comp"(0 itt, 16 bites elemű változat). Az egyes tagek a kibontás után eltérő inicializálást végeznek (byt4: entitás-slot táblák nullázása, 10x10x0x9e méretű rekordok).
- Tömörítés (tools\unrle.py): 16 bites LE számláló n: 0 = vége; n>32000 -> (n-32000)x ismétlés a következő bájtból; különben n literál bájt.
- MIND a 188 fájl hibátlanul kibomlik (a fájl pontosan a 0 számlálónál ér véget). byt4 kibontva szinte mindig 25518 bájt (fix méretű rekord).
- Kibontott fejléc (hipotézis, adatból): u16 szélesség, u16 magasság (pl. 78x13, 46x21, 20x13), majd szélesség*magasság db 2 bájtos cella (csempe-id + attribútum). A maradék (~23 KB) entitás/ellenség/objektum-adat - még ismeretlen.
- Kimenet: extracted\DAT\DATAnn.raw
- Következő: tileset (DEC*.LBM csempeméret) és a cellák jelentésének tisztázása; KMD betöltő keresése (0x3c create/0x3d open a 1000:1d4c, 1000:2f35 környékén).

## 5. Pálya kirajzolás (MEGERŐSÍTVE)
- DATAnn.raw: u16 w, u16 h, majd w*h cella SOR-FOLYTONOSAN (row-major), cella = 2 bájt (col,row) a DECORxx.png lapon, 16x16 csempék (lap 320x400 = 20x25 csempe). (0,0) = üres.
- tools\render.py <DATA szám> <DECOR szám> -> extracted\level_NN_decMM_r.png ; DATA01 + DECOR01 = felismerhető sivatagi/kő pálya (78x13 csempe).
- Még ismeretlen: melyik DATA melyik DECOR lapot használja, háttér (égbolt), a maradék ~23 KB (entitások), CDATA.BIN (ütközés), KMD jelentése (hang/zene? 22 db, "KMD" = zenemodul?), animált csempék.

## 6. További felismerések
- KMD = zenemodul (a FURY.EXE-ben "kmd\*.kmd" lista: desert, forest(foret), village, montagne, chateau, machine, intro2, fin...). Nem pályaadat!
- DAT\MESSAGES.ENG/FRA/DEU/ESP/ITA/FRE = szövegfájlok ("TINIES II" - a játék munkacíme), sima szöveg.
- CDATA.BIN (8373 B), FDATA.BIN (600 B), SDATA.BIN (708 B): előjeles bájt-párok (dx,dy) -> valószínűleg mozgáspályák (ellenségek/ugrás/esés). NEM ütközés (korábbi tippem tévesnek tűnik). Nincs bizonyítva.
- DEMO1-3.BIN: demó felvétel (billentyűzet-lejátszás?), GAMEDAT.BIN 20 bájt (0xe9 kitöltés).
- A kibontott DATAnn.raw egy memóriakép (a fájl offsetje = memória offset a betöltő szegmensben): 0: térkép (w,h,cellák), 2032..7962 nullák (DATA01 esetén; a térkép mögötti puffer), ~7962-től 158 (0x9e) bájtos rekordok (entitás-szerű, ffff mezőkkel). A betöltő 10x10 db 0x9e méretű rekordot nulláz 0x5cfe-től -> ez a futásidejű entitástábla.
- Nincs még: ütközés, entitásrekord mezői, DECOR hozzárendelés (a DATA fájlok nem hordozzák egyértelműen), fizika, AI -> ezekhez a FURY.EXE játéklogikai rutinjainak soronkénti olvasása kell (373 függvény, 16 bites, névtelen).

## 7. Motor-szerkezet (olvasás közben)
- FURY.EXE: kézzel írt assembly, ~370 függvény Ghidra szerint, kódszegmensek: 1000 (243 fv), 89fa (87), 9c1f (24), 8dd3 (16), 2353 (adat+önmódosító kód: 0x9090 NOP-olás).
- Globális jelzők, nem paraméterátadás: bemenet (billentyű/joystick 0x201 port) -> [0x1f91..0x1f97] irányok, [0x26e8] tűz; 1000:4302 gyűjti össze, 1000:43bf a joystick-olvasó.
- EMS (INT 67h) lapozás + hang far-hívások (9000:cb5a) -> a port nem 1:1, hanem viselkedés-másolás kell.
- tools\allmaps.py: minden pálya kirajzolása (extracted\levels\*.png, levels_index.txt) - a DECOR-lap kiválasztása heurisztika, MEGBÍZHATATLAN (level_005 zavaros) -> a pálya->lap hozzárendelést a kódból/táblából kell kiolvasni.

## 8. DINAMIKUS ELEMZÉS (emu\run.py) + a pálya memóriatérkép
- emu\run.py: Unicorn-alapú 16 bites DOS-emulátor a FURY.EXE-hez (venv: tools\venv, unicorn+capstone). Stubolt INT 21h (fájlok), 10h, 16h, 67h(nincs EMS), port 0x3da/0x201/0x60, időzítő-IRQ (INT 8) injektálás szeletenként, régi vektor = IRET csonk (f000:0). Lefut az intrón át a demóig (demo1.bin, data53.bin, spr, decor06).
  Használat: cd emu; ..\tools\venv\Scripts\python.exe run.py <max utasítás>
  Memóriaírás-figyelő: Emu(watch={lineáris cím: címke}) -> kiírja ki írta (cs:ip).
- PÁLYA-MEMÓRIATÉRKÉP: a kibontott DATAnn (25518 = 0x63ae bájt) a betöltő (1000:1f26) szerint a DS (0x2907) szegmens 0x5595 offsetjére másolódik. => nyers offset X = DS:(0x5595+X), azaz Ghidra DS-offset − 0x5595 = mező a pályafájlban.
- Pl. [0x74ad] = raw[7960] (u16) = VILÁG-INDEX 0..9 -> DECOR = index+1 (1000:1c6b), zene (08be), hang/egyebek (f88f). Mind a 188 fájlban 0..9 érték. 0x74af = raw[7962] = entitásrekordok kezdete (SI=0x74af sok rutinban).
- tools\allmaps.py most a helyes DECOR-t használja: extracted\levels\level_NNN.png -- ELLENŐRIZVE (level_053: gyár-pálya hibátlanul, a háttérrel együtt).

## 9. Emulátor állapot / teendők
- emu\run.py gyors módban (debug=False) ~7M utasítás/mp; 300M utasításig a demó (data53) betöltődik, de a pálya-futás még nem indul: a mintavétel szerint az idő ~87%-a az 1000:fb04-fb29 időzítő-szinkron ciklusban megy (17a számláló mod 0x72 == 0x6d). Gyanú: a PIT-újraprogramozás/időzítő-modell vagy a billentyű-IRQ (INT 9 / port 0x60) hiánya blokkolja a demó/menü továbbmenetelét.
- Teendő: INT 9 injektálás (billentyű), PIT (port 0x40/0x43) modellezés, utána map-olvasó rutinok (ütközés) azonosítása probe1.py-vel.
- Android: a végleges C++/SDL2 újraimplementáció Androidra is fordítható (SDL2 támogatja); addig a DOSBox-alapú megoldás (Magic DOSBox, DOSBox Pure) vagy js-dos böngészőben használható.

## 10. Emulátor javítások + első játékmenet-felismerések
- Emulátor-hibák megoldva: (1) az időzítő-IRQ szeletkörön belül sosem látta IF=1-et (a szinkron-ciklus CLI/STI aliasing) -> lépésenkénti futtatás míg IF=1; (2) Unicorn natív összeomlás önmódosító kód miatt -> mu.ctl_flush_tb() minden szelet után (lassabb: ~0.7M utasítás/mp). Most a demók (demo1,demo2: data53, data36...) lefutnak 400M utasításon át. Futtatás: emu\probe6.py <utasítás>, térkép-olvasók: emu\probe1.py.
- INT 0 (osztáshiba) 1000:70de-nél előfordul (IDIV BX, BX=0 - 70c0 vektor-hossz rutin) - lehet emulációs eltérés, figyelni.
- ENTITÁSTÁBLA: DS:0x7613 .. 0xb803, 10 db rekord, lépés 0x698 (=1688 B) -> pályafájl raw offset 0x7613-0x5595 = 8318-tól. Mezők (rekordon belül): +0x00 byte (irány/típus-jelző), +0x01 byte, +0x0c word (állapot: 0=inaktív, 1..3 aktív), +0x48/+0x4a (x,y bal-felső?), +0x4c/+0x4e (x,y a másik irányhoz), +0x56 word = képkocka-index; a képkocka-rekordok a rekord +0xb2-től 0x9e (158) bájtonként: [0]=x0 (−1 = nincs), [2]=y0, [4]=x1, [6]=y1 (befoglaló doboz).
- JÁTÉKOS-ÜTKÖZÉS ELLENSÉGGEL: 1000:757b (byte[SI]==0 ág) és 1000:75eb (byte[SI]==1 ág): a játékos (DS:0x21ef, DS:0x21f1) pozíciója a rekord befoglaló dobozával összevetve -> AL=1 ha találat. Ezt kell portolni.
- További térkép-olvasók (csempe-ütközés/megjelenítés jelöltek): 1000:0ef1, 1000:1433, 1000:f7d3, 1000:236d(init), 1000:f851.
- Következő: 0ef1/1433/f7d3 elemzése (csempe-ütközés?), játékos fizika (mozgás-rutin a 0x21ef/0x21f1 írói), ellenség-mozgás (CDATA/FDATA pályák).

## 11. TÉRKÉP-SORHOSSZ = 78 (javítva!)
- A térkép-puffer fix 78 (0x4e) cella széles (1000:5cb2: index = y*0x4e + x, bázis DS:0x5599, 2 bájt/cella); a fejléc w,h csak a pálya valódi mérete. Max 78x51 = 3978 cella = raw[4..7960). Korábbi render (stride=w) a nem 78 széles pályáknál hibás volt; tools\allmaps.py javítva (extracted\levels\*). level_050 (46x21, jég) ellenőrizve.
- 1000:5c91 = csempe-kirajzoló: cella(a,b) -> (col,row) a DECOR lapon (16x16).
- 1000:0dd9 (+0ef1...) NEM csempe-ütközés: az ellenségek (DS:0x74d3) vonalát pixelenként a VGA-síkokból (4092/4892/5092/5892 szegmens) vizsgálja egy színindexre ([0xb8e9]).
- Csempe-ütközés jelöltek: 1000:f7d3 (7500 olvasás), 1000:5ebe, 1000:0abf (elemzendő).

## 12. JÁTÉKMENET-SZABÁLYOK (kódból kiolvasva)
- Csempe-azonosító = a cella 2 bájtja: AL = oszlop, AH = sor a DECOR lapon (a cella tartalma maga a csempe).
- GYŰJTHETŐK (1000:5eab, cella a [0x2188],[0x218a] csempe-koordinátán): AL==0 és AH==1 = ÉRME (lecseréli az üres csempére [0x518d]; számláló [0x1837]++, 100 érménél +1 élet ([0x1ef7], max 99) és [0xc]=1; hang 2); AH==3 = bónusz (pontszám [0xb8eb] += 900 (0x384)); AH==2 = extra élet (életek [0x1ef7]++, max 99). Más cella: nincs felvétel.
- ÜTKÖZÉS (1000:f78e "szilárd-e a (x=[0x21ef], y=[0x21f1]) képpont?" -> AL=1 szilárd, 0 szabad): határon kívül: x<0, y<0, x>=[0x2194] -> szilárd; y>=[0x2198] -> szabad (leesés). Csempe szabályok (AL=oszlop, AH=sor): AH==3: AL<=4 -> szabad, egyébként pixelteszt; AL==0: AH==0 -> pixelteszt, AH 1..6 -> szabad, AH>6 -> pixelteszt; AL==1: AH 4..6 -> szabad, egyébként pixelteszt; minden más: pixelteszt.
- PIXELTESZT: a csempe képpontjának 4 bites színe c (DECOR lap): c==0 -> SZILÁRD; c 1..7 -> szabad; c>=8: szabad ha c < [0x74b3] (raw[7966], byte), különben szilárd. (A (0,0) csempe teljesen 7-es szín = átlátszó "ég" -> az üres cella szabad.)
- Képernyő/segédek: [0x2194]/[0x2198] = pálya szélessége/magassága képpontban; [0x2196] = képernyő-sor hossz bájtban.

## 13. Pályafejléc-mezők és ütközés-ellenőrzés
- raw[7960] u16 = világ (DECOR=+1); raw[7962] u16, raw[7964] u16 = JÁTÉKOS KEZDŐPOZÍCIÓ (x,y képpontban; DATA01: 48,144 - a bal oldali talajon, ellenőrizve); raw[7966] byte = szilárdsági küszöb (9..13); raw[7968..] = (x,y,típus) hármas-rekordok (kijárat/ellenőrzőpont? - elemzendő).
- tools\solidmap.py <n> -> extracted\solid_NN.png: a kiolvasott szabályokkal a szilárd képpontok pirossal, kezdőpont zölddel. solid_01: talaj, lebegő blokkok, talapzatok szilárdak, oszlopok/háttér szabadok -> a szabályok hihetőek.

## 14. JÁTÉKOS-FIZIKA (részleges, 1000:77fe és környéke)
- Állapotstruktúra (DS): pozíció pixelben [0x2078]=x, [0x207a]=y; fixpontos [0x2070]=x, [0x2072]=y (pixel<<5, azaz 1/32 pixel); sebesség vx=[0x2060], vy=[0x2062] (1/32 px/képkocka); [0x2064] = a vy másolata/ugrás-segéd, [0x2090] = animációs/ugrás-lépés.
- Bemeneti jelzők (1000:4302 gyűjti): [0x1f91]=balra, [0x1f93]=jobbra, [0x1f95]=fel/ugrás, [0x1f97]=le; [0x26e8]=tűz.
- 1000:77fe (sebesség-frissítés, ha [0x209a]==0): ha nem "talajon" ([0x206e]!=1) -> vy += 8 (gravitáció). Jobbra: vx += 9, balra: vx -= 9 (lejtőn [0x557d]!=0 -> ∓6 korrekció). Ugrás: [0x1f95]==1 és [0x206e]==1 -> vy = -(|vy|) ... vy -= 0x5a (90) (ha [0x140e]!=0: vy = -0xba); lejtőn +0x43.
  Csillapítás: vx,vy,[0x208a] *= BX/100, BX=0x62 (98%), talajon ([0x206e]!=0) 0x5f (95%), lejtőn 0x62. Ha talajon és |vy|<0x20 -> vy=0.
  Korlátok: vy ∈ [-0xb0, +0xd0], vx ∈ [-0xd0, +0xd0] (kivéve [0x558b]==1 -> vy nincs korlátozva).
- 1000:77b1 (lejtő-ellenőrzés): (x>>5, (y>>5)+8) pont szilárd? ha igen: x+1 szabad -> vx += 6; x-1 szabad -> vx -= 6.
- 1000:5733: függőleges lefelé szkennelés (x=63-tól oszlop, y növekvő) - ~10000 hívás/demó: talajkeresés/árnyék.
- 1000:7045-7091: mozgó platform viszi a játékost (rekord +0x48/+0x4c, +0x4a/+0x4e különbség -> [0x2078]/[0x2070] += különbség (<<5)).
- Hiányzik még: a pozíció-integrálás (vx,vy -> [0x2070/72]) és a vízszintes/függőleges ütközés-feloldás sorrendje, állapotgép ([0x1fb9] állapotkód, [0x1fbf], [0x1875]).

## 15. ÜTKÖZÉS-FELOLDÁS ÉS POZÍCIÓ (emu\probe8.py: ki írja [2070/72/60/62/6e]-t)
- A játékos egy ~16 px széles, 8 px sugarú LABDA-szerű lény: a talajt a középpont alatt +8 px-nél vizsgálja (f78e).
- 1000:5733 / 5712 / 5828: TALAJ-JELZŐ [0x206e] beállítása: a lábsor (y>>5)+8 mentén x, x+1, x+2 ... pontokat teszteli f78e-vel; 5828 -> [206e]=1 (talajon), 5712 -> 0.
- 1000:7e00 FÜGGŐLEGES FELOLDÁS (ha vy>=0, esés): 5712-vel megnézi a talajt; ha beleért: y_fix = (((y_fix>>5)-1)<<5)+0x10 (1 px-et fölfelé a félcsempe-közepre, ismétli amíg szabad), majd POTTYANÁS: vy = -vy (ha pozitív) * 80/100 (restitúció 0.8); [0x557f/0x5581] oldalsó-érintés jelzők.
- 1000:7ee1.. VÍZSZINTES FELOLDÁS: 81ff = kitolási távolság (max [18ab]=8 px) a [18af],[18b1] irányban (1,0 / -1,0 / ...), a találat után x_fix = ((x_fix>>5) ± kitolás)<<5 + 0x10, vx = -vx*80/100 (falról is 0.8-szeres visszaverődés).
- 1000:81ff: "mennyi a behatolás" mérő: f78e-vel lépked a megadott irányban max [18ab] pixelt.
- A fixpontos pozíció pixelközép = (pixel<<5)+0x10 (azaz fél pixel): x_px = x_fix>>5.
- Mozgó platform (1000:7045), tolható blokk (1000:3d8b, entitás @0x204f), kilövés/hajítás (1000:ce6d: szög [0x2066], sin/cos táblák d25e/d27f, vx=cos*..., 0x280=640 skála) külön rutinok.
- Még nincs meg: a vx,vy -> x_fix,y_fix integrálás pontos helye (valószínűleg 1000:79c6/7a..., a "fx 79f0 / fy 79fa" írók, ill. 8062/807d függőleges ág), és az állapotgép.

## 16. POZÍCIÓ-INTEGRÁLÁS = 1000:79c6 (MEGTALÁLVA)
- Ha az állapot [0x1fb9] <= 5 (él/normál): x_fix += vx ([0x2060]); y_fix += vy ([0x2062]) (képkockánként, nincs dt); [0x208a] += [0x2088]; [0x2068] = [0x2066] + [0x208a] (az utóbbi három a forgás/szög-jellegű segédérték).
- Ha vy != 0: kész (a függőleges feloldás a 7e00 ágon történik). Ha vy == 0 és a régi pozíció (x, y+8) szilárd (talajon állt): LEJTŐKÖVETÉS: az új x-nél lefelé szkennel (y+8, y+9, ... y+15, 8 próba); az első szabad ponton k px-et lejjebb viszi (y_fix += 0x20*k), tehát lejtőn lefelé a talajhoz tapad; ha mind a 8 szilárd (meredek emelkedő), oldalpróbák (x±1..3 a régi ponton); ha ott szilárd: vy = |vx|, y_fix += |vx|.
- Összefoglaló képkocka-sorrend (játékos): bemenet -> 77fe sebesség (gravitáció/gyorsulás/ugrás/csillapítás/korlát) -> 79c6 integrálás + lejtőkövetés -> 7e00 függőleges feloldás+pattanás -> vízszintes feloldás+pattanás (7ee1..) -> 5733 talaj-jelző -> 5eab gyűjthetők -> 757b/75eb ellenség-találat.

## 17. JÁTÉK-ÁLLAPOT [0x1fb9] (részben; ✔ = kódból közvetlen, ? = következtetés)
- 0 = alaphelyzet (1000:6d6e, pályabetöltés után) ✔; 6 = pálya indul/belépés (1000:68c5) ✔; <=5 = normál játék (a fizika csak ekkor fut: 77fe/79c6 `[1fb9] <= 5`) ✔; 0xa = halál-animáció (4a20/696f, ütközés) ?; 0xb = a pálya aljára leesés (6623: (y>>5)-7 >= [0x2198]) ✔; 0xc = [0xb8eb]==0 ÉS állapot==5 -> "lejárt" (2839); [0xb8eb] valószínűleg IDŐ/ENERGIA számláló (a 3. sorú bónusz-csempe +900-at ad hozzá: IDŐBÓNUSZ?) ?; 0xd (2846), 0xe (69a2), 0x10 (4d8d), 0x11 (4cb9) = további vég-/átmeneti állapotok (pálya vége, game over) ?
- [0x21ed] = 0x3f (63) minden halál/átmenet előtt: fade/várakozás számláló ✔. [0x1fbf], [0x1fc1], [0x1875] = további állapotjelzők (animáció fut / bemenet tiltva) ?.
- Állapotváltó függvények: 2825, 49a4, 4c87, 4d4e, 65f8 (4 helyen), e1f6 (8 INC: az állapot-léptető).
- Teendő: 1000:65f8 (586 utasítás, fő pálya-állapotgép) és 1000:e1f6 soronkénti olvasása; sérülés/élet: [0x1ef7] (életek), [0xc] byte (élet-felvétel jelző).

## 18. 1000:65f8 = KÉPKOCKÁNKÉNTI VILÁG-INTERAKCIÓ (✔ kódból)
- Játékos befoglaló doboza: bal-felső (x=[0x5591], y=[0x5593]) pixelben, mérete 16x16 (+0xf). (A [0x2078/7a] középpont; [5591/93] = a doboz sarka.)
- Csak ha [1fb9] <= 5 és az entitás@0x204f +0xc byte != 0 (játékos él). Sorrend:
  1. LEESÉS: (y_fix>>5)-7 >= [0x2198] (pályamagasság px) -> 54ff hívás, állapot [1fb9]=0xb, [21ed]=0x3f.
  2. 5 db téglalap DS:0x754b..0x7573 (rekord 8 bájt: x0,y0,x1,y1 u16 = pixel) = PÁLYAFÁJL raw[8118..8158): ha a játékos doboza metszi -> [1fbf]=4 (feltehetően KIJÁRAT/cél-zóna), [1efb]=y1 mentve.
  3. 20 db téglalap DS:0x7573..0x7613 = raw[8158..8318) (8 bájt/rekord, -1 az első mezőben = nincs): metszés -> [1fbf]=1 (SÉRÜLÉS/halálos zóna: tüskék, víz...) és ha [208c]/[208e]!=0 akkor [208c]=3.
  4. 8 db lövedék/mozgó veszély DS:0x51bb..0x521b (12 bájt/rekord; [+8]>0 aktív; pozíció/4+3 tolerancia ±9 px) találat -> [+8]=-1 (elhasznál), [1fbf]=1.
  5. ENTITÁS-TÁBLA (DS:0x7613..0xb803, 10 db, lépés 0x698): aktív ([+0xc] 1..3), [+1] byte jelző nem 0, [+0x34]!=0; a játékos irányától ([0x558d]: 1..4) függő sebezhetőség: [+1] bitjei 2/8/4/1 kellenek (1=fel? 2=le? ...) -> doboz-metszés a képkocka doboza ([+0xb2 + [+0x56]*0x9e]) és a [+0x48],[+0x4a] pozícióval -> pixel-ütközés f78e-vel (6805).. (folytatás: 1000:6808+ nincs olvasva).
- Pályafájl-térkép bővítve: raw[7960] világ; [7962..7966] kezdőpoz+küszöb; raw[7968..8118) = ? (valószínűleg további rekordok: ellenőrzőpontok/ gyűjthető-lista); raw[8118..8158) = 5 cél-zóna; raw[8158..8318) = 20 veszélyzóna; raw[8318..) = 10 entitás (0x698 B).
- [0x1fbf] = a játékos állapotjelző: 1 = megsérült/meghal ✔, 4 = cél-zóna ✔ (feltevés a jelentésre).

## 19. PÁLYAFÁJL RÉSZLETES TÉRKÉPE (raw offset = DS offset - 0x5595)
- 7960 u16 világ | 7962,7964 u16 kezdő x,y (px) | 7966 byte szilárdsági küszöb
- 7968..7998: 5 db PORTÁL/AJTÓ rekord (6 bájt: x, y, cél; DS 0x74b5..0x74d3; a 16x16 játékos-doboz metszi a (x..x+15?, y) pontot): ha cél bit15=0: ÚJ PÁLYA/ÁTMENET: [0x558f]=cél, [1fb9]=6 (pályabetöltés), vx=0; ha bit15=1: ROOM-VÁLTÁS a [0x5373+idx] (512 bájtos "meglátogatva" jelzők): ha még nem járt ott -> jelző=1, [0x558f]=cél&0x7fff, a kezdőpozíció (74af,74b1) = a hozzá tartozó mentett pont (DS 0xb923 tábla, -1 = nincs) vagy a játékos pozíciója 8 px-re igazítva (ELLENŐRZŐPONT), ha [BX(0xb937)]!=0 -> halál-animáció [1fb9]=0xa ([558c]=1) különben [1fbf]=0xa. (Itt a [5225]!=0 -> [1fb9]=0xe.)
- 7998..8038: 5 db rekord 8 bájt (DS 0x74d3..): a 1000:0dd9 pixel-vonal vizsgálja (x,y,x_vég,..): SÁRGA/színalapú vonalak (lézer/kötél?) - elemzendő
- 8038..8118: 10 db rekord 8 bájt (DS 0x74fb..0x754b): a 65f8 6a20 körüli ága kezeli - elemzendő
- 8118..8158: 5 cél-zóna | 8158..8318: 20 veszélyzóna | 8318..: 10 entitás x 0x698.
- DATA01: portálok (1208,136)->1, (1224,136)->1, (8,168)->0x8063 (a bal szélen: bit15 -> room 0x63 = 99 - "vissza/start-room"?).

## 20. TOVÁBBI ZÓNATÍPUSOK (1000:65f8 folytatás ✔)
- raw[8038..8078) = DS 0x74fb..0x7523: 5 db TELEPORT-zóna (8 bájt: x, y, cél_x, cél_y; a játékos-doboz tartalmazza a (x,y) pontot): [1fbf]=3; cél = (cél_x-8, cél_y-8) -> [0x1f01],[0x1f03]; vx=vy=0 (a játékost a célhoz viszik). raw[8078..8118) (DS 0x7523..0x754b) = még ismeretlen rekordok.
- raw[25432..25482) = DS 0xb8ed..0xb91f: 5 db SZÉL/SZALAGHAJTÁS-zóna (10 bájt: x0,y0,x1,y1,flags): ha a doboz metszi (és flags bit15=0): [21ae]=1 és a flags&7 szerint a sebesség módosul MINDEN képkockán: 0: vy+=6 (le), 1: vx+=6 (jobbra), 2: vy-=6 (fel), 3: vx-=6 (balra), 4/5/6/7: ugyanaz 12-vel (erős). -> ventilátor/légáram/szalag.
- raw[25218..25432): DS 0xb817..0xb8ed: háromféle 8 bájtos zóna-csoport -> [0x187d] = zóna-azonosító (csoport0: 0..4, csoport1: 5+idx, csoport2: 10+idx, csoport3 0xb88f..: ...): valószínűleg kapcsolók/felvehető tárgyak (ha [187d]==-1, azaz még nincs aktív).
- Pályafájl vége: raw[25432..25518): szél-zónák; DS 0xb923.. (nincs a fájlban? a 0xb937/0xb923 táblák az exe saját adatai).

## 21. BÖNGÉSZŐS PROTOTÍPUS (port\) - ELSŐ JÁTSZHATÓ ÁTÍRÁS
- Fájlok: port\index.html, port\game.js, port\data\ (levels.json = 166 pálya, decorNN.png/.idx = lapok + 4 bites színindexek). Export: tools\export_web.py. Indítás: port\start.bat (helyi szerver http://127.0.0.1:8765), URL-ben ?level=N.
- Megvalósítva: csempe-render (78-as sorhossz), képpontos ütközés (f78e), fizika (77fe: gravitáció 8, gyorsulás 9, ugrás -90, csillapítás 98/95%, korlátok), integrálás+lejtőkövetés (79c6), pattanás 0.8 (7e00 / vízszintes), érme/élet/bónusz-felvétel, veszély/cél/teleport/portál-zónák, szél-zónák, leesés-halál; dbg: szilárd terület + zónák látszanak. Érintős gombok Androidra (pointer:coarse).
- KOORDINÁTA-KONVENCIÓ (kísérletileg igazolva): a pozíció X = a 16 px széles doboz BAL széle, Y = a doboz függőleges KÖZEPE (talaj-próba y+8). A prototípus belső (cx,cy) = (X+8, Y). A kezdőpont (48,144) az 1. pályán így szabad levegőben van és ~24 px-et esik a talajra.
- Ismert eltérések/hiányok: sprite/animáció (helyőrző labda), ellenségek (entitások), lövedékek, kapcsoló/tárgy-zónák, hang/zene, pontos képkockaszám (30 fps feltételezett), ugrás-/állapotgép, a függőleges/vízszintes feloldás sorrendje közelítő (talaj-jelző +9 px-es próbával), pályaváltás célja (portál target jelentése).

## 22. ENTITÁSOK / ELLENSÉGEK (emu\probe9/10.py megfigyelés + pályaadat)
- Egy pályán max. 10 entitás-slot (raw[8318 + i*0x698], rekord = 0x6c fejléc + 10 db 0x9e-es alrekord). Fejléc: +0 u8 TÍPUS (0/1/2), +1 u8 SEBEZHETŐSÉG/VESZÉLY-maszk (15 = minden oldalról ölő ellenség, 0 = ártalmatlan), +8 u16 (járkálóknál 20/30, mozdulatlanoknál 0), +0xa u16 (járkálóknál 3), +0xc u16 ÁLLAPOT (0=inaktív, 1=aktív, 2-3=?), +0x10..0x16 / 0x18..0x1e aktiváló téglalapok (-1 = nincs), +0x48/+0x4a = x,y (bal-felső, px), +0x4c/+0x4e = előző x,y, +0x56 = aktuális alrekord (képkocka) index, +0x6a = 1.
- ALREKORD (0x9e B, +0x6c + idx*0x9e): [0],[2] = x,y (sprite-lap forrás/kezdőpoz), bbox (ütköző doboz) a +0x46..0x4c-n: DATA53 #3: (56,64)-(87,79) = 32x16 px.
- Aktiválás (1000:2fc9, képkockánként): ha [+0xc]!=1 és a játékos benne van a [+0x10] téglalapban (vagy kívül a [+0x18]-ben, vagy a [+0x20] entitás feltétele teljesül) -> [+0xc]=1, pozíció = alrekord[0..2], képkocka=0, számlálók 0.
- Képkocka-ráta: az emulált játéklogika ~330 000 utasítás/képkocka (az emulátor lassú; 364 képkocka / 120M utasítás).
- MOZGÁS (DATA53, megfigyelt, képkockánként): #3,#7 (típus 1, b1=15): JÁRKÁLÓ ELLENSÉG, 2 px/képkocka vízszintesen a padlón (y=160), irányt vált falnál/peremnél; irány-képkocka [+0x56]: 0 = balra, 1 = jobbra. #2 (típus 0, b1=0): 3 px/képkocka vízszintes mozgó objektum (platform/lift) falnál visszafordul. #4 (típus 1, b1=15): lassú (−0.5 px/kk x, −0.2 px/kk y) ívelt úton lebegő ellenség, animációs képkocka 3. #0,#1,#6,#8,#9: mozdulatlan (platform/tárgy). A pontos mozgás a (+0x34.. +0x66) mezők és az alrekordok szkriptjéből jön - még nincs teljesen megfejtve.
- Az ellenség-találat (757b/75eb) az alrekord bbox-át használja; a 65f8 ellenség-ága ([+1] bitjei a játékos irányától függően: [558d] 1..4 -> bit 2,8,4,1) a lerúgás/fejre ugrás szabályát adja.

## 23. ELLENSÉG-PROTOTÍPUS ELLENŐRZÉSE
- port\game.js: járkáló ellenség (típus 1, +8 != 0): 2 px/kk, falnál/peremnél fordul (f78e-teszt a vezető élen y+bh/2-nél és a talajon y+bh-nél). Entitások halmaza az export_web.py-ból (ents: i,type,b1,w8,x,y,bw,bh); veszélyes (b1!=0) -> halál; helyőrző téglalapok (piros = veszélyes, zöld = ártalmatlan).
- Ellenőrzés az emulátor megfigyeléssel (DATA53): #7 tartomány emulátor 96..312, prototípus 96..310 -> EGYEZIK. #3 (720..554 az emulátorban) a prototípusban azonnal visszafordul (a ládákon áll: a vezető él-teszt a ládacsempét falnak veszi) -> a járkáló fal/perem-tesztje még pontosításra szorul (valószínűleg más pont/magasság az eredeti 3b..3d rutinokban: 1000:33bf/38af/3c06/3cbb f78e-hívásai).
- Következő: a 33bf/38af/3c06/3cbb mozgásrutinok (entitás-mozgás) soronkénti olvasása a pontos tesztpontokért; mozgó platformok (#2 típusú: 3 px/kk) és ívelt útvonal-követők (#4) szabályai.

## 24. ENTITÁS-MOZGÁS MEGFEJTVE (útpontok) ✔ ellenőrizve az emulátorral (DATA53)
- Az alrekordok (0x6c + k*0x9e) [0],[2] = ÚTPONT (x,y px); a mozgó entitásnál alrekord0[4]==1 és az útpontok sorrendben követik egymást (a lista -1 / (0,0) bejegyzésnél véget ér); az entitás oda-vissza (ping-pong) halad az útpontok között egyenes vonalban. DATA53: #3: 720<->552, #7: 312<->96, #2: 471<->49 (y=29), #4: 1200,144 -> 1167,157 -> 1155,159 ... (íves). Egyező az emulátor-megfigyeléssel.
- Sebesség: megfigyelt 2 / 3 / 0.5 px/kk, az alrekord [6] értékei 4 / 5 / 2 -> heurisztika sp=[6]/2 (>=4) különben 0.5 (NEM biztos formula; a pontos a 1000:33bf/4196/45c8 körül keresendő).
- ÉLETERŐ: u8 [+8] = max életerő (HP), [+9] = aktuális (a 2fc9 aktiváláskor [+9]=[+8]); a játékos lövedékei (tábla DS:0x1ec5..0x1ef5, 4 db x 12 bájt: x,y,..,[+8]=sebzés,[+0xa]) a 1000:2481-ben csökkentik: [+9] -= sebzés; <=0 -> állapot 2 (haldoklik), pontszám [+0xa] a [0x5587]-hez; [+4]!=0 -> állapot 0xa (villog). HP 0 = sebezhetetlen (pl. #4).
- Tolható láda (típus 0?): 1000:3b16/3c06/3cbb/3d8b: a játékos tolja ([1f91]/[1f93]); 3c06: a láda bal élén y+h/4, 2h/4, 3h/4 pontokon f78e + 757b teszt -> ha szabad, x-1.
- port\game.js: útpont-ping-pong, veszélyes ellenség érintése öl. export_web.py: ents: wps, sp, hp.

## 25. SPRITE-OK (ellenségek) ✔
- Az entitás-sprite lap: SPR{világ+1:02d}B (DATA53: világ 5 -> SPR06B; az emulátor is spr06b.lbm-et töltött). A játékos lapja: SPR00.
- Alrekord +0x46..+0x4c = a sprite forrás-téglalap (x0,y0,x1,y1) a lapon; MASZK = ugyanez a téglalap közvetlenül ALATT (y + magasság): fehér = átlátszatlan, fekete = átlátszó. A további négy téglalap (+0x4e.. +0x64: 32 soronként) a planáris módhoz előre eltolt másolatok (0..3 px vízszintes eltolás) - natív motorban nem kell.
- Aktuális képkocka = az útpont-forrás indexe (e.k): a járkálónál 0 = balra tartó (wp0->wp1), 1 = jobbra tartó.
- port\game.js: sprite() maszkolt rajzolás cache-sel; export_web.py: ents.frames + data\sprNNb.png. Ellenőrizve: DATA53 egér-ellenség (32x16) rendben jelenik meg és mozog.
- Hátra: játékos-sprite (SPR00 + animáció-táblák), animált csempék, sprite-ok A-változatai (spr0NA), lövedékek.

## 26. JÁTÉKOS-SPRITE (SPR00) ✔ (részben)
- [0x2190] = a játékos képkocka-kódja = bájtoffset a planáris spritememóriában (80 bájt/sor): kód = blokk*0x500 + oszlop*3, ahol blokk = 16 soros sáv (y = blokk*16), oszlop = 16 px széles képkocka (x = oszlop*16); [0x2096]*3 hozzáadódik (forgás/animációs fázis). A 0x4ec0 feletti kódok a lap második feléből jönnek (+0x2580 az eltolás; 1000:8318).
- SPR00.LBM: sárga 16x16 szőrmók-képkockák, a MASZK a sprite FÖLÖTT 16 sorral (az entitás-lapoknál ALATT). Gördülő (arc-forgatásos) képkockák a 14. blokkon (y=224), 12 oszlop (x=0..176); a 16. blokkon (y=256) levegőben lévő változat.
- Kódok (1000:85f4..86f3): 0x4603 (blokk14,oszl1), 0x4618 (o8), 0x4615 (o7), 0x461b (o9), 0x4621 (o11), 0x4624 (o12), 0x53e1/0x53e4 (blokk16-17), 0x4ec0.. (blokk15+), 0x191b, 0x1e24, 0x2321, 0x3700, 0x500 ... = további pózok (halál, ujjongás, bámulás). Az állapot->kód hozzárendelés még nincs teljesen feltérképezve.
- port\game.js: a játékos 14. blokk, oszlop = (x/4)%12 (gördülés), levegőben a 16. blokk (közelítés).

## 27. HANG (effektek)
- A hangfüggvény 1000:428f (AX = hangazonosító 0..24; >=25 másik ág); az id n a betöltési sorrend szerint a SAMPLE{n+1} (11127 Hz, 8 bit). Kontextus-alapú hozzárendelés (hívóhelyek): 2 = gyűjthető felvétele (5eab), 8 = halál-animáció (49a4), 1 = 4d4e (állapot 0x10), 12 = 4c87 (állapot 0x11), 9 = 65f8 4 helyen (találat/zóna), 15/16/17 = kilövés-rutin (ce6d), 21 = lövedék-találat (2481, 45c8), 22 = 45c8, 24 = 2825 (idő lejárt), 3 = 4a88, 4 = 5f5a, 5 = 4ace, 6 = 4db9, 7 = e539, 10 = 44ea, 11 = 399b, 14 = 5a36, 18 = 2428, 19 = 59b5, 20 = 191d, 0 = e1f6.
- Prototípus: sfx(2) felvételnél, sfx(8) halálnál (WAV: port\data\snd\SAMPLEnn.wav, a böngésző az első billentyű/kattintás után játssza). A zene (KMD) még nincs: saját zenemodul-formátum.

## 28. JÁTÉKOS-LÖVÉS (1000:2428 spawn, 1000:2481 mozgás/találat) ✔ kódból
- Lövedék-tábla DS:0x1ec5..0x1ef5: 4 db x 12 bájt; szabad slot = x==-1. Spawn (2428): x=y=játékos (x_fix>>5), balra nézéskor ([0x1861]==-1) x-16; [+8] = sebzés = [0x1897]; [+0xa] = vx = +7 / -7 (0xfff9) px/kk; hang 18 (0x12).
- Mozgás (2481): x += vx minden kk; ellenség-találat: lövedék (x,y) a [+0x48]-16.. ill. [+0x4a]-7.. dobozban és a rekord képkocka-dobozán belül (bbox) -> [+9] -= sebzés; <=0 -> állapot 2, pontszám; hang 21. Lejárat: kívül van a képernyő-ablakon ([0x21a4]-16 .. +0x150=336 px, max pályaszélesség-16), vagy a (x+4,y+3), (x+8,y+4), (x+12,y+3) pont szilárd (f78e) -> szikra (191d) és a slot felszabadul (x=-2/-1).
- port\game.js: F / Ctrl / Enter / ● gomb: max 4 lövedék, 7 px/kk, szilárd falnál vagy 168 px távolságban eltűnik, 10 sebzés (a [0x1897] értéke még nem ismert!), HP 20 -> 2 találat (DATA53 #7 ellenőrizve). Lövedék-sprite: helyőrző fehér téglalap.

## 29. PORTÁLOK = KIJÁRAT + ELLENŐRZŐPONT (értelmezés, prototípusban ellenőrizve)
- A portál-rekordok cél-mezője: bit15 = 0 -> KIJÁRAT (a cél = a saját pályaszám, pl. DATA01 (1208,136),(1224,136)->1; a pálya jobb szélén, 2 db szomszédos pont) -> pálya kész, [558f]=cél, [1fb9]=6 (új pálya). bit15 = 1 -> ELLENŐRZŐPONT (0x8063 stb. = azonosító/512 bájtos "meglátogatva" jelzőtábla indexe): első érintéskor a pozíció 8 px-re igazítva (((x+4)&~7)-8) lesz az újraéledési pont (74af,74b1) (1000:6937..).
- PIC\CHOOSE.LBM: valószínűleg a pálya-választó térkép; a pályák sorrendje/ágai a [558f] és a választóképernyő logikájából jön (nincs megfejtve).
- port\game.js: kijárat -> a következő pályaszám (a prototípusban sorban), ellenőrzőpont -> újraéledés ott. Teszt: DATA01: cp (0,152), respawn (8,152); kijárat (1210,140) -> 2. pálya.

## 30. ZENE (.KMD) - első elemzés
- KMD = tracker-modul AdLib/OPL2 hangszínekkel: fejléc [u8 minták/hangszínek száma+1?][u8 sorrendlista hossza+1][0x7f][u8], majd a sorrendlista (b-1 bájt, minta-számok), nullákkal kitöltve 0x83-ig; 0x83-tól hangszínrekordok szöveges névvel ("shortbass", "bassdrum", "snaredrum", ...) + OPL2 operátor-regiszterek (pl. f0 f0 03 b6 00 01 04 00: attack/decay, sustain/release, hullámforma...). Utána a minták és a zárófájl-részek (nullás kitöltések 26124 körül).
- A lejátszáshoz kell: (1) a minta-formátum megfejtése, (2) tracker-lejátszó, (3) OPL2 emuláció (pl. Nuked-OPL / JS: opl.js). A játék SB-n digitális effekteket (AIFF), zenét OPL-en játszik.
- Állapot: NEM kezdtem el; a zene a végső natív motorban (SDL2 + beágyazott OPL emulátor) készüljön el, nem a böngészős prototípusban.

## 31. NATÍV MOTOR (SDL2/C++) - első váz ✔ lefordul és fut
- Hely: native\ (src\data.hpp = adatolvasók: ILBM, RLE, pálya; src\game.hpp = szabályok; src\main.cpp = SDL2 ablak/rajzolás). Fordítás: native\build.bat (MinGW g++, SDL2 az msys64-ből), futtatás: native\run.bat [pálya]. Az eredeti fájlokat olvassa közvetlenül (DAT\DATAnn.BIN RLE-kibontás, DEC\DECORnn.LBM, SPR\*.LBM) - nincs konvertálás.
- Billentyűk: nyilak/WASD mozgás, szóköz/fel ugrás, F/Ctrl/Enter lövés, F1 szilárd terület, PgUp/PgDn vagy [ ] pályaváltás, R újraindítás, Esc kilépés.
- Fejetlen ellenőrzés: `SDL_VIDEODRIVER=dummy fury.exe <mappa> <pálya> <képkocka> <ki.ppm>` lefuttat N képkockát (40. után jobbra), PPM képet ment és kiírja a játékos pozícióját.
- VÁLTOZÁS a JS-prototípushoz képest: a mozgás tengelyenként szétválasztva (előbb vízszintes mozgás+feloldás, aztán függőleges) - így falnál nem "mászik fel" a játékos a blokkra (a korábbi sorrend 50 px-et ugratott). A JS prototípus ezt még nem tartalmazza.
- Hiányzik a natív motorból: hang (AIFF -> SDL audio), HUD-szöveg (ablakcímben van), zene (KMD + OPL), tolható ládák/szilárd entitások, menü/pályaválasztó, pontos képkockaszám.

## 32. NATÍV MOTOR: HANG + HUD
- src\audio.hpp: SND\SAMPLEnn.IFF (AIFF, 8 bit) betöltés, 8 szólamú keverő (SDL callback, 22050 Hz S16). Események: felvétel->2, halál->8, lövés->18, találat->21, legyőzés->22. ALAPBÓL NÉMA (a felhasználó kérésére): M billentyű = hang be/ki.
- HUD: 3x5 bitmap számjegyek a bal felső sarokban: C<érme> L<élet> (ellenőrizve fejetlen képmentéssel).
- Hátra: zene (KMD + OPL2), tolható ládák/szilárd entitások, menü/pályaválasztó, további hangok kötése.

## 33. ENTITÁS-MOZGÁS PONTOSAN (1000:3e6a) ✔ emulátor-egyezéssel
- Az entitás-rekord NEM tartalmaz szkriptet; a viselkedés a 10 alrekordból (0x9e B) és a kódból jön. Alrekord-mezők: [0],[2] = útpont (x,y); [4] = KÖVETKEZŐ alrekord (útpont) indexe; [6] = sebesség; [8] (byte) = MOZGÁSTÍPUS; +0x46..0x4c = sprite-téglalap. Az aktuális alrekord indexe a rekord +0x56 mezője (= a megjelenített képkocka is).
- Mozgás: az entitás az aktuális alrekord útpontjáról a [4] által mutatott alrekord útpontja felé halad; ha ott a (x,y) egyezik, az az alrekord lesz az aktuális. next==saját index és típus<2 -> MOZDULATLAN (a nem mozgó tárgyak). Ping-pongnak látszik, ha 0<->1 mutat egymásra; a láncolt útvonal (pl. #4: 0->1->2->3...) ciklusban jár.
- Sebesség ([6]=sp): sp<3: 1 px minden (4-sp). képkockában (időzítő [+0x50]: kezdet 5, -1 képkockánként, mozgás ha <2+sp, utána 5); sp>=3: (sp-2) px/képkocka. (Megfigyelt 0.5 / 2 / 3 px/kk <-> [6] = 2 / 4 / 5.) Típus 5-nél a lépés x3.
- Mozgástípus: 0 = tengelyenként: előbb x, azután y (a lépés csökkentésével pontosan ráigazít); 1 és 5 = egyenes vonal az útpont felé (irány-tábla DS:0xc46f, 15a8 szögfüggvény); 2 = a játékos y-át követi (y -> játékos_y-16), 3 = a játékos x-ét követi (x -> játékos_x-8), 4 = mindkettőt követi (ÜLDÖZŐ); a követők 'lépés'-szer 1 px-et mozognak képkockánként.
- Sprite = az aktuális alrekord téglalapja (+ maszk). Befoglaló doboz = ennek mérete.
- Natív motor: native\src\game.hpp ezt valósítja meg; ellenőrzés DATA53: #2 49..471, #3 552..720, #7 96..312, #4 (1057..1200, 131..159), a többi mozdulatlan = az emulátor-megfigyeléssel EGYEZIK (a sebességképlet is pontos).
- Nyitott: mi indítja a kapcsolókat/ketreceket/ajtókat (állapot [+0xc] 2..0xa és az aktiváló téglalapok +0x10..0x1e, +0x20 függőség), kulcs-mechanika, a mozgó platform szilárdsága a játékosnak (757b/75eb: típus 0 / b1==0 entitás: a játékos rajta áll).

## 34. SZILÁRD ENTITÁSOK ÉS PLATFORM-VITEL
- Az alrekord +0xa (byte) == 1 = SZILÁRD entitás (platform, láda, kapu): 765b a [DI+0xa]==1 feltétellel és a sprite-doboz (+0x46..) alapján vizsgál pontot; a 757b a típus 0 / veszély 0 entitásokat (tolható/ütköző tárgyak), a 75eb a veszélyes típus 1-et, a 76c9 bármely aktív entitást (állapot 1..3), a 7731 a mozgó platformot (a [+0x48],[+0x4a] és az előző [+0x4c],[+0x4e] eltér) vizsgálja -> 7045: a platform elmozdulását átadja a rajta álló játékosnak.
- Statisztika az összes pályán (alrekord0): szilárd (+0xa==1) = ~53 entitás, szinte mind típus 0 (veszély 0); mozgástípusok: 0 tengelyenkénti (384+), 5 egyenes x3 (46), 1 egyenes (23), 3 vízszintes követő (17), 4 mindkét irányú követő (8), 2 függőleges követő (2).
- Natív motor: Game::entitySolid() minden képpont-ütközésbe beleszámít; a szilárd entitás elmozdulását a rajta álló játékos (láb a doboz tetején) átveszi (game.hpp). A doboz-szélesség közelítés (a kódban x + (x1-x0) - 8 szerepel, értelmezése nyitott).
- Hátra: tolható ládák (3b16/3d8b), kapcsolók/ketrecek állapotváltása (+0xc), kulcs, ajtók.

## 35. ÚJ MECHANIKA FELFEDEZVE: FELÜLET-VÁLTÁS ([0x558d] orientáció, [0x1875] állapotgép) - 1000:5f5a
- [0x558d] = a játékos aktuális ORIENTÁCIÓJA / "gravitáció-iránya" 1..4 (az entitás-sebezhetőségi bitek is ettől függnek: bit 2,8,4,1 <-> 1..4; a 65f8 entitás-ága). [0xb803],[0xb805],[0xb807],[0xb809] = 4 db jelző (0/1): melyik irányban van tapadható felület (a 4 "szomszédos" slot; 1000:5f8c összegzi és ha pontosan 1 db: csak a hozzá tartozó orientáció érvényes).
- Az 1000:5f5a állapotgép ([0x1875] = 0..5): álló helyzetben ([2060]==[2062]==0, talajon, nincs animáció/halál) LE gomb ([1f97]) -> 490f pixel/felület-teszt a játékos lába alatt (x+7, y+16) -> [1875]=1, [1fbf]=5 -> elengedéskor 2 -> irány-gomb (bal [1f91]/jobb [1f93]) -> hang 4, [1879]=régi orientáció, [1875]=4 és az orientáció léptetése (4->3->2->1, a megfelelő jelző [b805],[b807],[b809] ellenőrzésével) = A SZŐRMÓK FALRA/PLAFONRA MÁSZIK ("mászás/forgás"); a 3. állapot (fel/lövés/le gomb, [1871]) = ugrás/elengedés a felületről.
- Következmény a portra: a játékos NEM csak a padlón jár: a [558d] orientáció szerint a 'padló' iránya változik (a fizika/ütközés-próbák is elfordulnak). A jelenlegi natív motor csak a 'lefelé' (1) orientációt valósítja meg.
- Nyitott: a 490f pontos jelentése, a 4 jelző forrása (b803..b809 = a 11. entitás-slot fejlécének mezői?), a fizika elforgatása orientációnként (7e00 ágak 8029 stb.), animációk. Ez a legnagyobb még hiányzó játékmechanika.

## 36. [0x558d] = SZŐRMÓK-TÍPUS (1..4) - JAVÍTÁS a 35. fejezethez ✔
- NEM fal-mászás: az 1000:5f5a a SZŐRMÓK-TÍPUS VÁLTÁSA. A 4 szőrmó különböző színű: f393/f40c a VGA-paletta 5. bejegyzését (a test színe) állítja a 2353:01e8 + típus*3 RGB-táblából (6 bites; a [0xb920] jelző a fényerőt felezi/duplázza). A tábla a fájlban nulla, futásidőben töltődik (még nem találtam meg a forrását) -> a színek a natív motorban TIPP (sárga, piros, zöld, kék).
- Pályánként elérhető típusok: raw[25198..25205] 4 db u16 = [b803]=4-es típus, [b805]=3-as, [b807]=2-es, [b809]=1-es (1 = elérhető). Gyakori: (1,1,1,1) 43 pálya (mind a 4), (0,1,0,0)=3-as, (0,0,0,1)=csak 1-es (pl. 1. és 2. pálya) stb.
- Kezdő típus (1000:edfe..ee63): a jelenlegi marad, ha elérhető; különben az első elérhető 1,2,3,4 sorrendben. A játék elején [558d]=1 (494c).
- Váltás (5f5a): állva (vx=vy=0, talajon, nincs animáció/halál/lövés), LE gomb nyomva + BAL él: hang 4, típus -1 (4->3->2->1->4, csak az elérhetők); JOBB él: +1 (1->2->3->4->1). A [490f] zónák (raw[7998..8038) és raw[25378..25418) 5-5 téglalap) megtiltják a váltást (ha benne áll és a [b8e9]-küszöb nem engedi) - pontos feltétel nyitott.
- ÉRTÉKES KÖVETKEZMÉNY: LŐNI CSAK A 4-ES TÍPUS tud (1000:45d8 `[558d]==4`, és az elérhetőség jelzőjének [b803]==1 ellenőrzése). A 1-es típusnál a TŰZ gomb a mozgást tiltja (7846: `[558d]==1 && [26e8]` -> kihagyja a vízszintes gyorsítást = "megáll/kapaszkodik"). A többi típus képességei (5a36 = 2-es, 59b5 = 1-es, ce9e/def8 = 3-as, 89fa:007f/01dc.. stb.) még nincsenek megfejtve.
- Ellenségek sebezhetősége: az entitás veszély-bájtjának bitjei (1,2,4,8) <-> típus (4,1,3,2) vagy 1..4 szerint (6768..6792): az adott típus csak akkor sérül, ha a megfelelő bit be van állítva.
- Natív motor: típus-váltás (S/Le + Bal/Jobb), lövés csak a 4-es típussal, test-szín (tipp) a 5. paletta-indexen.

## 37. SZŐRMÓK-TÍPUSOK KÉPESSÉGEI (javítja a 36. fejezet lövés-állítását) ✔ részben
- 1-es típus (1000:59b5, feltétel [b809]==1): TÖLTÖTT LÖVÉS: TŰZ nyomva -> [0x2205]=1, [0x1897]=0, hang 0x13; minden képkockán [1897]++ (max 12); elengedéskor 2428 -> lövedék (7 px/kk), a sebzés = töltés (0..12). Töltés közben a játékos nem gyorsít/ugrik (1000:7846: `[558d]==1 && [26e8]` -> kihagyja a bemenet-blokkot; gravitáció marad).
- 2-es típus (1000:5a36, [b807]==1): ÁSÓ: a TŰZ lenyomásakor hang 14 (0xe); célpont: bal gomb -> (x-15,y), jobb -> (x+15,y), különben (x, y+15) (alsó határra szorítva); animáció [2094]=0x55/0x54/0x53; a célcsempén 5b16: ha sor(AH)>=3 vagy oszlop(AL)==0 -> semmi; sor==2 -> a csempe eltűnik (0,0), [189f]=600 (újranövés-időzítő?), különben sor+1 (repedezés: 0->1->2->eltűnik); 5b56 újrarajzolja.
- 3-as típus (1000:ce6d, [b805]==1): KILÖVÉS / KAPASZKODÁS: TŰZ lenyomásakor ha talajon áll és a (x+9 ill. x-9, y) pontban 765b szilárd entitás van, aminek az alrekord +6 mezője 0 -> RÁKAPASZKODIK ([208e]=1, [2078/7a]=az entitás pontja, hang 0x11); egyébként (d080..d1fd) nyomás/szög szerinti PARABOLA-KILÖVÉS ([2066] szög a bal/jobb gombbal, sin/cos tábla d25e/d27f, [2064] erő, hang 0x10/0x0f). Részletesen nincs megfejtve.
- 4-es típus (1000:45c8, [b803]==1, [26e8]==1, nincs állapot-zavar): fegyver-entitás készlet (DS:0xc445 lista, rekordok +0xc==0 = szabad; dbde hívás; hang 0x16/0x15; a [2094] animáció-kockától függő kilövési pont-táblák 0x1c97..0x1cb7). Valószínűleg tűzgolyó/dobott tárgy. Nincs megfejtve.
- Natív motor: 1-es töltött lövés, 2-es ásás, 3-as kampó (39.), 4-es láng (40. fejezet) megvalósítva.

## 38. MINŐSÉGELLENŐRZÉS (natív motor, mind a 166 pálya, 300 képkocka/pálya)
- Futtatás: minden pálya betöltődik, nincs összeomlás. 30 pályán a játékos meghalt 300 képkockán belül (vártnak tűnik: ellenségek/veszély a kezdőpont közelében, a bot nem mozog); 2 pályán (12, 46) hiba: a játékos a pálya felső szélén (y<0) kirepült (minden 'szilárd' a határon kívül -> a vízszintes kitoló ciklus 16x32 fixpontot rúgott) és a negatív csempe-indexek 'felvételeket' generáltak.
- Javítás: a játékos középpontja a pályán belül marad (x: 8..w*16-8, y>=8); 12 és 46 rendben. A 12. pálya kezdőpontja (0,0): a játékos a bal felső sarokból esik be. A 12. pálya alján 1 px magas FELFELÉ ható szél-zónák (flags=10 -> irány 2) vannak: a gödrökből kifújják a játékost.
- Megjegyzés: a [0x558d]-típus kezdőértéke és a pálya-indulási animáció (6-os állapot) még nincs a motorban.

## 39. 3-AS TÍPUS: KAMPÓ / INGA (1000:ce6d, 7092, 70f0, 7149, 79c6) ✔ natívban megvalósítva
- Állapotok: [208c] 0 nincs, 1 = inga (kampó talált), 3 = vége; [208e]=1 oldalsó "kötél" egy álló szilárd entitásra. Indítás: típus 3, [b805]==1, TŰZ ÉLRE ([2205] retesz), [209a]<2.
- Oldalt rákapaszkodás (cef5..d067): ha talajon áll ([206e]==1) és a (x+9 | x-9, y) pontban szilárd entitás van, amelynek az aktuális alrekord +6 (sebesség) == 0: [208e]=1, hang 0x11. A TŰZ alatt a játékos x-e a horgony ±16 px-én belül marad (6e14), és ha |y - horgony y| > 4 vagy a TŰZ fel: elenged.
- Különben függőleges SUGÁR a játékos pontjából: y-- pixelenként amíg f78e szilárd; BAL/JOBB nyomva: x∓1 is (átlós), 70 px magasság után egyenesre vált (újraindul); 100 px vagy pályaszél -> mellément (hang 0x0f). Találat: hang 0x10, [208c]=1.
- Inga-paraméterek (d080): sugár [2064]=[2090]=max(10, ceil(táv)); kezdő szög [2066]=0, bal: +0x1680, jobb: -0x1680 (fél fok * 64 egység; 0x5a00 = 180°; a szög ±0x5a00-ra normalizált); kezdő szögsebesség [208a]=[2088] = (vy*dx - vx*dy)*360/r² (dx,dy = horgony - játékos; a pillanatnyi sebesség érintő összetevője).
- Táblák: d25e(a)=640*sin(a/2°), d27f(a)=640*cos(a/2°) (a = szög>>6, DS:c4ff / ca9f, 720 szó; d27f a ca9f negáltja). Hely (70f0): x = horgony*32 + r*sin/20, y = horgony*32 + r*cos/20 (a 0 szög = a horgony ALATT).
- Képkockánként (5552..5584): 77fe erők (gravitáció, bal/jobb gyorsítás, 98% csillapítás; a szögsebesség is x0.98 (talajon 0.95)) -> 7092: a sebességvektor érintő összetevője hozzáadódik a szögsebességhez ([2088]), a sebesség nullázódik -> 79c6: [208a]+=[2088], [2068]=[2066]+[208a] -> 70f0 hely a szögből -> 7b50 fal-ütközés -> 7149: ha a hely ütközés miatt eltért: [208a] = -0.8*[208a] és visszalépés a régi szögre; különben [2066]=[2068]. FEL gomb: sugár-- (min 10), LE: sugár++ (max 100).
- Elengedés (TŰZ fel, vagy a horgony már nem szilárd; d1b1): v = [208a]*r/232; vx = v*cos/640, vy = -v*sin/640 (1/32 px/kk) -> szabadesés/kilövés.
- NEM vettem át: a kötél csomópont-listája ([0x1412..], a kötél sarkok köré tekeredése: c7c1/cca6/cc14), a mozgó entitásra akasztott inga (6e5a, 71ec), kampó-animáció ([2094]).
- Natív motor: `fireHook`, `swingStep` (game.hpp), kötél-vonal a main.cpp-ben; headless teszt: `FURY_HOOK=<elengedés-kocka> fury.exe <dir> <pálya> <kockák> <ppm>` (10. pálya). Az inga csillapodva megáll, az elengedés érintő irányba lő.

## 40. 4-ES TÍPUS: BUBORÉKSUGÁR (a felhasználó szerint buborék, nem tűz: felfelé gyorsuló részecskék) (1000:45c8 spawn, 4772 frissítés, 490f zóna-teszt) ✔ natívban megvalósítva
- Feltétel: típus 4, [b803]==1, TŰZ nyomva ([26e8]), normál állapot. Minden képkockán egy új részecske kerül a DS:0xc445 mutatólistából egy szabad rekordba (+0xc==0); hang 0x16 (a [13f4] visszaszámláló 5..8 képkockánként).
- Részecske rekord: +0/+2 pixel x/y, +0x13/+0x15 fél-pixel x/y (a játékos pontja*2), +0xf/+0x11 sebesség. Kezdősebesség = irány-tábla ([2094] animáció-képkockától függ: 1c97..1cb7: (0,0), (0,-17) fel, (25,0) jobb, (-25,0) bal, (0,17) le, átlók (±15,±15)) + véletlen -5..5 érték a c41b táblából (0x9c a lezárás).
- Képkockánként: vy -= 1 (felfelé gyorsul), vx 0 felé csökken 1-gyel, hely += sebesség, pixel = fél-pixel>>1. f78e szilárd -> a részecske megszűnik (állapot 3). Nincs élettartam: a pálya tetején (y<0 = szilárd) vagy falban ér véget.
- Ellenség-találat (47d1..48dc): ha az entitás +8 (hp-jelző) != 0, állapota 1..3 és a részecske a [x-3 .. x+szél-9] x [y-3 .. y+mag] dobozban van: hang 0x15, +9 (életerő)--, 0 -> állapot 2 (meghal); +4 != 0 -> villogás (állapot 0xa). A 490f rect-lista ([74d3..]) találata +5 pontot ad ([1eaf]).
- Natív motor: `flames` (game.hpp), 1 sebzés/részecske, max 24 részecske (a lista mérete nem ismert), irány a FEL/LE/bal/jobb gombokból (az eredeti az animációs képkockából); teszt: `FURY_FLAME=1 fury.exe <dir> <pálya> <kockák> <ppm>`. A c41b tábla első 40 bájtját ciklikusan használom.

## 41. VESZÉLY-BITEK ÉS ABLAK NÉLKÜLI TESZT
- Javítás (36. fejezet tévedése): az entitás veszély-bájtjának (+1) bitjei azt adják meg, MELYIK szőrmók-típust öli az érintés (1000:6768..6792): típus 1 -> 0x2, 2 -> 0x8, 3 -> 0x4, 4 -> 0x1 (15 = mindet, 13 = az 1-es kivételével). Nem az ellenség sebezhetősége. Natívban: `dangerBit()`. Nem vettem át a [SI+0x34] != 0 feltételt (jelentése ismeretlen).
- 4-es típus: a felhasználó szerint BUBORÉK (a felfelé gyorsuló részecske ezt támasztja alá), a rajz buborék lett.
- Headless mód (argc>4): SDL dummy video/audio, szoftveres render, nincs 60 fps korlát: mind a 166 pálya 300 képkockával ~60 mp alatt, ablak nélkül.

## 42. FIZIKA-ELLENŐRZÉS AZ EMULÁTOR DEMÓJÁVAL (részleges)
- Eszközök: emu\probe16.py (IRQ-mintavétel a demó alatt -> emu\demo_trace.txt), emu\probe17.py (kód-horog az 1000:5587-nél: csak 56 találat, a demó más hurkot használ), emu\cmp.py. A natív motorban `FURY_REPLAY=<fájl>` (soronként: bal jobb fel le tűz) + `FURY_REPLAY_START=<xf>,<yf>` visszajátssza a bemenetet és kiírja a helyzetet (R<kocka> xf yf vx vy).
- EGYEZIK: a talajon álló vízszintes gyorsulás: vx = trunc((vx+9)*95/100) -> 8,16,23,30,37,43,49,55,60,65,70 pontosan az emulátor [2060] sorozata (a demó 95%-os csillapítást használ talajon).
- NEM sikerült: teljes pálya-pálya összevetés. A demó mintái a pálya-bevezető (állapot 5, y csökken 32/IRQ) és félkész képkockák zaját tartalmazzák, ugrás (FEL) nincs a demóban. Következő lépés lehetne: a demó képkocka-hurkának pontos címe, vagy saját bemenet beadása az emulátorban (port 0x60 / [1f91..1f97] írása).
- Függőleges mérés (probe18/19/20): a 77fe/5587 kód-horog csak az első 56 hívást fogja meg (a kód a helyén van, lin 0x177fe, de a futás nagy része az 89fa szegmensben megy). Az IRQ-mintavétellel beadott ugrás a pálya-bevezetőbe esett (y -32/IRQ, vy=0), ezért NEM mér fizikát. A függőleges szabályok a 77fe szétszerelésből egyeznek a motorral (gravitáció +8 levegőben, ugrás vy=-|vy|-0x5a, 95%/98% csillapítás, vy határ +0xd0/-0xb0); eltérés: [140e]!=0 esetén az ugrás fix -0xba (0xff46), és [557d]!=0 módosít (+0x43 / csillapítás 98%) - a natívban nincs.
- [140e] és [557d]: a szétszerelt kódban CSAK nullázás van (1000:055d, 1000:efdf), semmi nem állítja be -> gyakorlatilag mindig 0 (kikapcsolt opció/csalás); a natív motorból helyesen hiányzik. A fizikai eltérés-lista ezzel lezárva.

## 43. MENÜ ÉS PÁLYAVÁLASZTÓ (natív motor) ✔
- Folyamat: CÍMKÉPERNYŐ (PIC\CHOOSE.LBM, a négy szőrmók: sárga, piros, zöld, kék - ez megerősíti a típus-színek tippjét, a típus-szín hozzárendelés még tipp) -> VILÁGTÉRKÉP (PIC\PLANET.LBM, 9 jelölő, nyilak + Enter) -> PÁLYALISTA (PIC\INTER.LBM fatábla, 5 oszlop, Enter indít) -> játék. Játék közben Esc = vissza a listára; a pálya teljesítése után a csoport következő pályája jön, a csoport végén a térkép.
- Pálya-csoportok (a DATAnn.BIN sorszámából): 1-10, 11-20, 21-30, 31-40, 41-50, 51-60, 61-70, 71-80, 81-92 (9 világ) + BÓNUSZ: a 100+csoport*10 sorozat (100-109, 110-117, 120-129, 130-137, 141-149, 151-153, 161-165). A pálya "világ" mezője (7960) a DECOR/SPR készletet adja, NEM a csoportot (pl. 11-20 -> világ 2, 31-40 -> világ 1).
- Az eredeti térkép-találati pontokat/feloldási logikát ([558f], választó-képernyő) nem fejtettem meg: a jelölők helye tipp, minden pálya azonnal elérhető; a teljesített pályák csillaggal jelölve (csak az adott futás alatt).
- Menü-betűk: 5x7 saját bitmap betűkészlet (a PIC\FONT.LBM-et nem használom). Teszt: FURY_SCENE=0/1/2 (cím/térkép/lista) + headless képmentés.

## 44. ZENE: OPL-NAPLÓZÁS AZ EMULÁTORBÓL (részleges)
- KMD fejléc (FIN.KMD alapján): [0]=hangszínek száma (9), [1]=sorrendlista hossza+1, [2]=0x7f, majd a sorrendlista 0x83-ig; hangszínrekord 28 bájt (7 bájt paraméter + ~13-15 bájt név + OPL-paraméterek: AR/DR, SL/RR, hullámforma, visszacsatolás). A minta/esemény-formátum NINCS megfejtve.
- A játék időzítője: PIT osztó 0x5d37 = 50 Hz (1000:0900). A játék a 0x388/0x389 portokra ír (AdLib), státusz-olvasással (0xC0) detektál.
- emu\probe21.py naplózza az OPL-írásokat (emu\opl_log.txt): 15484 írás, 783 hangbekapcsolás (B0..B8, bit5) -> a hangok SORRENDJE és a hangszín-beállítások kinyerhetők. AZ IDŐZÍTÉS NEM HASZNÁLHATÓ: az emulátor IRQ-ütemezése (120 utasításonként) nem valós idejű, a hangok közti távolságok (1764, 802, 957 tick...) nem zenei arányúak. Teendő: a zenelejátszó időalapjának megfejtése (ki hívja, milyen tick-osztóval) vagy valós idejű IRQ-modell.

## 45. KÉPKOCKASZÁM: ~35 kocka/mp (javítja a korábbi 30-at)
- 1000:fb04 (képkocka-sync): vár, amíg a számláló [2353:017a] >= 0xc8 (200) ÉS [017a] mod 0x72 (114) == 0x6d (109) -> a következő ilyen érték 223. A 114 tick a 70 Hz-es VGA-visszafutás (a számláló az 1000:0900-as PIT-osztó/hang-megszakítás ütemében lép: ~8000 Hz / 114 = 70,2 Hz). 223 tick = ~1,96 visszafutás -> a játék ~35 kocka/mp-en fut (70/2). A natív motor FPS-e 35-re állítva (30 volt, tipp).
- Bizonytalan: a számláló pontos nullázási helye és a tick-frekvencia (8000 Hz a 0x1f40-ből következtetve, nem igazolva).

## 46. HALADÁS MENTÉSE
- A teljesített pályák a futtatható melletti `native\build\progress.txt`-be kerülnek (soronként egy pályaszám), induláskor betöltődnek; a térképen/listán csillag jelzi őket. Csak a pálya-teljesítések (nincs élet/érme/ellenőrzőpont mentés). Headless módban nem ment.

## 47. KAMERA (1000:e9c0, e96a) ✔
- Cél (bal-felső sarok) = játékos - (152, 92) (a játékos dobozának bal-felső sarkára számolva; közép-pontra: x-160, y-100). Mozgás képkockánként: d = cél - kamera; 8 küszöb (10, 25, 50, 75, 80, 85, 90, 95): ahányat |d| meghalad, annyi képpontot lép a cél felé (holtsáv +-10, max 8 px/kocka). Utána a pálya méretére vágva ([0 .. szél-320], [0 .. mag-200]); a képernyőnél kisebb pálya 0-n marad. Induláskor a kamera a célra ugrik.
- Natívban: main.cpp `follow()`; nagy ugrásnál (teleport, halál utáni újraéledés, >100 px) a kamera a célra ugrik (ez tipp).

## 48. JÁTÉKOS-ANIMÁCIÓ (az eredeti állapotgépéből) ✔
- A [2094] állapot a DS:28f0:0 függvénytáblára mutat (90 bejegyzés; a rutinok NEM voltak a Ghidra-listában, az emulátor memóriájából olvastam ki: emu\probe23.py, emu\seg1000.bin, emu\disasm16.py). Az 1000:8318 a sprite-címet számolja: v = [2096]*3 + [2190]; a lap-koordináta x = ((v % 0x500)/3)*16, y = (v / 0x500)*16 (40 bájt/sor, 16 sor = 0x280 egység); a maszk 16 sorral FÖLÖTT.
- Fő pózok (SPR00 lap, x,y): ÁLLVA (144,80) [0x191b], JOBBRA MENVE (176,80) [0x1921, állapot 0xd], BALRA MENVE (192,80) [0x1924, állapot 0x17], fordulás (128,80) és (160,80) [0x1918, 0x191e], gyors zuhanás (192,0) [állapot 0x26]. NINCS gurulás/forgás: járás közben egyetlen póz látszik (a szem a mozgás irányába néz); az ugrás/egyéb állapotok további képkockáit (pl. 0x1e: (0,96),(0,128)) nem vettem át.
- A korábbi natív rajz (x = px/4 % 12 oszlopos forgás) tévedés volt. Javítva a main.cpp-ben.
- Nyitott: a 'pók' az 1. pálya elején (3-as entitás, 64,134, mozgástípus 3 = vízszintes követés): lehet, hogy a követést valami feltétel vezérli (nem találtam), vagy a játékos póza téveszthette meg a felhasználót.
- Javítás a 48. fejezethez: a számolt lap-y NEM közvetlenül a sprite sora: a sprite-sorok 32 képpontonként vannak, a MASZK 16 sorral ALATTUK; a számolt y (pl. 80) a maszk-sorra esik, a sprite = y-16 (64). A (192,0) zuhanás-póz y-ja külön eset (0). Első változatban fehér töredékek látszottak (a maszkot rajzoltam).
- A 3-as entitás az 1. pályán (pók, mozgástípus 3, danger 0, hp 0) a kezdőhely mellett lebeg és vízszintesen követi a játékost: ártalmatlan (danger 0); a motor az adatot követi, az eredeti viselkedés nem igazolt.

## 49. ÖSSZEVETÉS AZ EREDETI KÉPERNYŐKÉPPEL (a felhasználó DOSBox-képe, 1. pálya)
- Játéktér: 320x176, alatta 24 soros zöld ÁLLAPOTSOR (4 szőrmók-ikon a kijelölttel, óra + idő (4:57), érme-gyűrű 00, szív 05). A kamera ezért 176 magas nézettel számol (cél = játékos-doboz teteje - 92 -> a játékos a nézet közepe alatt ~12 px-szel). Natívban: VH=176, állapotsor (típusok, érme, élet; az IDŐZÍTŐ még hiányzik - a szabálya ismeretlen).
- Lap-sor számítás JAVÍTVA: lap-y = (VRAM-sor + 80) mod 256 (a SPR00 lap a VRAM 176. sorától kezdődik); sprite-sorok 32 px-enként, maszk 16 sorral alatta. Pózok: állva (144,160) [elöl néző mosolygó golyó, lábakkal], jobbra (176,160), balra (192,160). Az üresjárati animáció (állapot 0xb: VRAM (0..80,176) = lap (0..80,0): a golyó szeme jobbra néz) még nincs a motorban - az eredeti képernyőkép ilyen kockát mutat.
- Entitások KEZDŐ alrekordja: +0x56 (nem mindig 0): az 1. pálya 3-as entitása az 1-es alrekorddal indul (nem látszik a pók), a 6/7/9-es a 9-essel. Natívban javítva (EntityDef.cur0). A 'pók' tehát nem az indulókép része volt.
- A mutató KÉZ (az 1. pálya elején a játékos felett, jobbra mutat) nem pálya-entitás: a FONT.LBM mutató-kéz sprite-jai (a játék rajzolja, útmutató). Még nincs a motorban.

## 50. JÁRÁS-ANIMÁCIÓ (állapotgép-lánc) - részlegesen
- Az állapotok MINDEN képkockán átváltanak egymásba, amíg a gomb nyomva: jobbra 0xd (p=0x1921, lap x=176) -> 0xa (p=0x1918, x=128) -> 0xd ...; balra 0x17 (p=0x1924, x=192) <-> 0x14 (p=0x191e, x=160); elengedéskor 0xb (gurulás/üresjárat), majd állapot 0 (állva, x=144). Natívban: a két póz váltakozik képkockánként (lap-sor 160).
- Állapot 0xb (1000:a022): a [2098] gyűjti a vx-et (+0x20, ha jobb gomb), 0x80-onként a [2096] képkocka 8-asával lép -> SEBESSÉGFÜGGŐ gurulás-animáció; p=0 (falnak nyomva: p=0x3700 = lap-sor 0, a golyó szeme jobbra néz). A p=0 lap-sora BIZONYTALAN (a lap-sor leképezés (y+80) mod 256 a y=0 sorra maszk-sort ad) - nincs a motorban.

## 51. ÁLLAPOTSOR AZ EREDETI KÉPLAPBÓL (SPR99.LBM)
- SPR99.LBM = HUD-készlet: 4 szőrmók-ikon (x=8,24,40,56; y=64; barna, piros, zöld, kék = 1..4. típus; a maszk 16 sorral alatta), a kijelölt típus keretes változata (x=16*k, y=96), óra (80,64), érme-gyűrű (140,64), szív (168,64), számjegyek (194+8k, ~98) és egyéb effekt-sprite-ok (szikra, lövedék-csóva). Nem elérhető típus: fekete sziluett.
- Kép szerinti elrendezés (320 px széles játékhoz): ikonok x=24,41,57,74; óra x=134; idő x=154; érme x=234, szám x=254; szív x=266, szám x=285; a sor y=176..199.
- IDŐZÍTŐ: a képernyőképen 4:57 az indulás után pár másodperccel -> VISSZASZÁMLÁLÁS 5:00-ról (tipp: a pályánkénti időkeret ismeretlen, a 0:00 elérésének hatása nincs megvalósítva). A típus-színek (sárga, piros, zöld, kék a CHOOSE.LBM szerint) az ikonok sorrendjével (barna, piros, zöld, kék) egyeznek.

## 52. TÍPUS 2 ENTITÁSOK = 'A' LAP (SPRnnA.LBM)
- A pálya-entitások lapja típustól függ: 2-es típus (danger 0: dísz/ártalmatlan) a SPR{világ+1}A lapról rajzolódik, az 1-es a SPR{..}B lapról (a 0-ás típus eddig B; nem ellenőrzött). 1. pálya: a 0/1-es entitás a száraz ág (A lap (80,160)), a 3-as entitás sub0 keret (72,64)-(103,87) az A lapon a MUTATÓ KÉZ (a B lapon pók volt - ez a 'pók' félreértés oka).
- Nyitott: a mutató kéz a képernyőképen a játékos felett (~-32 px) követi a játékost, a pálya-adat szerinti y (134) ennél 24-gyel lejjebb van, és a kezdő alrekord (+0x56 = 1) kerete (-1,72,79,119) nem kéz - az indulási alrekord/pozíció értelmezése még hibás: a kéz most nem látszik.
- 52. folyt.: az 1. pálya 3-as entitás alrekord-1/2 kerete nem érvényes kép (x0=-1 / 40x48 tárgy messze jobbra), ezért az érvénytelen kezdő keretű entitás a 0. alrekorddal indul (natív: EntityDef.cur0 csak érvényes keret esetén). Eredmény: a MUTATÓ KÉZ (A lap (72,64)) látszik, követi a játékost vízszintesen és kb. a képernyőképen látott magasságban lebeg (~105 vs 110).

## 53. FONTOS: a felhasználó referencia-képernyőképe az AMIGA verzióból volt
- A 48-52. fejezet összevetései (HUD, száraz ágak száma, mutató kéz, szőrmók-póz) az Amiga kiadás képén alapultak; a DOS adatok (amit a motor olvas) ettől eltérhetnek. Az Amiga-kép megegyezése nem cél önmagában: eltérés (pl. 1 vs 2 ág) NEM feltétlenül hiba. Pontos DOS-referenciához DOSBox-képernyőkép kell.

## 54. DOS-REFERENCIAKÉP (squakbert, 1. pálya) - ez MÁR DOS
- Az állapotjelző NEM zöld sáv: a teljes 320x200-as játéktérre van ráfestve alul, átlátszó háttérrel (ikonok x=8,25,42,58; óra x=144; idő x=160; gyűrű x=249/szám 265; szív x=280/szám 296; y=184). A 53. fejezet Amiga-megállapításai közül ez a HUD-sor érvénytelen; a VH=200 visszaállítva, a zöld sáv törölve.
- 1. pálya: HÁROM száraz ág (0/1/2-es entitás), a mutató kéz követ. Lap-választás: 2-es típus az A lapról, egyébként a B lapról, ha annak téglalapja üres, akkor az A lapról (az 1. pálya 2-es entitása típus 1 és az A lapon van).
- Lap-ellenőrzés (emu\sheetcheck.py, mind a 166 pálya, az entitások első alrekordja): a keretek többségénél MINDKÉT lapon van tartalom (A+B: ~600 db), így a lap-választás a típusból nem dönthető el biztosan; csak ~54 entitásnak üres mindkét lapon a kerete (érvénytelen, x0=-1). A 'típus 2 -> A, különben B (üres B esetén A)' szabály az 1. pályán és a DATA53 ellenfeleken igazolt; más világokban ellenőrzendő.
- Javítások (felhasználói jelzés): az érme-gyűrű képe elcsúszott (a mellette lévő '00' címke széle belelógott) -> x=138, szélesség 14. A MUTATÓ KÉZ egy idő után eltűnik (tipp: 525 képkocka ~15 mp; a valódi feltétel ismeretlen: lehet időzítő vagy a játékos haladása).
- A mutató kéz eltűnése (felhasználói leírás): villog, majd folyamatosan látszik, majd újra villog és úgy tűnik el. Natív: 525. kocka után 30 kocka villog (3-onként), 30 folyamatos, 30 villog, majd eltűnik. A kezdő időpont és a hossz becslés.

## 55. ENTITÁS-ÉLETCIKLUS (1000:2fc9 és környéke) - részleges
- [+0xc] állapot: 1 = AKTÍV (a 32cf ágon fut: sprite-frissítés, mozgás 3e6a, szilárd-logika 3b16/3d8b, útpont-érkezés 4036, 361e, 33a5); 2..3 = ALVÓ: a belépési zóna ([+0x10..+0x16] játékos-téglalap, [+0x18..+0x1e] alternatív zóna, [+0x20..+0x28] másik entitás-pozíció alapú ébresztés) beléptetésekor újraindul: pozíció := 0. alrekord útpontja, [+0x56]=0, számlálók nullázva, állapot=1; >=4 kikapcsolt. 33a5: ha az entitás alja >= [0x2198] (pálya alja), állapot=2. Az útpontra érkezésnél (4036..): ha az új alrekord [+0x36] bájtja != 0 -> állapot 2.
- 1. pálya 3-as entitás (mutató kéz): 0. alrekord (64,134), mozgástípus 3 (vízszintes követés, speed 5); 1. alrekord (344,134), mtype 5, a keret első szava -1 (érvénytelen); 2. alrekord (1072,128) mtype 0, keret (40,72,79,119). A kéz eltűnésének/villogásának oka NEM azonosított (nem a pálya alja, nincs zóna).

## 56. TELJES ANIMÁCIÓS ÁLLAPOTGÉP (1000:9c0f..b56b) ✔ részben natívban
- HELYES lap-leképezés (javítja a 48/50. fejezetet): p = [2190]+3*[2096]; lap-x = ((p%0x500)/3)*16, lap-y = (p/0x500)*32 (a 0x500 egység 32 lap-sor: sprite+maszk pár; a maszk 16 sorral alatta); p>=0x4ec0: második bank, lap-y = 480 + ((p-0x4ec0)/0x500)*32 (a piros elválasztó sáv a lapon).
- Állapotok és pózok: 0 állva (144,160); 0xd (176,160) -> 0xa (128,160) -> 0xb gurulás jobbra (0,0)+16*k (k: a [2098] gyűjti vx-et (+0x20 ha jobb gomb), 0x80-onként +1, 8 kép); balra: 0x17 (192,160) -> 0x14 (160,160) -> 0x15 gurulás balra (0,32)+16*k; megálláskor visszafelé 0xb -> 0xa -> 0xd -> 0 (FORDULÁS ill. kifutás); 0x26 esés (192,0): ha vy>=0x80 -> 0x23 (128,128), ha talaj -> 0, ha vx>=0x10 -> 0x1f (levegő jobbra, (0,64)+16*k), vx<=-0x10 -> 0x20 ((0,96)+16*k); talajra érve 0x1f -> 0xb, 0x20 -> 0x15; 0x1e lengés (208c): (0,192)/(0,256)+16*k (k 0..11 a szögtől); 0x28 sebzés/ütés (192,0); 0x1: hosszú várakozás (60 kocka után) véletlen üresjárati animációk (nincs átvéve); 0x58/0x59: lövés-pózok (nincs átvéve).
- Natívban: S_IDLE/S_A/S_B/S_D/S_L14/S_L15/S_L17/S_FALL/S_AIRR/S_AIRL/S_LAND/S_SWING (main.cpp). A bal/jobb átmenet-feltételek a jobb oldali kódból tükrözve (a bal oldali ág tükörképe).
- A MUTATÓ KÉZ eltűnése HELYZETHEZ kötött (felhasználó): natív: ha a játékos x-e eléri a 2. útpont x-ét - 16 (1. pálya: 344-16), a kéz villog (30 kocka), folyamatosan látszik (30), újra villog (30), majd eltűnik. A pontos küszöb tipp (az útpont-adatból származtatva); az idő-alapú változat törölve.
- A MUTATÓ KÉZ (újabb felhasználói leírás): MINDIG villog (4 kockánként vált), és az első kő (kő-ív) előtt tűnik el: natív: játékos x >= 140 -> eltűnik. A küszöb becslés (az ív az x~150..215 sávban van).

## 57. 1-ES TÍPUS: TÖLTÖTT LÖVÉS - KINÉZET ÉS POZOK (1000:2746, 85c5, 8656)
- Lövedék-sprite (2746): SPR99.LBM, méret = sebzés>>2 (0..3, 8 soronként): jobbra (8, 32+8k), balra (256, 19+8k), 24x8 px, a maszk 24 px-szel JOBBRA a sprite-tól. A farok a mozgás mögött van.
- Töltő/lövő pózok (SPR00): a földi és levegő-jobb/bal állapotokból (9c94, 9e17.. stb.) TŰZ nyomva + 1-es típus -> 0x59 (jobbra néz) / 0x58 (balra). Töltés közben: [1897]<4 -> jobbra (128,448), balra (192,448); >=4 -> jobbra (112,448), balra (176,448).
- Elengedés: a póz +3 cellaindex/kocka lépked: jobbra 112,128,144,160 (y=448), balra (176,448),(192,448),(176,512),(192,512); az utolsó póz 8 kockáig marad, utána jobbra 0xa (A), balra 0x14. Közben újra TŰZ -> vissza a töltő pózra.
- Natív: main.cpp S_CHG / S_REL állapotok, a lövedék a fenti rajzoló. Teszt: FURY_SHOT=<elengedés kockája> fury.exe <mappa> 1 <kockák> out.ppm

## 58. ÜRESJÁRATI ANIMÁCIÓK (állapot 1, 1000:8710) ✔ emulátorral kimérve
- Belépés (0-s állapot, 9c4c): vx=vy=0, talaj a láb alatt (f78e az y+8 ponton) -> [513d]++; 60 kocka után állapot 1. Kilépés: mozgás, levegő vagy TŰZ -> 0.
- Állapot 1: [2098]++; 60 kockáig alap póz (144,160), közben [18a3] = álvéletlen (szinusztábla, pozíció) mod 9 (3-as típusnál mod 10); utána a [18a3] változat lejátszása, végén [2098]=0 (újra 60 kocka várakozás).
- A változatokat az emu\probe25.py közvetlenül hívja (875c) típusonként; kimenet: emu\idle_anim.txt -> native\src\idle_anim.hpp (x, y, kockaszám). 4-es típus 0/1/3/8. változata azonnal véget ér (más feltételhez kötött: [1899]/[189b]).
- JAVÍTÁS: a 2. lapbank (p >= 0x4ec0) valódi y-ja 504 + 32*lap (nem 480+): a 0x4ec0 nem laphatár (15,75 lap = +24 sor). A balra lövés pózai ezért (176/192, 536).
- A 2-es típus változata (192,416) 6 kocka, majd (16,448) tartósan (a mérés 400 kockánál vágott).

## 59. UGRÁS - EMULÁTORRAL ELLENŐRIZVE (emu\probe26.py) ✔
- Az eredeti 1000:77fe közvetlen hívása kockánként (talajról, FEL az 1. kockán): vy = -85,-75,-65,-55,-46,-37,-28,-19,-10,-1, majd +6,+13,..,+72. Csúcs 421 egység = 13,16 px, 10 kocka fel, ~21 kocka a földet érésig.
- A natív motor (FURY_JUMP teszt) kockára ugyanezt adja (yf 5360 -> 4939 = 421).
- [0x140e] (fix -0xba ugrás) írása az EXE-ben csak nullázás (0x055d) -> ez az ág sosem él; [557d] korábban is mindig 0.

## 60. IDŐKORLÁT (1000:2825, 28bd, 2dd5) ✔
- Számláló [b8eb] = a pályafájl (kicsomagolva) 25430. bájtja (DS-bázis: 0xb803 - 25198). A főciklus (1000:066d) kockánként hívja: -1. Kijelzés: mp = t/30 (perc = mp/60), 35 kockánként frissül, tehát a játékórája ~17%-kal gyorsabb a valós időnél.
- Értékek: 1. pálya 9028 (5:00), sok pálya 9602 (5:20) / 9002 / 9572; legrövidebb 222 (0:07), leghosszabb 18028 (10:00).
- t/35 <= 9 és t%35==0 -> hang 24 (figyelmeztető ketyegés). t < 0x134 -> forgó óra (SPR99 (208 + 16*((t%28)/4), 64), páratlan kockákban rajzol). t < 300 -> az idő villog ((t/15) páros: rejtve).
- t == 0 és állapot 5 -> [1fb9] = 0xc (vagy 0xd, ha [5225]) = lejárt. Natív: halál + teljes idő újra (a 0xc pontos következménye nincs megfejtve).
- Időbónusz: a (0,3) gyűjthető csempe [b8eb] += 900 (= +30 kijelzett mp).
- HUD számjegyek: SPR99 (192 + 8d, 96), 8x16, maszk 16 sorral alatta (fekete körvonal).

## 61. LEJÁRT IDŐ ÉS BÓNUSZPÁLYÁK ([5225] mélység) - részben
- Lejárt idő: [1fb9]=0xc (fő pálya) vagy 0xd (ha [5225]!=0, azaz bónuszpályán vagyunk). Mindkettő 0x3f (63) kockát vár, a játékos áll (vx=vy=0). 0xc után 6ceb: élet nincs -> játék vége (6d79); különben újratöltés (5db). 0xd után 6d43: [5225]--, a szülő pálya állapota visszatöltődik ideiglenes fájlból (e90a: 0x63b6 bájt a DS:558d-től, utána törli) -> folytatás a szülő pályán.
- [5225] = bónuszpálya-mélység; e7c7 növeli (állapot 0xa vége, e79a: a jelenlegi pálya állapota fájlba (e8d5), majd a [558f] célpálya betöltése).
- A bit15-ös portál (1000:68ec): első érintéskor [5227] = jelenlegi pálya, [558f] = cél & 0x7fff, újraéledési pont = a b923+4i táblából (ha nem -1), különben a ráigazított pozíció. Ha a b937+2i szó (fájl: 25506+2i) != 0 -> állapot 0xa (0x3f kocka), utána ÁTLÉPÉS a célpályára (bónusz); különben csak ellenőrzőpont ([1fbf]=0xa). Nem nulla jelző csak 6 portálon: 62. pálya (-> 160/161/162) és 81/183/285 (-> 84). A többi bit15-ös portál célja (100+) ellenőrzőpont-ként viselkedik; hogy a [558f] átírása mire hat (pl. halál utáni újratöltés), nincs megfejtve.
- Natív: lejárt idő = 63 kocka várakozás bemenet nélkül, majd halál (élet -1) és teljes idő. Bónusz-átlépés még nincs.
- MEGVALÓSÍTVA (natív): bónusz-portál (jelző != 0) -> 63 kocka várakozás (fizika áll) -> a szülő Game-állapot verembe (main.cpp `parents`), a célpálya betöltése (érme/élet/típus megmarad). Bónuszban kijárat-portál (0xe) vagy lejárt idő (0xd) -> 63 kocka -> a szülő visszaállítása, újraéledés a portálhoz tartozó ponton (b923 tábla / igazított pozíció). Teszt: FURY_TP=968,200 FURY_TP2=144,16 fury.exe <mappa> 62 300 out.ppm (62 -> 162 -> vissza 62, (576,151)).
- JAVÍTÁS: kezdő/újraéledési pozíció az eredeti szerint (1000:eda8): [2070] = (x+16)<<5, [2072] = (y+16)<<5 (a játékos doboz bal felső sarka (x+8, y+8)). Korábban 8 px-szel balra és 16 px-szel feljebb volt -> a 162. pálya kezdőpontja a kijárat-portálba lógott. 181 pálya ablak nélkül hibátlanul fut.

## 62. MINDEN bit15-ÖS PORTÁL BÓNUSZ-BEJÁRAT (javítás a 61. ponthoz) ✔
- 697b ág (jelző == 0): [1fbf]=0xa -> 49e8: hang 8 + a játékos szétrobban részecskékre (4a27: 177 részecske a 0x365a szegmens (dx,dy) pályáin, amíg mind y<0), utána [1fb9]=0xa, 0x3f kocka -> e79a: a szülő mentése, a [558f] célpálya betöltése. A látogatott jelző marad (egyszeri bejárat). Jelző != 0: azonnal 0xa, a jelző törlődik (újra bejárható).
- Tehát NINCSENEK "ellenőrzőpontok": a 77 bit15-ös portál mind bónuszpályára visz; a visszatérési pont (b923 tábla vagy igazított pozíció) a [74af] (kezdőpozíció) felülírása a szülő mentett állapotában.
- Fájlnév: DATA([558f]+1) (1000:1e56). A kijárat-portál célja is [558f] = a KÖVETKEZŐ pálya indexe (fájl +1); <= 80 -> világtérkép + mentés (20e4 tábla), > 80 -> közvetlen betöltés.
- Natív: jelző 0 -> 63+40 kocka várakozás + hang 8 (a részecske-animáció hiányzik), jelző != 0 -> 63 kocka. Teszt: FURY_TP=1240,152 fury.exe <mappa> 2 200 -> DATA101.

## 63. SZÉTROBBANÁS (1000:4a27) - RÉSZBEN FEJTVE, NINCS NATÍVBAN
- Részecske-tábla: 0x2a0c, 177 (0xb1) rekord, 10 bájtosak: [+0] x, [+2] y (szó), [+8] mozgás-jelző (bájt), [+9] állapot (0 = nem mozog/kész, !=0 = mozog; y<0-nál 3-ra áll), [+0xa]... a rekord 10 bájtos.
- Mozgató tábla: 0x365a szegmens (emu\seg365a.bin, dx,dy előjeles bájtpárok). Kockánként [1eff] += 4; a k-adik részecske az eltolást a [1eff]+2k offszeten olvassa: pozíció += (dx,dy) -> minden kockában más lökés (ezért szóródik szét).
- Indítás: 49e8 -> 50ca (kezdőpozíció a játékosból, [21f1]=x/40, [21ef]=..., ez a spawn-rutin 50ca..54fe), hang 8, [1fc1]=1.
- Vég: 4d9a: ha minden részecske [+9]==0 -> [1fbf]=0 (kész). Rajzolás: a 2a0c rekordok sprite-ja még nincs kikeresve.
- HIÁNYZIK: spawn-pozíciók teljes képlete (50ca..5160), a részecske-sprite, és a 4a27 y<0 szabálya pontos hatása.
- KIEGÉSZÍTÉS (63): spawn 50ca: a képernyőn lévő 16x16 póz minden nem 0 színű képpontja egy részecske (sorfolytonos, max 177), helye a doboz bal felső sarka ([5591],[5593]) + (x,y), színe [+8]. Rajz 5060: 1 képpont a saját színével, ha a pályán belül van. y<0 -> [+9]=3, a törlő (4ff3) 0-ra állítja; ha mind 0 -> vége. A tábla eleje (2048 bájt) natívban: src\explode_tab.hpp (a legmélyebb pályán is <90 kocka, offszet < 360).
- MEGVALÓSÍTVA natívban: halálkor és az egyszeri bónusz-bejáratnál (Game::explode 1/2, main.cpp parts). Halál után újraéledés, bejárat után 63 kocka, majd átlépés. A forrástábla eredete (melyik fájlból / generált-e) ismeretlen.

## 64. HALÁL: SZÉTROBBANÁS (1000:4d4e) ✔ - a spirál (63) csak a titkos bejáraté
- [1fbf] halál-fajták (49a4 elosztó): 1 = 4d4e szétrobbanás (hang 1; ellenség/összenyomás stb., 649e/6507/6570/65d6/66ae/6720/6838), 3 = 4db9 (hang 6, 69e1), 4 = 4c87 (hang 12, a 0x754b = fájl 8118 "cél-zóna" téglalapok, 6657 -> utána állapot 0x11), 5 = 4a88 (hang 3, 607a), 0xa = 49e8 spirál (hang 8, titkos bónusz-bejárat). A 3/4/5 még nincs natívban.
- 4d4e: spawn (50ca, a póz képpontjai), a 0x211a:0x162 tábla (177 x (vx,vy), ±20) átmásolása 0x211a:0-ra; 4f7d kockánként: pos += v, vy += 1 (bájt); y >= pályamagasság -> kész. Vége -> [1fb9]=0x10, 63 kocka. Tábla: emu\probe29.py -> seg211a_162.bin -> src\explode_tab.hpp DEATH_TAB.
- Leesés a pálya alján (0xb): robbanás nélkül, 63 kocka. Lejárt idő (0xc): robbanás nélkül (a 63 kocka már letelt).

## 65. TELEPORT- ÉS FOLYADÉK-ANIMÁCIÓ ✔ (a 64. pont 3-as és 4-es fajtája)
- A fájl 8118-as 5 téglalapja (DS 0x754b) NEM cél-zóna, hanem FOLYADÉK (6630): átfedés -> [1fbf]=4, felszín [1efb] = a téglalap y0. 4c87: spawn, hang 12; 4cc6 kockánként: y+1; y == felszín -> szín 3 (páratlan [1efd]+k-nál 5); y >= felszín -> x += tab[t+k] + c (c = +1/-1 váltakozva részecskénként); vége, ha y == (lökés + felszín + 15) vagy y >= ... + 21. Utána [1fb9]=0x11, 63 kocka, élet -1, újrakezdés. Tábla: 0x1ffa:0 (LIQUID_TAB). 20 pályán van folyadék.
- Teleport (69c3): [1fbf]=3, cél bal felső sarok = (tx-8, ty-8). 4db9: spawn, hang 6 (és a 0x35. kockában újra); 65 kockán át a középpont a DS:0x1f0d súlytábla (0..512, lágy indulás/érkezés) szerint halad a célba, a részecskék a 0x2147 örvénytáblát kapják ((k>>5)*256 + ((8k + 2t) & 255)); a 0x41. kockánál a játékos a célon (középpont = sarok + 7). Natívban: Game::explode 3/4, main.cpp.
- Az 5-ös fajta (607a, 1875 állapotgép, hang 3) még nincs megfejtve.

## 66. TÍPUSVÁLTÁS-ANIMÁCIÓ (5-ös fajta: 1000:5f5a/6041 + 4a88) ✔ (a fokozatos újrarajzolás nélkül)
- Indítás (5f5a): legalább 2 elérhető típus (vagy 1, ami nem a mostani), nincs TŰZ, vx=vy=0, talajon, nincs kampó, [1fbf]==0, normál állapot, LE gomb -> 6041: a láb alatti pont (x0+7, y0+16) a tiltó felületeken (490f: DS 0x74d3 = fájl 7998, és 0xb8b7 = fájl 25378, 5-5 téglalap)? Ha igen: csak akkor szabad, ha [b8e9] (fájl 25428) != 0 és a küszöb [74b3] > [b8e9]. Szabad -> [1875]=1, [1fbf]=5 (animáció, hang 3).
- 1875: 1 = LE engedésére vár -> 2; 2: BAL -> hang 4, típus visszafelé (4->3->2->1->4, csak elérhető) -> 4 (BAL engedésére vár, majd 2); JOBB -> előre -> 5; keringés közben ([1871]==1) LE/FEL/TŰZ -> 3 (megerősítés, [1867]=1, [1871]=2); 3: LE engedésekor 0. Váltáskor (620d) a régi típus színindexű részecskék az új típus színindexét kapják (a test színindexe = típusszám).
- Animáció (4ace, [1871] fázis, [1873] = 2*lépés): 0 = szétnyílás (12 kocka), a k. részecske a DS:0xd2a3 24 (dx,dy) párjából a [(t+k) mod 24]-et kapja; 1 = keringés (24-es ciklus, választásig); 2 = keringés a 12. lépésig, ott hang 5 és 3. fázis; 3 = összeállás: 11 kocka, dupla lépés (4b38), a végén minden részecske kész -> a játékos újra látszik.
- HIÁNYZIK: 62fb (a 3. fázisban az új sprite fokozatos, képpontonkénti kirajzolása, [1863],[1865] pásztázás).
- 62fb NEM rajzol: a 0x36ce eltolás-lista szerint (3000 képpont/kocka) a memóriabeli SPR00 lap test-árnyék képpontjait a típus színindexére (1..4) írja át.
- TÍPUS-SZÍNEK ✔ (f393): a képernyő-paletta a pálya DECOR palettája (2353:0x1e8 cél-paletta, 6 bites). Test-árnyék = paletta[típus] (1..4), test világos (DAC 5) = paletta[típus] * 2 (max 63), sötét pályán ([b920] = fájl 25483 == 1) / 2. Natív: a játékos lapja a DECOR palettával rajzolódik, pal[1] = árnyék, pal[5] = világos. (Az ellenség-lapok még a saját LBM-palettájukkal.)
- ENTITÁS-LAPOK IS a képernyő-palettával ✔: DECOR paletta 0..15, az 5-ös = a szőrmók világos testszíne. Eltérés a saját LBM-palettától: 2. világ (8,15), 3. (7,8), 5. (2,7,8), 6. (3), 7. B-lap 11 színben, 8. (5). A maszk továbbra is a lap saját palettája szerint (Canvas::blit pal paraméter).

## 67. KIJÁRAT-CÉLOK = KÖVETKEZŐ PÁLYA ✔
- A kijárat-portál célja ([558f]) adja a folytatást, fájl = DATA(cél+1). Több kijáratú pályák: 11 -> 12 vagy 21, 21 -> 22 vagy 31, 31 -> 32 vagy 41 (rejtett ugrás a következő világba), 73/74/75/77 -> 174/175/177/178 (bónusz-ág), a 9. világ (81..92, 181..190, 281..285) labirintus: több kijárat, különböző célokkal; 85 -> 1 (vége?).
- Natív: Game::nextLevel; ugyanazon világon belül (vagy > 81) közvetlenül indul, másik világba a világtérkép jön (az eredeti <= 80-nál térképet mutat és ment).
- Az állapotsor (SPR99) is a képernyő-palettával rajzolódik (a maszk a saját palettája szerint).

## 68. OPL3 EMULÁTOR LETÖLVE (zenéhez)
- Nuked-OPL3 (nukeykt, LGPL 2.1): `third_party\nuked-opl3\opl3.c`, `opl3.h` (GitHub master, 2026-11-22). Még nincs bekötve a natív motorba; a KMD zenefájlok lejátszója készül rá.

## 69. ZENE KÉSZ ✔ (KMD lejátszó, 8dd3 szegmens -> src\kmd.hpp, Nuked-OPL3)
- Időalap: INT 1Ch (1000:0892) -> 8dd3:32bf -> 34d2 tick, PIT osztó 0x5d37 = 50 Hz (a [13fc]==1 engedélyezi). Dalváltás (1000:08be): ha a fájlnév más, 32c9 betöltés + 33cc indítás. Pályán DS:b9cf[világ] (desert2, pyramid2, lagon2, foret2, fin2, souster2, village2, montagn2, chateau2, machine2), ha [20ee]==1 a "2" nélküli változatok (b9e3); menü/térkép: intro2 (0912, DS:beea).
- Formátum: fejléc 0x8a bájt ([0] hangszínszám, [1] sorrendhossz, [3..0x82] sorrend, [0x83..0x86] BD/SD/CY/HH hangszín, [0x87..0x89] a 6/7/8 csatorna hangja), hangszín 0x1c bájt (+0x10-től 11 OPL bájt: 20/40/60/80 mod+viv, E0 mod+viv, C0), minták 64 sor x 30 bájt (6 x (hang, hangszín, effektus, paraméter) + 6 bájt ütős: BD-bitek, HH/CY/-/SD/BD hangerő). ProTracker-szerű: Amiga-periódusok (cs:0x2139), periódus -> OPL szó tábla (cs:0x139, 3ded számolja), hangerő-tábla cs:0x315d, effektusok 0..F és E0..EF.
- Hű átvétel az eredeti hibáival: arpeggio 0. fázisa megszakítja a tick többi csatornáját (pop di/ret), E1x mindig 2-vel csúszik, EC nem ír, tremolo a vibrato-pozíció előjelét nézi, negatív periódus a szegmens csatorna-struktúráiba indexel, 0/0xff ütős hangszín a regiszter-gyorsítótárból olvas, a B-ugrás után a sor többi csatornája még a régi mintából olvas (les di), a sebesség [8b] dalváltáskor megmarad (kezdetben 6).
- ELLENŐRZÉS: emu\probe32.py az eredeti lejátszót hívja (3d4c, 32c9, 33cc, 32bf) és naplózza az OPL-írásokat; native\tools\kmdlog.cpp ugyanazt a natív lejátszóval. Mind a 22 dal 6000 tickig (2 perc/dal) egymás után: 374416 írás, BÁJTRA AZONOS.
- Natív: audio.hpp (SDL 22050 Hz, mintánként 50/22050 tick-akkumulátor, OPL3_GenerateResampled), build.bat a third_party\nuked-opl3\opl3.c-t külön fordítja. M = hang/zene be-ki (alapból néma). Próba: tools\kmdwav.cpp -> build\desert2.wav, intro2.wav.

## 70. AZ EREDETI MENÜ ÉS ÁTVEZETŐ KÉPERNYŐK (89fa szegmens) ✔ natívban (src\frontend.hpp)
- Fő folyamat (1000:049a..05d6): intro2 zene (0912) -> 12af TINIES.LBM + ZOOM.LBM logó (4 kocka, 132x72, (96,16), 5-5 visszafutás), 1242 KALISTO.LBM, 1457 MADEBY.LBM (közreműködők) - mindegyik 600 (madeby 1200) visszafutás vagy gomb ([140d]); gombra [15d]=0, a többi kimarad és jön a menü (89fa:06e5); gomb nélkül demó (DEMO1-3, [558f] = 0x34/0x23/0x18) - a demó NINCS megvalósítva (a natív újrakezdi a bevezetőt).
- Időzítés: minden lépés egy VGA-visszafutás (35be, 70 Hz); fel-/lehalványítás 64 lépés (2d70/2df1: DAC = paletta * bl >> 6, a 0x5092 puffer fa00-s palettájából = az utoljára betöltött kép).
- Szövegek: DAT\MESSAGES.ENG (a nyelvet a LANG.EXE a VGA-memóriában hagyja, [145], 1 = angol), "txxt<kulcs>" + CR LF + sor(ok); listáknál az n. elem körbeforogva (1f7e). Nagy betű (1d26): FONT.LBM 10x10, DS:0x175 tábla (a-z 0.., A-Z 32.., 0-9 64.., szóköz 58), soronként középre ((32-hossz)*5), '|' sortörés (első sor -9, +14). Kis betű (1b3b/1c21): a MADEBY kép 97. sorából, 5x6, x = (c-0x40)*5+0x2f, utána a betűsor letörlődik.
- Főmenü (06e5): üres lap + FONT.LBM; "Replay previous game" (y20), Game A-D: "<név> <pálya neve a txxt***l*** listából>" (y40,55,70,85), New game (120), Sounds setup (140), Choice of music (155); mutató = FONT.LBM (0,32) 56x48, y = {25,40,55,70,105,125,140,155}[kurzor]; 7200 visszafutás tétlenség -> vissza a bevezetőre. A 8. (rejtett) pont csak [16a] >= 10 esetén (epilepszia-teszt / Sausage / Black screen / Noise, 0d91) - a futó eredetiben [16a] = 0, tehát nem jelenik meg.
- New game (08c4): "Restart game:" + Game A-D + Return to menu; a választott hely haladása 0 és indul. Hangok (0bf6, SONS.LBM) / zene (0ac1, MUSIQUE.LBM): bal/jobb = [20ec] hang be/ki, [20ee] Classic ("2" dalok) / Fun (a "2" nélküliek); mutató FONT.LBM (88,32) 16x20, x 0x68 vagy 0x128, 8 px/visszafutás csúszás, a háttér a 0x9600 lapról.
- Mentés DAT\GAMEDAT.BIN (1000:1d46/1dfe): 10 szó [20e2..20f4] (hely, 4 haladás, hang ki, Fun zene, menükurzor, újrakezdés-kurzor, epilepszia-jelző), bájtonként ror 2 ^ 0xe9. Natív: az exe melletti GAMEDAT.BIN, azonos formátum.
- Indítás: [558f] = (haladás / 5) * 5 (0510), 494c: 5 élet (a natív eddig 3-mal indult - javítva). Pálya vége (e72d): <= 0x50 -> haladás = következő index, mentés; utána 0580: 217d (világ eleji VILÁGTÉRKÉP-animáció, PLANET.LBM + SPRITE2/3, 230f - NINCS még natívban), 225a: PRESENTn.LBM (n = index/10+1, csak index%10==0) 360 visszafutás vagy gomb, majd "Press any button" (y180) és gombra vár; 1e54: index < 0x50 -> INTER.LBM + "***v***|***a*** ***l***|level ***x*** !" (a FONT képpontjai az INTER palettájával, y95), gombra.
- Game over (6ceb: halál után [1ef7]==0 -> 6d79 -> 89fa:2170): INTER + txxtgameover lista ([558f]+[2070]+[2072]). elem, majd újra a hely 5-ös blokkjáról 5 élettel (0506). Lejárt idő bónuszban: 215f (txxttimeout) - natívban nincs.
- Nincs még: demó, a rejtett menüpont. (A 89fa:0/e7/142/23b NEM tanító képek, hanem átvezető animációk - 72.)
- Teszt: FURY_FRONT=1 FURY_KEYS="200:k,430:f" fury.exe <mappa> 1 <visszafutás> kep.ppm (u d l r f k = fel, le, bal, jobb, tűz, bármely).

## 71. VILÁGTÉRKÉP (89fa:217d -> 230f) ✔ natívban (frontend.hpp planetScreen, táblák: src\map_tab.hpp a 89fa:3603..3993-ból)
- Csak index % 10 == 0 és <= 0x50 esetén, a pálya betöltése és a zenecsere ELŐTT (az előző dal szól). PLANET.LBM -> mindkét lap + 0x9600 háttér; SPRITE2.LBM (a PIC\ANI.LBM ideiglenes fájlon át a 0x4092 pufferbe) = animációk; SPRITE3.LBM (0x5092) = a gép nagy képkockái + a paletta.
- Kettős puffer: kockánként lapcsere, 35be + 27fc (benne 3 visszafutás) + 2b2c = 4 visszafutás/kocka (felfényesítéskor +1, 2e38). Halványítás 1-től 4-es lépésekkel.
- 27fc: 11 végtelenített animáció (CS-táblák (srcx,srcy), célhely/méret a kódban), a hullócsillag és a jelölő régi helyének visszaállítása a háttérből; [51a5]++.
- 2b2c: hullócsillag ([51a5] >= 0x64: a 0x36c3 tábla, -1 -> 0), állandó díszek, az ÚT: a 0x3993 tábla (x,y) pontjai (y=-1 szakaszhatár, y=0 kihagyva) 0xef színnel; a [51b9]=index/10 előtti szakaszok teljesen, az utolsó (index/10-1.) 4 kockánként egy ponttal; a jelölő (SPRITE2 (keret*8+irány, 0x88) 8x8) 1 px/kocka követi az utolsó pontot (-3,-3); 1. világban fix (65,109).
- 0x50 (gép): 25d4 - felfényesítés közben és 100 kockán át a 266d a SPRITE3 kockáit a (216,152) / (184,120) helyre a lapra ÉS a háttérre másolja (a gép kiemelkedik), plusz egy animáció ([1401]).
- Gombra lehalványít; utána világ eleji kép (225a) és pálya-bevezető (1e54).
- Teszt: FURY_FRONT=1 FURY_PROG=30 FURY_KEYS="200:k,430:f" fury.exe <mappa> 1 1400 kep.ppm.

## 72. ÁTVEZETŐ ANIMÁCIÓK (89fa:0 TIME, e7 VIE, 142 EXP, 23b ACIDE) ✔ natívban (frontend.hpp cinematic)
- Kiváltók (1000:e1f6 állapot-elágazás, [1fb9]): 0x10 (szétrobbanás vége) -> e7f1 -> EXP; 0x11 (folyadék) -> e828 -> ACIDE; 0xc (lejárt idő) -> e858 -> TIME; 0xb (leesés) -> nincs animáció; mindegyik után 6ceb (újrakezdés / game over). Pálya vége (e70b) és bónusz kijárata (0xe, e8a6): ha [0xc] == 1 (életet szerzett: 100 érme 5ee2 vagy extra élet 5f2f) -> VIE. Bónuszban lejárt idő (0xd -> 6d1e): 89fa:215f INTER-tábla a txxttimeout szöveggel. Demóban nincs.
- Lejátszó (0296): X1 = PIC\xxx1.LBM (0x4092), X2 = xxx2.LBM (0x5092, a paletta is), X3 = xxx3.LBM (0x6092); kockák 104x100 a (0|0x68|0xd0, 0|0x64) helyekről, kép a (108,20) ablakban, kettős pufferrel kockánként 6 visszafutás. X1 6 + X2 6 kocka, majd az X3 első 4 kockája körbe, közben kockánként egy 2e7f: fényerő 64-ről 1-gyel le (gombra azonnal 0), < 0 -> vége.
- Szöveg (fekete háttér, y=0x8c, FONT.LBM): TIME = txxttimeout lista ([558f]+[2070]+[2072]). eleme; EXP = "GAME OVER" (txxtgogo), ha [1ef7] == 0.
- Paletta: TIME a 96..111, EXP a 32..63 színeket a típus színére írja át (1 = (62,62,0), 2 = (62,0,0), 3 = (0,62,0), 4 = (0,0,62)), elemenként a nem nulla összetevők -2-vel (TIME 3-as típusnál -3).
- Natív: Game::cine / deathCine / lifeGained / bonusTimeout; a main lejátssza, utána Game::afterDeath(). Teszt: FURY_FRONT=1 FURY_CINE=1..4 FURY_FURRY=1..4 [FURY_NOLIVES=1] fury.exe <mappa> 1 <visszafutás> kep.ppm.

## 73. DEMÓ ✔ (lejátszás) + PÁLYAKEZDÉS + VGA-SÍKOS EMULÁTOR (fizika-orákulum)
- Demó (1000:052e, 0842, 0802): DAT\DEMOn.BIN, kockánként 1 bájt (bit0 bal [1f91], bit1 fel [1f95], bit2 jobb [1f93], bit3 le [1f97], bit4 tűz [26e8]), max 0xfa0 bájt a DS:0434-re; [433] = 0,1,2 körbe -> [558f] = 0x34 (DATA53), 0x23 (DATA36), 0x18 (DATA25); 5 élet, 1-es típus; világtérkép/bemutató/pálya-bevezető nincs (0594, 05af). Gomb a demóban (4210): [3]=1, a szőrmók szétrobban ([1fbf]=1); a halál után (6cef) 6d79 -> 049a: gomb volt -> menü, különben újra a bevezető és a következő demó. Demóban nincs EXP-animáció (e819). Natív: main.cpp startDemo/endDemo, Game::demoMode/demoOver; teszt: FURY_DEMO=0..2 fury.exe <mappa> 1 5000 x.ppm (soronként "D<kocka> bájt xf yf vx vy típus").
- PÁLYAKEZDÉS (1000:e1f6 állapotok, emulátorral mérve): 0 (1 kocka), 1 (63 kocka, e317: 18 szín áttűnése 0970), 2 (1), 3 (e354: belépő animáció, a DS:1fc7 tábla 8,12,..,28,0x46,0x64 két kockánként; 0x46-nál a játékos a helyére kerül: [2070] = ([74af]+8+7)<<5 - tehát +15, nem +16), 0x64 -> 4 -> 5. A fizika (550d, [1fb9] <= 5) a 78. kockától számít. Az óra (2825) végig jár. Minden (újra)betöltéskor lefut (5db, 6d6e). Natív: Game::intro (78 kocka), a játékos addig nem látszik; respawn (x+15)<<5.
- EMULÁTOR: a teljes futásban a játékos ütközése a VGA-memóriát olvassa (550d előtt es=a000, f78e pontütközés) -> a sík nélküli emulátorban a játékos nem mozdult. Megoldás: emu\vga.py (A000 MMIO: 4 sík, latch, térképmaszk, olvasási sík, írási mód 0..2, bitmaszk, logikai függvény) + a 1000:fb04 képkocka-szinkron rövidre zárása (2353:017a := 223). emu\probe36.py <utasítás> <kimenet>: kockánként (a 0802-nél) xf yf vx vy állapot ... -> emu\demo_oracle3.txt (DATA53, 1200+ kocka).
- ÖSSZEVETÉS (demó 1): a 78..86. kocka kockára egyezik (zuhanás). ELSŐ ELTÉRÉS a földet érésnél (87.): eredeti y 2328 -> 2352, pattanás vy=-53 és vx=+6 (lecsúszik a párkányról, a 109. kockán +162 egységes ugrás x-ben = oldalirányú kitolás), a natív 2288-nál (2 px-szel feljebb) áll meg, vy=-48. A natív függőleges/oldalirányú ütközés (game.hpp 340-364) közelítés; a hű átírás: 79c6 (integrálás + lejtőkövetés: lent), 7b50, 7e00, 5733, 6dc3, f78e. A natív demó emiatt a 272. kockánál meghal (ellenség).
- 79c6: x += vx, y += vy; ha vy == 0 és a (x>>5, (y>>5)+8) pont szilárd: 1 px-enként lefelé keres 8 px-ig (y += 0x20..0xe0), ha a láb alatt sincs, oldalra 1-3 px-et néz és vy = |vx|.

## 74. JÁTÉKOS-FIZIKA SZÓ SZERINT (1000:550d lánc) ✔ - a demó 1 a 234. kockáig kockára egyezik
- Sorrend (550d): 582f, 5a36, 5d78, 59b5, 73cf (mozgó platform alatt: 757b, vitel 748e/7529/7552), 6e5a, 5733 (talaj), 77fe (sebesség), 71ec (rugó: csak a 0. entitás), 77b1, b890, 7092, 79c6 (integrálás), 70f0, 6dc3 (szélek), [206e] mentve -> 7b50/7e00 -> vissza, 6e14, 7149, 7292 (platform-ütközés 757b-vel), 55a5, 82f9.
- f78e = terep-képpont (a VGA 16 színű bitsíkos pályaképe; a natív solid() ugyanezt adja). 81ff = mérő: (X,Y)-ból (dx,dy) lépésekkel halad, amíg SZABAD (szabad: csempeszabály, y >= pályamagasság, vagy szilárd képpont, de a 75eb szerint átjárható); a maradék lépésszámot adja.
- 75eb: 1-es típusú, nem 0 [+1] jelzőjű aktív entitás dobozában (x <= x0+(x1-x0)-8) a terep átjárható. 757b: 0-s típusú, 0 jelzőjű entitás a RÉGI helyén ([+0x4c],[+0x4e]).
- 5733 / 5712: a láb sorában (Y+8 ill. Y+7) az X pont; ha szabad, X+1..X+15 közül az első szilárdtól visszafelé 16 pont -> [206e].
- 77fe: a natív már pontos volt; 77b1 (ÚJ): ha (X,Y+8) szilárd és (X+1,Y+8) szabad: vx += 6, különben ha (X-1,Y+8) szabad: vx -= 6 (legördülés a peremről).
- 79c6: (Xo, Yo+8) a régi helyről; x += vx, y += vy; ha vy == 0 és (Xo,Yo+8) szilárd, és az új (Xn,Yn+8) szabad: lefelé Yn+1..+7 az első szilárdig y += 0x20*k; ha nincs, (Xo+-1..3, Yo+7) (vx <= 0 esetén jobbra) találatnál vy = |vx|, y += |vx|.
- 6dc3: x < 0x100 -> 0x100 (vx <= 0 -> -vx); y < 0x100 -> 0x100; x > szélesség*32-0x100 -> oda (vx >= 0 -> -vx); 16 bites előjel nélküli összevetés.
- 7b50 (vy > 0): ciklus: 5712 talaj -> y-1 px, vy = -|vy|*0,8, amíg talaj: y-1 px; különben 81ff(0,+1,8) = n: n == 0 -> kész; y -= n px; a talált pont (ex,ey) mellett (ex+1,ey) szabad: (ex+2,ey+1) szilárd -> pattanás, különben vx = vx*7/10 + vy*7/10, vy = 0 (csúszás jobbra) és újra; (ex+1,ey) szilárd: (ex-1,ey) vagy (ex-2,ey+1) szilárd -> pattanás, különben vx = -((-vx)*7/10 + vy*7/10), vy = 0; pattanás: vy = -|vy|*0,8 és újra. Utána 81ff(-1,+1,3) x+=n, (+1,+1,3) x-=n, (+1,0,8) x-=n, (-1,0,8) x+=n (vx előjel a fal felől el, *0,8), (0,-1,6) y+=n.
- 7e00 (vy == 0): mint fent, de 557f/5581 jelzők a (ex-1,ey-1)/(ex+1,ey-1) pontokból (75eb-vel), utána (+1,0,8)/(-1,0,8) a jelzőktől függően, (-1,-1,5): x+=n,y+=n,vx=-vx*0,8; (+1,-1,5): x-=n,y+=n. vy < 0 (8029): (0,-1,6) ismételve: y += n, vy = |vy|*0,8; (+1,0,8), (-1,0,8); (-1,-1,4): y+=n, x+=n, vx = -vy*0,8, vy = -vx*0,8; (+1,-1,4): y+=n, x-=n, vx = vy*0,8, vy = vx*0,8.
- PÁLYAKEZDÉS: 78 kocka (a 3-as állapot 0x46 értéke 2 kockán át újra elhelyezi a játékost, a fizika a 78. kockától számít). Az ENTITÁSOK ez alatt (és halál/robbanás alatt) is mozognak -> Game::moveEntities() minden kockában.
- Eredmény (emu\probe36/37/38 + native\tools\democmp.sh, entcmp.py): a játékos 79..234. kocka kockára egyezik; ugrás változatlanul pontos; 181 pálya fut.
- HÁTRA (a demó további eltérései): entitás-frissítés 2fc9..33a4 hű átírása: érkezés/alrekord-váltás (4036?, az e2 egy kockával később fordul), átlós mozgás (mt 1/5: DS:c46f irány-tábla + 15a8 szög, 1/4 px fixpont [+0x5e],[+0x60]; az e4 a 4. kockától eltér), a lövedék-találat (az e7 az eredetiben a 193. kockán találatot kap, a natívban nem), járkálók fal/perem-tesztjei (38af, 399b), ládák (3b16, 3d8b).

## 75. ÁTVÁLTOZTATÓ SUGARAK ✔ (a felhasználó jelezte a 2. pályán; 24 pályán van)
- Adat: DS:0xb817 (fájl 25218), 20 téglalap x 8 bájt (x0,y0,x1,y1; -1 = nincs). Sorszám szerint: 0-4 -> 2-es (piros), 5-9 -> 3-as (zöld), 10-14 -> 1-es (sárga), 15-19 -> 4-es (kék) típus. (A 25378-tól kezdődő tábla már a következő, b8b7-es.)
- Áthaladás (1000:6ad8 / 6bf5, a 65f8 zónakezelésben): ha [187d] == -1, az első olyan téglalap, amelyet a játékos doboza ([5591],[5593] .. +15) átfed -> [187d] = sorszám; különben (nincs átfedés) a doboz sarka [183f],[1841]-be (a belépés előtti hely). Bent: ha a doboz kilépett jobbra (x0 > r.x1) és a belépési x+15 < r.x0 (balról jött), vagy balra / lefelé / felfelé a megfelelő ellenoldalról -> az adott típus elérhetősége ([b807]/[b805]/[b809]/[b803]) = 1 - érték, hang 9, HUD (29d0); ha ugyanott jön ki, ahol belépett: semmi. Mindkét esetben [187d] = -1.
- Szikrák (0b52 pályabetöltéskor, 0cce kockánként, csak ha a téglalap a képernyőn látszik): sugaranként 30 db (1ffa:0258, 6 bájt: x, y, dx, dy); kezdőhely = sarok + DS:d03f tábla (x,y) a méretre tekerve (x += x0 - x1, amíg > x1), irány a (30-k) & 3 szerint: 0 (+1,+1), 1 (-1,+1), 2 (+1,-1), 3 (-1,-1); lépésenként x += dx, ha > x1 / < x0: dx = -dx és a szélre; ugyanígy y. Rajz: d422 egy képpont a pályaképre, színe a típus palettaindexe (1..4, [26e6]).
- Natív: Level::beams, Game::beamStep / initSparks / sparkStep (a szikrák a képernyőn lévő sugaraknál léptetve), main.cpp rajz (az entitások alá), EvBeam -> hang 9. Teszt: 2. pálya, FURY_REPLAY (jobbra + ugrás) FURY_REPLAY_START=3088,1808 -> a HUD-on megjelenik a zöld típus.

## 76. ENTITÁSRENDSZER SZÓ SZERINT (1000:2fc9 és alrutinjai) ✔ - src\entities.hpp, a nyers 0x698 bájtos rekordokon
- A natív port az eredeti DS-címekkel dolgozik (EntCore::m = DS:7613..b803, W(si + 0x48) stb.); a Game ebből származik és adja a globálisokat (virtuális F = f78e, inWater = 490f, PX/PY = [2070]/[2072], kampó, billentyűk, kamera, teleportok, víz-téglalapok). A régi EntityDef-alapú közelítés megszűnt (az inaktívan induló entitásokat - 41 pályán - eddig ki is hagyta).
- Rekord- és alrekord-mezők: lásd az entities.hpp fejlécét. Állapotok: 0 inaktív, 1 aktív, 2 eltűnik (a következő kocka d93f-je 0-ra teszi), 4 teleportál, 0xa találat-villanás (egy kocka: a d6d7 a maszkot rajzolja fehéren és visszaállítja 1-re).
- Főciklus-sorrend (0627..071f): 198c/178e törlés -> d93f (régi hely = mostani, [36]=[34]) -> 2fc9 frissítés -> 5361 entitás-teleport -> 1974 törmelék -> 1506 ellenséges lövedékek -> d546 rajz: 0-s típus -> 550d játékos-fizika -> 09a5 robbanás -> 643f összenyomás -> d5a9 rajz: 1-es típus (ártalmatlan, majd veszélyes) -> 2481 lövések -> 45c8 láng -> 65f8 zónák (66d8 lövedék, 6740 érintés) -> 185e/1a4c/d67a rajz: lövedék, törmelék, 2-es típus.
- f78e a VGA-lapot olvassa: a terep-képpont + az ADDIG kirajzolt entitások képpontjai (maszkolt rajznál a maszk szerint, [+4]==0-nál a teljes, bájtra kerekített téglalap). Ezért a fizika a 0-s típusú entitásokat (platformok, ládák) látja, a lövések és az érintés-teszt az 1-es típusúakat is, a 2fc9 / 1506 egyiket sem. Az üres csempéken (pl. érme) a képpont nem számít. Natív: Game::entLayer + entPixel.
- 2fc9: inaktív entitás aktiválása: játékos-doboz a +0x10 téglalapban / a +0x18 téglalapon kívül / egy másik entitás helyzete (+0x20..0x32; az eredeti itt az alrekord +0..+6 mezőit használja doboznak - hibásan, de így van). Aktívon: vízszint ([522b] += / -= alrekord +0x38..0x3b), szél-kapcsoló (+0xb: bit6 = tilt, különben enged), 37e7 animáció (periódus 6 - sebesség), 3e6a mozgás, gravitációs alrekordnál (+0xa) 3b16 tolás / 3d8b kötélhúzás / 38af alátámasztás / 399b esés (víz: 0,5 fékezés + csobbanás, földetérés 0,8 visszapattanás, hang 11) / 3555 teleport, 143c lövés, 4036 érkezés, 361e cél-feltételek, 33a5 kiesés.
- 3e6a: sebesség < 3: [50] visszaszámláló (5-ről, 2+seb. alatt lép 1-et); különben lépés = seb.-2. Típus 0: tengelyenként (x előbb), a lépés csökken, amíg 1; 1 és 5 (x3): a DS:c46f 24-irányú tábla (15a8 szektorok: dx > dy*4, *3, *2, /2, /3, /4) negyed-pixelben ([5e],[60], x = [5e]>>2); 2/3/4: a játékos követése 1 px-enként + 33bf kitolás a terepből.
- 4036 érkezés: tűrés max(seb.-3, 0), az 5-ösnél (tűrés+1)*3; a cél = [66] (kényszerített) vagy alrekord +4; ráigazít, alrekord = cél, [58]=0, [50]=[52]=5 (a [53] időzítő is 0), [66]=-1; az új alrekord +0x36 -> 2-es állapot (a kocka többi része kimarad); +0xc -> egy inaktív entitás aktiválása.
- 361e (ha [66] == -1): játékos be (+0x10 -> cél +0xe) / ki (+0x1a -> +0x18), másik entitás be (+0x24 -> +0x22) / sehol (+0x2e -> +0x2c), időzítő (minden 3. kockában [53]++, = +0x9a -> cél +0x9b), víz-felszín az alrekord +0x40 téglalapjában -> cél +9.
- Lövés (2481): x += vx; az első 1-es állapotú, nem 0 életű entitás, ha x in [e.x-16, e.x+(x1-x0)-8], y in [e.y-7, e.y+(y1-y0)] (a képkocka-téglalap az alrekord 0. képkockája) -> [+4] esetén 0xa, hang 21, élet (bájt) -= sebzés, <= 0 -> 2-es állapot + szétrobbanás (09a5: 10 kockán át egy-egy törmelék-felhő a DS:d3cf tábla szerint, méret = +0xa); különben a képernyő-sávon kívül, terep (x+4,y+3), víz (x+4,y+3) -> eltűnik; terep (x+8,y+4), (x+12,y+3) -> törmelék (191d, hang 20).
- Ellenséges lövés (143c): időzítő (6-[68])*16-12 kocka, a lövéspont a sprite-téglalaphoz képest (alrekord +0x3c), fajta [6a]: 2 jobbra, 3 balra, egyébként a játékosra célzott irány (4: dupla, 5: tripla sebesség). 1506: mozgás negyed-pixelben, falnál törmelék, a képernyőn kívül eltűnik. 66d8: a játékos 18x18-as környezetében -> halál. Kép: SPR99 (256,0) 8x4, maszk 4 sorral lejjebb; törmelék SPR99 (kocka*16, 0) 16x16, maszk +16 sor.
- 6740 érintés: 1..3 állapot, veszély-bit a típushoz (1->2, 2->8, 3->4, 4->1), [34] != 0 (kirajzolva), doboz-átfedés, ÉS a játékos 4 szélső pontjának (L,T+8), (L+15,T+8), (L+8,T+15), (L+8,T) valamelyike szilárd a lapon. 643f összenyomás: a fej fölött / láb alatt / oldalt lévő 0-s típusú entitás a játékos felé mozdult és arra 81ff szerint nincs hely -> halál.
- Gravitációs tömb teleportja (3555/5361/53ff): egyszerre egy; a forrás- és cél-közép között 31 kocka (súly = kocka/32), z = DS:d34f, a képpontok perspektívával (40000/(z+400)/128). Kötél (7045): a horgony egy elmozdult entitásban -> horgony és játékos vele mozdul.
- Ellenőrzés: tools/democmp.sh 0 -> a demó 1 játékos-pályája a 388. kockáig egyezik (eddig 234); tools/entcmp.py a probe38 (0..240) naplóval: minden entitás minden kockában egyezik (a 193. kocka 0xa villanása is). A 388. kocka eltérése a kampó (3-as típus) közelítő átírása.
- Hiányzik még: a csobbanás cseppjei (44ea, csak a hang van), az üresjárati "tolás" pózok (pushPose), a vízszint-eltolás ([522b]) hatása a víz-téglalapokra (0deb).

## 77. LÁTHATATLAN ENTITÁSOK, BELÉPŐ ANIMÁCIÓ, SPIRÁL (a felhasználó jelezte) ✔
- HIBA (76. pont után): a [34] (látható képkocka) DS-cím 0x8000 fölött van a 2. rekordtól; előjelesen visszaolvasva a rajz és az entitás-réteg ütközése 0 téglalapot kapott -> az 1. rekord utáni entitások (pl. az átjárható / eltűnő titkos falak, növények) nem látszottak. Javítva: UW(si + 0x34).
- Belépő animáció (e354, pályakezdés 3-as állapota): a 65..76. kockában a DS:1fc7 tábla (8,12,16,20,24,28 -> x = érték*8) SPR99 32x32-es képkockája (y=0, maszk y=32), két kockánként, a kezdőhely (vagy ellenőrzőpont, [74af]) bal felső sarkában; 0x46-nál (77. kocka) jelenik meg a szőrmók ([204f+0xc], a 2fc9 UTÁN, ezért playerOn = intro == 0). Gyors belépés ([558c]=1, újra bejárható bónusz-bejárat, 6975): a 0. állapotban azonnal a helyén, a 3-as állapot (animáció) kimarad -> natív intro = 65, entryAnim = false.
- Spirál (titkos bónusz-bejárat, 49e8/4a27): a k. részecske a t. kockában a 0x365a szegmens [4t + 4k] bájtján lévő (dx, dy) párt kapja (si = 2k, di = [1eff] + 2k, a kettő összege); a natív eddig 4t+2k-t használt (nem spirált adott). A tábla most a teljes 8 KB (emu\seg365a.bin).
- A belépő animáció előtt (0..64. kocka) a szőrmók nem látszik (a natív eddig a részecske-ágban kirajzolta); a spirál után (49e8 -> 54ff) az átlépésig sem (Game::hidePlayer).
- Még nincs: a [+6] == 0 (soha nem törölt) entitások "szellemképe" a lapon, ha állapotuk megváltozik.

## 78. KIJÁRAT-EFFEKT (1000:e539, 6-os állapot) ✔
- A kijárat (68a6: [1fb9]=6) után: hang 7; 41x25-ös eltolás-térkép (bájt-oszlop x, 8 soros blokk y; u = x-20, v = y-100): eltolás = (-u - (v>>6)) sor + ((v>>3) - (u>>3)) bájt. 63 kockán át ([21ed] 0x3f -> 0): a lap ablaka (41 bájt x 200 sor, a kamera helyén) feketére törlődik, az előző kocka képének minden bájtja (8 képpont, 4 sík: írási mód 2, bitmaszk 0 = latch-másolás) a térkép szerinti helyre kerül (a térkép-sor 8 soronként vált), a középső oszlop (20. bájt) 7-7 bájtja egy sorral elcsúszik (0x70 felé fel, 0x64 felé le); közben a paletta elsötétül (10970, DAC = szín*[21ed]>>6). Utána: VIE, mentés, következő pálya.
- Natív: main.cpp a levelDone első kockájában (a képernyőképen); teszt: FURY_EXITFX=<kocka> FURY_TP=1208,136 fury.exe <mappa> 1 300 x.ppm.

## 79. TÍPUSVÁLTÁS-ANIMÁCIÓ JAVÍTÁS + TESTSZÍN-ÁTFESTÉS
- 4ace: a szétnyílás (1871=0) a 4b1c ciklust használja, ami KÉTSZER adja hozzá a lökést (d2a3 tábla, (t+k) mod 24) -> a 0..10. lépés dupla, a 11. (átmenet a keringésbe) szimpla; a keringés (1, 2) szimpla; a 2->3 átmenet kockája (11. lépés) és az összeállás (12..22.) dupla, a 22. után kész. A natív eddig csak az összeállást duplázta.
- 6229 / 62fb: a játékos-lap (SPR00) 208x336-os részének 1-es indexű (test-) képpontjai egyszer listába kerülnek (5489 db); az összeállás kockáiban 3000 képpont/kocka kapja az új típus színét (62fb, 4ae9), pályakezdéskor mind (ee98). Natív: main.cpp recolOrd/recolT (2 kockás fokozatos átfestés).
- A sugár (6bf5) csak az elérhetőséget billenti, típust NEM vált: a szőrmók átalakulása mindig a LE gombos váltás.
- A 2. pálya morzsolódó kövei (1..6. entitás): alrekord 0 -> játékos a (x+8..x+24, 79..80) téglalapban -> 1 (5 képkocka, anim. seb. 3, időzítő 4 -> 2) -> 2 (+0x36: eltűnik); alattuk a terep lyukas. Natív teszt: FURY_TP=912,60 -> a 100. kockára eltűnik, a játékos leesik.

## 80. KÖTÉL (3-as típus) - FELMÉRÉS, a rajz kész
- Rajz (d1fe -> d33a / d422): a kötél pontlánc (DS:1412, 10 bájtos rekordok: x, y, szög, ?, hossz; [1410] = a feltekeredési pontok száma); a szakaszok Bresenham-vonalak, a képpontok színe 13 / 14 váltakozva ([26e6] = 0x0d0e, képpontonként és szakaszonként xchg); a pálya alja alatt nem. Törlés: d2a2 (az előző lánc a DS:1606/1608 másolatból, háttér-visszaállítással). Natív: main.cpp (még csak horgony -> játékos, oldalkötélnél y+3).
- Teljes fizika (még NINCS szó szerint natívban): ce6d kilövés (oldalt 9 px-re álló gravitációs entitás -> [208e] oldalkötél; különben ([208c]) a kötél felfelé / átlósan repül), c68e feltekeredés (b9d6: a régi és az új játékos-helyzet és a horgony háromszögében terep-képpontot keres, önmódosító kóddal), c7c1/cca6 letekeredés (a sarok-pont körüli 4x4 terep-képpontok súlypontja és a forgásirány előjele), 6e5a/7045 mozgó entitás viszi a horgonyt, 7092 érintő irányú sebesség, 70f0 helyzet a szögből ([2068], [2090] hossz), 7149 ütközésnél vissza (-0,8 szögsebesség), 6e14 oldalkötél: max 16 px, 7292 platform-ütközés, d12c..d1fd elengedés (szögsebességből lövés). Változók: [2078]/[207a] horgony, [2064] hossz, [2066] szög (1/64 fél fok), [208a] szögsebesség, [208c] 0/1/2/3 (3 = elengedés), [208e] oldalkötél. Sin/cos: DS:c4ff / ca9f (d25e / d27f).
- Mellékesen talált hiányok: b890 úszás (víz: [209a] 1..3, felhajtóerő, 0,8 fékezés, csobbanás), 71ec rugó (alrekord +0x37: vy = -300, FEL-lel -390).
- PÖTTYÖS GOMBÓC (a felhasználó videója, 2. pálya, a második zöld sugár után) = df2d: a játékos kirajzolása után, ha az aktuális típus már nem elérhető ([b805]/[b807]/[b809]/[b803] == 0, pl. a sugár elvette), a SPR99 (272, 96) vagy (296, 96) 16x16-os, csupa 0 színű képe a (…, 112) sakktábla-maszkon át a szőrmókra kerül (a két maszk az óra [b8eb] paritásával váltakozik) -> minden második képpont fekete, vibráló pöttyös korong. Natív: main.cpp; teszt: FURY_UNAVAIL=1.

## 81. KÖTÉL SZÓ SZERINT ✔ (src\rope.inc) + mozgó platform, rugó, úszás
- Kilövés (ce6d, a kocka végén, 0707): TŰZ élre ([2205] retesz), 3-as típus, normál állapot, nincs váltás, [209a] < 2. Talajon először oldalkötél (X+9, majd X-9: álló, gravitációs entitás -> [208e], a játékos pontja y+3), különben a horgony a játékos közepétől felfelé lép, amíg szilárd (f78e); JOBB/BAL: átlósan, 70 sor után mindkét gomb törlődik és újrakezdi függőlegesen; 100 sor / pályaszél / y < 0 -> nincs (hang 15). Találat: [208c] = 1, hang 16 (oldalkötél: 17). Hossz = ceil(sqrt(d²+1)), min. 10; 7092; a szög 0 (BAL +0x1680, JOBB -0x1680).
- Fenntartás (d12c): TŰZ nélkül, vagy ha a horgony nem szilárd (oldalkötélnél |y - horgony y| > 4) -> elengedés: inga: v = w*r/0xe8, vx = cos*v/640, vy = -sin*v/640 (DS:c4ff / ca9f táblák: src\sincos_tab.hpp), [208c] = 3; a következő kocka d2a2-je mindent töröl.
- Lengés a fizikában: 77fe (nincs ugrás, w *= 0,95 / 0,98, [2090] = r; FEL: rövidebb (> 10), LE: hosszabb (< 100)), 7092 (a sebesség érintő összetevője -> [2088], v = 0), 79c6 (w += [2088], [2068] = szög + w), 70f0 (helyzet = horgony + r * (sin, cos) / 20), ütközés-feloldás, 7149 (ha az elmozdította: vissza a régi szögre, w = -0,8w), 6e14 (oldalkötél: max 16 px), 7292 (a játékos sarka egy MÁSIK mozgó szilárd entitásban -> elengedés), 6e5a (a lánc pontjai mozgó entitással; vegyes -> elengedés).
- Feltekeredés (c68e, 06e0) a 06a3-as szögváltozás után: b9d6 a horgony / mostani / előző játékos-hely háromszögét raszterezi (két ág a szög szerint: lefelé balról jobbra, vagy felfelé jobbról balra; 8.8 fixpontos élek, a félháromszögenkénti bp-vel), a jelölt képpont színe 0 vagy >= küszöb, a horgonytól > 4 (Manhattan), nem "üres" csempe, és a forgásirány-előjelű keresztszorzat; a kiválasztás önmódosító kóddal: min/max cx (a sorbeli pozíció) vagy min/max bp (a sor) a szög-negyed és a forgásirány szerint. Új pont, ha a hossz > 6; a pontban eltárolva a régi szög, a szögváltozás és a régi hossz; w *= régi/új hossz.
- Letekeredés: cca6 (a forgás ellentétes a feltekeredéskorival, és a szög átlépte a feltekeredési szöget) és c7c1 (a horgony körüli 24 képpontos gyűrű szilárd pontjainak súlypontja és a játékos a horgony-előző pont egyenes két oldalán) -> a régi szög / hossz vissza, w és a szögmaradék a hosszaránnyal.
- Rajz (d1fe): a lánc szakaszai, 13/14 szín képpontonként, szakaszonként még egy csere.
- 73cf mozgó platform: a láb (Y+8) pontja egy mozgó (sebesség != 0) szilárd entitásban -> x és y vele (felfelé vitelnél a kötél elenged); Y+9..13 -> y vele; Y+14..19 -> y fele. [26dd] tiltja a típusváltást. (A natívban eddig csak egy kitalált "vitel" volt.)
- 71ec rugó: a láb alatt (Y+9) entitás, alrekord +0x37 -> vy = -300 (FEL: -390), [558b]: nincs vy-korlát a következő földetérésig.
- b890 úszás: (L+7, T+6) víz-téglalapban -> [209a] 1 (felszín) / 2 / 3; a 77fe nem fut; felhajtóerő -3, BAL/JOBB +-9, FEL -8 (nem a felszínen), 4-es LE +8, 0,8 fékezés; belépéskor csobbanás (hang 10).
- Teleport vége: a 4d9a a következő kockában nulláz -> még egy kocka fizika nélkül (p.cool = 2). Halál vége: vx = vy = 0.
- EREDMÉNY a demókkal (emu\demo_oracle4.txt, mindhárom demó): DATA53 a 883. kockáig (eddig 388), DATA36 a halálig (2763.) kockára egyezik, DATA25 a halálig (556.). A DATA53 883. kockája (emu\probe39.py: a VGA-lap a 550d belépésekor; natívban FURY_PIXDBG=<xf>): a lapon az eredetiben 3 képpont eltér a tiszta pályaképtől - egy 14-es (szilárd) a (349,56)-on és két 4-es -, korábbi rajzolásból (részecske / szikra / kötél) visszamaradt "szemét", amit az ütközés is lát. A 81ff és a 7e00 logikája azonos. Pontos utánzásához a két VGA-lap teljes rajzolási/törlési modellje kellene - nincs megvalósítva.

## 82. KIMÁSZÁS A VÍZBŐL + ÁSÓ PÓZ (a felhasználó jelezte: a 3. pályán a piros nem jut ki a vízből; a kőtörésnek nincs animációja) ✔
- 582f (az 550d lánc eleje): a felszínen ([209a] == 1), BAL (vx < 0) / JOBB (vx >= 0) nyomva, ha az (X-8..X-12 / X+8..X+12, Y-2) mind szilárd és fölöttük (Y-3) szabad -> [2094] = 0x56 / 0x57. Ilyenkor az 550d a fizika helyett csak az animációt futtatja (5522 -> 55a1 -> 8390): 83ee / 846a, 12 kocka, az első 7-ben a sprite 1-1 px-t mászik átlósan; a végén a játékos = sprite + 7 (y - 3), talajon, [209a] = 0, vx = -/+ 0x20, utána gurulás (0x15 / 0xb). Sprite: 0x56: [2190] 0x3c03 + 3*i; 0x57: 0x3718 + 3*i, az 5.-nél 0x3c00 (i = (kocka-1)/2).
- Úszás közben a 77b1 nem fut, és a felfelé-vizsgálatok (7dd5, 803b) 6 helyett 8 lépésesek.
- Halál (4d4e) vége: a részecskék törlése (4ff3) és a vég-ellenőrzés (4d9a) miatt 2 kockával később lesz [1fb9] = 0x10 (vx = vy = 0) -> a DATA36 és DATA25 demó minden kockája egyezik.
- Ásás (5a36): TŰZ élre ([2205]), hang 14, a póz MINDIG ([2094] 0x53 le / 0x54 jobbra / 0x55 balra), 2 kocka: 84f4/8539/857e - 1. kocka [2190] 0x67c6/0x67cc/0x67d2, a sprite 8 px-re az ásás irányába; 2. kocka +3, 4 px-re; utána 0. A >= 0x4ec0 kódok a lap alsó részéből: x = ((v-0x4ec0) % 0x500 / 3) * 16, y = (v-0x4ec0) / 0x500 * 32 + 472 (a lapon mérve; a pózsorok 600, 632, 664-nél).

## 83. ÚSZÁS-ANIMÁCIÓ (a felhasználó jelezte: a kék szőrmóknak nincs úszó animációja) ✔ - main.cpp
- Az állapotgép (28f0:0 tábla) úszó állapotai: 0x28 (lebeg, [2190] 0x24) -> LE 0x50 / FEL + mélyen ([209a] >= 3) 0x32 / BAL 0x4a / JOBB 0x40. Animált: 0x33 (fel, 0x18, a [2098] += -vy, 0x80-onként képkocka, 4 körben), 0x3c (jobbra, 0x1400, += max(vx, 0x20), 8), 0x46 (balra, 0x1900, -= min(vx, -0x20), 8), 0x51 (le, 0x518, += vy, 4). Átmenetek (3 kockánként egy képkocka, előre a 3./5.-ig vagy vissza -1-ig): 0x3e/0x41 (0x2d00), 0x3f/0x42 (0x2d12), 0x48/0x4b (0x2d09), 0x49/0x4c (0x2d1b), 0x32/0x34 (0x3200), 0x40/0x43 (0x3209), 0x4a/0x4d (0x3212), 0x50/0x52 (0x1418). Minden állapot elején: ha már nincs vízben ([209a] == 0 és kötél vagy nem víz-pont) -> 0x26 esés. Sprite: x = ((v % 0x500) / 3) * 16, y = v / 0x500 * 32, v = alap + 3 * [2096].

## 84. PÁLYAVÁLASZTÓ (natív kiegészítés, a felhasználó kérte) ✔
- A főmenüben az L billentyű (a menü alján "L LEVEL SELECT" felirat) megnyitja a választót: BALRA/JOBBRA +-1, FEL/LE +-5 (tartva ismétel), ENTER/TŰZ/SPACE indít, Backspace vissza. Pályaindex 0..0x50 (a világtérképes fő pályák, DATA01..DATA81); alapértelmezett érték az aktuális hely haladása. Az indítás ugyanaz, mint egy új játéké (világtérkép, bemutató, 5 élet); a mentést nem írja felül. Natív: Front::levelSelect, Front::pickLevel -> main.cpp beginLevel. Teszt: FURY_FRONT=1 FURY_KEYS="…,<t>:L,…" (a script L és b billentyűt is ismer).
- (85) A 4-es típus (kék) buborék-fúvása (45c8) csak vízben működik: [209a] >= 2 (a felszínen nem); a natív eddig bárhol fújt. A buborék kezdőhelye az úszó póz szerint változik (DS:1c97.. táblák) - még nem átírva.

## 86. CSOBBANÁS CSEPPJEI (1000:44ea / 4555) ✔
- Indítás (44ea): ha a becsapódási sebesség [2062] >= 0x40: hang 10, a cseppek száma [199b] = (((vy-0x40)>>4)+1)*4. A 40 helyes tábla (DS:199d, 0x13 bájt/rekord, vége 0x1c95) szabad (+0xc == 0) helyeire: vx/vy = DS:c3cb (előjeles bájtpárok, a hely sorszáma szerint, foglalt helyen is lép), y = [1999]-1, x = [5591] (+15, ha a hátralévő szám páratlan). A számláló foglalt helyen is csökken.
- [1999] = a VÍZ-TÉGLALAP y0-ja (a 490f után si a téglalapra mutat; [si+2]). Hívók: játékos b904 (csak ha az előző kockában nem volt vízben, [18ab]==0; [5591] = a doboz bal széle), entitás 3a18 (x = a sprite közepe - 7). Javítva: a natív korábban az entitás +2 mezőjét adta át.
- Mozgás (4555, a főciklusban 0688, a 4210 után, a 49a4 előtt): x += vx, y += vy, vy++. Vége, ha y+2 >= pályamagasság, szilárd entitás (757b), terep (f78e) vagy víz (490f).
- Rajz (a 1fd7-es általános rajzlista, dd8d): +8 = 0x250 (SPR99 256,14), +0xa = 1 bájt (8 px), +0xb = 2 sor, +0xd = 0x2a0 maszk (2 sorral lejjebb). Sorhossz 40 bájt (a 185e lövedék 0x20/0xc0 párjával bemérve).
- Natív: Game::drops / splash / dropsStep (game.hpp), rajz main.cpp; újraéledéskor törlődnek (db1d). Teszt: FURY_TP=80,300 fury.exe <mappa> 3 99 kep.ppm (a cseppek a 97. kocka után). FURY_WATERDBG=1 kiírja a víz-téglalapokat. A demók változatlanok.

## 87. A KÉK SZŐRMÓK BUBORÉKAI (1000:45c8 / 4772) ✔ - szó szerint
- Indítás (45c8): [26e8]==1 (TŰZ; különben [13f4]=0), [558d]==4, [b803]==1, [209a]>=2 (víz alatt), [1fbf]==0, [1fb9] 4/5. Szabad hely a DS:c445 mutatólistán (20 rekord, 0x19 bájt, +0xc==0), dbde (rajzlistára, állapot 1).
- Hang 0x16, ha [13f4]==0; utána [13f4] = 5 + (([2070]+[2072]+[b8eb]) & 3); mindig [13f4]--.
- Irány: a [2094] (úszópóz) szerinti DS:1c97..1cb7 (dx, dy): 0x28 (0,0); 0x32-34 (0,-17); 0x3c/40/43 (25,0); 0x46/4a/4d (-25,0); 0x50-52 (0,17); 0x48/4b (-15,-15); 0x49/4c (-15,15); 0x3e/41 (15,-15); 0x3f/42 (15,15). Más pózban si a rekordra mutat ([si],[si+2] = a hely régi x,y-ja).
- + véletlen: DS:c41b bájtpárok (40 db, 0x9c zárja), index [1c95] += 2. Kezdőhely ([5591]+7)*2, ([5593]+7)*2 (fél pixel), +0x17 = 0.
- Mozgás (4772): vy--, vx a 0 felé 1-gyel; x = x2>>1, y = y2>>1. Találat: entitás +8 != 0, állapot 1..3, x >= ex-3, y >= ey-3, x <= ex+szél-8, y <= ey+mag -> +4 != 0: állapot 0xa; hang 0x15; +9--; <=0: állapot 2, 2608, pontszám. Különben f78e(x+1, y+1) szilárd -> vége; 490f vízben -> +0x17 = 1, marad; víz nélkül -> vége. Vége: ha +0x17 == 1: [1eaf] += 5; állapot 3.
- Rajz (1fd7 lista): +8 = 0x160 (SPR99 256,8), 8x3, maszk +0xd = 0x1d8 (256,11).
- Natív: Game::flames[20] / flamesStep(in) (game.hpp), pose2094 a main úszópózából; a korábbi közelítés (gombokból számolt irány, vízből kilépés nélkül, rajzolt gyűrű) helyett. A [1eaf] jelentése ismeretlen (bubbleScore). Teszt: FURY_FLAME=1 FURY_TP=80,360 fury.exe <mappa> 3 101 kep.ppm (kiírja a buborékokat).

## 88. VÍZSZINT-VÁLTOZÁS (1000:0deb / 0f28 / 0a28) ✔ - emulátorral ellenőrizve
- 24 pálya használja (FURY_WATERDBG=1 kiírja: "wlv ent ... sub ..."). Az entitás-alrekord +0x38/0x39 (+) és +0x3a/0x3b (-) minden kockában a [522b+2k] keretet tölti (32cf).
- Init (0deb, az ed82 -> ef7c része: pályakezdés, újraéledés, bónuszból vissza): a keretek 0; minden víz-téglalapra a fájlbeli y0 ([523f+2k]) mentése, majd a felszín = az első (sorfolytonos) pont, ahol 11 egymás melletti lap-képpont [b8e9] színű; y0 = annak sora (ha nincs: y1+1). 0db8 (bónusz-mentés előtt): y0 = fájlbeli.
- Kockánként (0667 -> 0f28, k = 0..9, a -1-es téglalap kimarad): keret > 0 -> apadás: ha y0 > y1, keret = 0; különben a y0 sor x0..x1-1 [b8e9] színű lap-képpontjainak száma; ha <= keret: keret -= szám, 12fe (képernyő: a sor [b8e9] -> [b8ea]), 09ef (sor a b943 listára, 0), y0++. Keret < 0 -> emelkedés: ha y0 <= fájlbeli y0, keret = 0; különben az y0-1 sor [b8ea] színű képpontjai; ha szám <= -keret: keret += szám, 139d (képernyő [b8ea] -> [b8e9]), y0--, 0a04 (lista, 1).
- A lap (ütközés, 1405..140b síkok) a KÖVETKEZŐ kockában frissül (0664 -> 0a28 -> 10fa / 11fc, ugyanazzal a színfeltétellel).
- [b8e9] = fájl 25428 (switchByte), [b8ea] = fájl 25429 (waterAir). A téglalapok sorszáma (0..9) a Level::waterIdx-ben (a -1-esek kimaradnak).
- Natív: Game::waterInit / waterStep / waterApply, ovRam (lap) / ovDisp (képernyő) képpont-felülírások; solid / pixColor a lapot olvassa, a main a képernyőt rajzolja.
- Ellenőrzés: emu\probe40.py (py 3.14, unicorn) -> emu\water_oracle.txt; natívban FURY_WATERLOG=1 (W sorok). A 2. demó (DATA36) mind az 53 változása kockára egyezik (2418..2471), a pálya eleji felszín mindhárom demón. A futás lassú (~1 óra a 2. demó végéig).

## 89. ÜRESJÁRATI ÁLLAPOT (1-es, 1000:8710..9c0e) GÉPI ÁTÍRÁSSAL + pushPose ✔
- native\tools\asm2cpp_idle.py: az emu\seg1000.asm 8710..9c0e (1526 utasítás, 234 címke) -> native\src\idle8710.inc (Game::idle8710). Utasításonként: ax/cx/dx, cmp -> (ca, cb), jcc -> goto, div cx 32/16; a DS-változók Game::IR/IW (2094/2096/2098/2190/18a3/189d/189f/18a1/1899/189b/513d/21ef/21f1 tagok; 2070/2072/2060/2062/209a/558d/b805/26e8 a játékállapotból). call 8318 = semmi (a main rajzol), f78e = F az entLayer=1 mellett (55a1: a d546 után), d25e = szinusztábla.
- A változat ([18a3]) determinisztikus: d25e(pozíció + [189d]) mod 9 (3-as típus: 10); 4-es típusnál [1899] / [189b] (560a: aktív entitás a közelben, bal / jobb; a 2. ág az eredetiben +0x4e-t használ) felülírja; [189f] (ásás után 600) és [18a1] (úszás után 600) - mindkettő kockánként csökken (83aa/83b5).
- 2-es típus fal mellett (8ce2): ha (x-8|x-9|x-10, y) szilárd: 1 px a fal felé, 6 kocka 0x4124, utána 0x4603 (a [2098] 0x65-től 0xc9-re ugrik, és amíg a fal szilárd, ott marad); ha a fal elmozdul: 0x4606..0x4612 tolás, majd vissza. Jobbra 0x5dc0 / 0x5dc3.. ugyanígy.
- pushPose (3b51..3bcc): [2094] == 1 és [2098] >= 0xc8 -> [2190]; a 3b16 tolás 0x4603 / 0x4609 (x-1) és 0x5dc3 / 0x5dc9 (x+1) pózban gomb nélkül is tol, és a játékost nem mozdítja.
- Main: S_SLEEP = [2094] == 1 (9c81: [2098] = [2096] = 0), kockánként g.idle8710(), kilépés ha [2094] != 1; rajz v = [2190] + 3*[2096] (>= 0x4ec0: a második sáv, y = 472 + ...). A régi idle_anim.hpp (rand) kikerült a fordításból.
- Ellenőrzés: az 1-es típus 7. változata (0a27/0a2a/0a2d) és a 2-es típus fal melletti sorozata (6 x 0x4124, majd 0x4603) egyezik a probe25 emulátoros kimérésével; demók változatlanok. Teszt: FURY_IDLE=<típus> FURY_IDLEDBG=1 [FURY_WALK=+-N] fury.exe <mappa> 1 900 x.ppm. Tolható tömb melletti tolás élőben még nincs kipróbálva.

## 90. LAUNCHER, MEGJELENÍTÉS-BEÁLLÍTÁSOK, SZŰRŐK, KONTROLLER (a felhasználó kérte) ✔ - src\video.hpp
- Settings (fury_settings.ini az exe mellett, kulcs=érték): mode (0 ablak, 1 szegély nélküli teljes képernyő, 2 teljes képernyő a megadott felbontással), width/height, aspect (0 4:3 az eredeti monitor szerint, 1 8:5 négyzetes képpont, 2 egész szorzó, 3 kitöltés), filter (0 legközelebbi, 1 bilineáris, 2 éles bilineáris, 3 pásztázó sorok, 4 CRT = bilineáris + sorok), scanlines (0..100), vsync, launcher, pad_jump, pad_fire, pad_deadzone.
- Video: ablak + SDL renderer + 320x200 stream-textúra; present() számolja a célt (aspect), szűr: bilineáris = SDL lineáris textúra-skála; éles = egész szorzós (ceil, max 8) nearest nagyítás célszövegre, onnan lineáris; sorok = 1 x 800 pixeles alfa-átfedő textúra (soronként 4 minta, a sor alja sötétebb) lineárisan nyújtva. Felbontások: előre megadott 4:3-ak + az SDL kijelzőmódjai (>= 640x480).
- Gyorsbillentyűk (a launcherben, a menüben és a játékban is): F11 / Alt+Enter teljes képernyő váltás, F10 szűrő váltás (mentődik).
- Kontroller (SDL_GameController, hot-plug): D-pad vagy bal kar (holtsáv 40%) = irányok; ugrás = FEL vagy a beállított gomb (alap A), tűz = a beállított gomb (alap X) vagy jobb ravasz; Start = Esc (menü); menükben A / tűz / Start = ENTER, B = Backspace, Y = L (pályaválasztó); bármely gomb = "bármely billentyű" (intro, demó).
- Launcher (Front::launcher, a játék betűivel): indulás előtt, ha nincs pályaszám argumentum (run.bat nélküli paraméter), nem teszt mód és launcher=1. Sorok: start game, display, size, aspect, filter, scanlines, vsync, pad (név), jump, fire, launcher at start, quit. FEL/LE választ, BAL/JOBB állít (azonnal érvényesül, élő előnézet), TŰZ = start / léptet. Esc = kilépés. A beállítások a launcher bezárásakor és az F10/F11-nél mentődnek.
- Teszt: FURY_FRONT=1 FURY_LAUNCHER=1 FURY_KEYS="120:d,128:r" fury.exe <mappa> 1 200 kep.ppm (launcher kép); FURY_VIDEOSHOT=<ppm> a végső, szűrt kimenetet menti (ablak nélkül is). Az alap kép- arány most 4:3 (korábban az ablakot 8:5-tel töltötte ki).

## 91. SZÉLES KÉPARÁNY (16:9 / 21:9) NYÚJTÁS NÉLKÜL ✔
- Settings::aspect 4 = 16:9, 5 = 21:9; a játéktér rajzszélessége 240 * képarány (4:3-as képpontaránnyal): 426 / 560 (Settings::canvasW, main MAXW = 560). A menük, átvezetők 320x200 maradnak (4:3, oldalt fekete).
- A játéklogika a 320-as kamerát látja: camxL (g.camX2: lövedékek határa, sparkStep: a szikrák csak látótérben mozognak) - a demók változatlanok. A rajz kamera = camxL - (w-320)/2, a pálya széleire szorítva; ha a pálya keskenyebb a rajzszélességnél: középre ((lw - w) / 2, negatív is lehet; a csempe-ciklus 0-tól indul).
- HUD: hx = (w - 320) / 2 eltolással középen. Kijárat-effekt (e539): a középső 320 oszlopon fut, oldalt fekete.
- Video::present(px, w): a stream-textúra szélessége követi w-t; a cél-téglalap aránya 4/3 * w / 320 (8:5 = négyzetes képpont esetén 1.6); éles bilineáris: k = ceil(cél / w).
- Teszt: fury_settings.ini aspect=4/5 + FURY_VIDEOSHOT; a PPM-kép szélessége a rajzszélesség.
- JAVÍTÁS (a felhasználó jelezte: széles képen az eltűnő kövek csak közelről látszanak): az aktív entitásokat az eredeti a 320-as látótéren kívül nem rajzolja ([34] = 0, d6d7/d7ef, markDrawn). Széles képen a main a szélső sávokban a saját aktuális képkockájukkal (frameRect) rajzolja őket; a [34], az entitás-réteg (ütközés) és a játéklogika változatlan. Demók változatlanok.

## 92. ÍVES CRT SZŰRŐ (filter = 5, a felhasználó kérte) ✔
- Video::drawMesh: 32x24-es rács (SDL_RenderGeometry, SDL 2.0.18+), a csúcsok hordó-torzítással: pos = c * (1 - K * c_másik^2), K = 0,065 (az élek közepe a téglalapon, a sarkok 6,5%-kal beljebb); a textúra az éles (egész szorzós) nagyítás, lineárisan nyújtva. A pásztázó sorok ugyanazon a rácson, a vignetta (64x48 alfa-textúra, 0,7 * r^1,6) a téglalapon. Állítható: scanlines (0..100); F10 / launcher "crt curved".
- Teszt: fury_settings.ini filter=5 + FURY_VIDEOSHOT.
- Az ív mértéke külön beállítás (Settings::curve 0..100, alap 40; K = 0,16 * curve / 100; fury_settings.ini "curve"): a launcherben új "curve" sor (csak crt curved esetén aktív, 10-es lépések); a sorok közti távolság 13 px (20-tól), hogy 13 sor kiférjen.

## 93. JÁTÉKMAPPA KERESÉSE (a felhasználó kérdezte: elég-e az exe mellé tenni a könyvtárakat) ✔
- Sorrend: 1. a parancssor 1. argumentuma (ha nem üres), 2. fury_settings.ini "gamedir=" sora (ha van benne DAT\DATA01.BIN), 3. az exe mappája (ha van mellette DAT\DATA01.BIN), 4. a régi telepítés (D:/ai/visszaforditasok/Fury of the Furries). A run.bat most üres argumentummal indít (fury.exe "" %1), így az automatika dönt.
- Az exe mellé kell: DAT, DEC, KMD, PIC, SND, SPR mappák (az eredeti telepítésből). A mentés (GAMEDAT.BIN) és a beállítások (fury_settings.ini) az exe mellé kerülnek. FURY_PRINTDIR=1 kiírja a talált mappát (stderr).
- Tesztelve: exe melletti adatok (junction-ök), ini gamedir, tartalék, argumentum.

## 94. AZ EREDETI INTRO (INTRO.EXE + INTRO.DAT) - ELEMZÉS FOLYAMATBAN (a felhasználó kéri: hű natív port, indításkor, a menü előtt)
- A GO.BAT: intro -> lang -> fury.exe. Az INTRO.EXE (51 819 bájt, Borland C++ 1991, MZ, 0 relokáció) önálló program; a LANG.EXE a nyelvválasztó (a port mindig angol: DAT\MESSAGES.ENG).
- INTRO.DAT (1 351 205 bájt) tároló: bejegyzésenként "2 bájt (méret/jelző?) + név\0 + adat". Nevek: INTRO.KMD (a zene, a név után tömörített: jelzőbájtos LZ - a "strings", "hard synth" szövegek résztömörítve látszanak), KALISTO.PAM / KALISTO.IMM (kép), KAL.SND, KALA.SND, ATMO.SND, VAISSEAU.SND, PRECRASH.SND, CRASH.SND, GROGN(2).SND, PAFORT.SND, PAMOYEN.SND, BIP.SND, TINY..TINY6.SND, GRAT(2).SND, TINYBYE.SND, BAD(2,3).SND, BAYON.SND, MOVIELI.LMO / MOVIELI.LMH, MOVIELO.LMO ... A SND-ek nyers AIFF-ek (FORM...AIFFCOMM a név után ~22 bájttal); a KMD / képek / filmek tömörítettek.
- Az INTRO.EXE VESA SVGA módot kér (INT 10h AX=4F00), egeret kezel (INT 33h), Adlib-ot keres ("Adlib Card or FM shi?p not found!"). Az emu\run.py most FURY_EXE=INTRO.EXE környezeti változóval futtatja; emu\probe41.py (E2 osztály: INT 21h 2a/2c/44, Adlib-észlelés 0x388) - a 8 M utasításig még nem nyitotta meg az INTRO.DAT-ot (a VESA-válasz / a 4F00 hívás kezelése hiányzik).
- Következő lépések: (1) a tároló és az LZ-tömörítés megfejtése (az eszköz az INTRO.DAT kibontása nyers fájlokba); (2) a kép- (PAM/IMM) és film- (LMO/LMH) formátum; (3) az emulátor VESA-támogatással, referencia-képkockák + OPL / hang időzítés; (4) natív lejátszó a Frontendben; (5) launcher kapcsoló.
- 1. LÉPÉS KÉSZ (tools\introdat.py, tools\intro_lz.py, kibontva: intro_extract\): INTRO.DAT rekord = név (12 bájtos mező, a 13. NUL felülírhatja a 'v' jelzőt) + jelző (0x76 'v' vagy 0) + u32 kibontott méret + u32 tömörített méret + 1 módbájt (0 = LZSS, 1 = nyers) + adat; a következő rekord közvetlenül az adat után. 52 rekord, pontosan a fájl végéig. LZSS (Okumura): jelzőbájt LSB-first (1 = nyers bájt, 0 = 2 bájtos hivatkozás), gyűrűpuffer 4096, kezdő írási hely 4078, pos = b0 | ((b1 & 0xf0) << 4), hossz = (b1 & 0x0f) + 3; a kezdő puffertartalom nem számít. Minden tömörített bejegyzés pontosan a megadott méretre bomlik (INTRO.KMD 9962: a KMD fejléc 08 05 7f 00 01 02 03 04 ...).
- Formátumok: .PAM = 768 bájt VGA paletta (6 bites); KALISTO.IMM = "LIBN" + u16 szélesség + u16 magasság + 1 bájt (0x20) + w*h nyers képpont (a Kalisto-logó 320x200, ellenőrizve); .LMH = filmfejléc: u16 képkockaszám, u16 szélesség (320), u16 magasság (200 vagy 48), u16 0, majd képkockánként u32 eltolás a .LMO-ba; .LMO = a képkockák (jelzőbájtos RLE / különbség - a képkocka-dekóder még megfejtésre vár). Filmek: MINTRO1..7 (.LMO nyers, .LMH, .PAM) + MOVIELI / MOVIELO (tömörített .LMO). Hangok: KAL, KALA, ATMO, VAISSEAU, PRECRASH, CRASH, GROGN(2), PAFORT, PAMOYEN, BIP, TINY..TINY6, GRAT(2), TINYBYE, BAD..BAD3, BAYON (nyers AIFF).
- Hátra: a .LMO képkocka-dekóder; az INTRO.EXE főprogramja (a filmek / hangok / zene sorrendje és időzítése); VESA / egér / Adlib kezelés az emulátorban (az INTRO.EXE a "LIBSYS.ERR" megnyitása után hosszú számolásba kezd, az INTRO.DAT megnyitásáig még nem jutott: valószínűleg a PSP-környezet / a program neve vagy memóriafoglalás hiányzik).
- 2. LÉPÉS RÉSZBEN (tools\intro_lmo.py): képkocka = u8 típus + u16 méret + adat. 0x10 = LZSS teljes kép (a fenti LZSS, pontosan a megadott hosszt fogyasztja), 0x00 = nyers (MOVIELI / MOVIELO 0. kép), 0x02 = az előző kép változatlan (1 bájt), 0x01 = különbség-kép: op-bájtok: 10nnnnnn = n képpont kihagyása (az egymás utáni kihagyások összeadódnak; a 0xbf = 63), 00nnnnnn = n nyers képpont következik, 01nnnnnn v = n db v színű képpont (n = 0: 64-nek vett). A sparse-különbség a sorokat 320-as lépésközzel követi (a MINTRO7 gyémánt-képén ellenőrizve: sorközi kihagyás = 5*63 + 1 = 316 stb.). Teljesen konzisztens (a kép pontosan a bájtok végéig, a végén csak kihagyás): MINTRO1, MINTRO2, MINTRO7, MOVIELO; több más képkockánál (MINTRO3/5/6, MOVIELI) a kimenet túlfut - ott van még egy ismeretlen op / feltétel. Az emulátoros futtatás (INTRO.EXE) a pontos szemantikát adja.
- 2. LÉPÉS KÉSZ (az előző, "fill" feltevés HELYETT): az INTRO.EXE LZEXE 0.91-gyel tömörített (fejléc 0x1c: "LZ91"); tools\unlzexe91.py kibontja (emu\intro_unpacked.bin, 116 352 bájt: kód + adat; a DS = 0x156b0 a kibontott képen = 87728; a program elejétől: Borland C++ indítókód, "mov dx,156b"). A kibontásban a jelzőszó AZONNAL újratöltődik a 16. bit kivétele után (a stub szerint), a "01" hivatkozás: távolság = ((ah >> 3) | 0xe0) << 8 | al, hossz = (ah & 7) + 2 (0 esetén a következő bájt: 0 = vége, 1 = folytatás, egyébként +1).
- A különbség-kép dekóder az eredeti rutinból (kibontott kép 0x153a0..0x15489; intro_unpacked.asm; tools\intro_lmo.py apply_delta): op b0, n = b0 & 0x3f, b1 = a következő bájt; ha az előző op "01" volt (jelző): kihagyás n (a jelző törlődik); különben b0 & 0x80: kihagyás n; b0 & 0x40: EGY képpont = n + (b1 & 0xc0) (b1 nem fogy el), jelző = 1 (a következő bájt = kihagyás); különben n nyers képpont. A ciklus a képpontszámláló >= szélesség*magasság-ig. MIND a 9 film MINDEN képkockája hibátlanul fogy el (bájtra pontosan, a végén pos == total), a MINTRO6 jelenete (három szőrmók) ellenőrizve.
- LIBSYS: az INTRO.EXE a Kalisto-féle LIBSYS könyvtárra épül (LS_NbrAnims / Scenes / Blk / Sound / Mod / Music, FL_ANIM, FL_SCENE ...); a "LIBSYS.ERR" a hibanapló. A hangnevek táblája és a filmek sorrendje az adatszegmensben (DS:0x1405 "MINTRO1.." nevek, 89133). Emulátor: az INTRO.EXE a LIBSYS memóriafoglalásánál (No enough memory...) elakad, a 120 M utasításos futás sem nyitotta meg az INTRO.DAT-ot - a főprogram logikáját a kibontott kép statikus olvasásából kell kihámozni.
- 3. LÉPÉS KÉSZ - AZ EREDETI BEVEZETŐ LEJÁTSZÓJA (src\intro.hpp: IntroDat / introUnpack / IntroMovie; Front::originalIntro a frontend.hpp-ban; audio: addSample / playSample / musicMem / musicGain; kmd: loadMem; Settings::intro + launcher "intro" sor; main: indulás előtt, ha nincs pályaszám argumentum és intro=1; teszt: FURY_FRONT=1 FURY_ORIGINTRO=1 fury.exe <mappa> 1 <vsync> kep.ppm, virtuális idő = vsync*1000/70):
  - A forgatókönyv a kibontott INTRO.EXE 0x3528..0x40bc főfüggvényéből (emu\intro_unpacked.asm): c9a:731(n) = n kép/mp (period 1000/n ms), c9a:752 = várakozás a következő képkockáig (ref = most), 72c:11eb = lineáris paletta-áttűnés ms alatt (null = feketébe), c9a:685 = billentyű (0x11b Esc = megszakít), 3388(képkocka, jelenet) = hangesemény-tábla (DS:0x94 hangnevek, DS:0x2c4 (képkocka, hang) párok jelenetenként), 40b:3d3 = hang lejátszása, 476:109 = zene (INTRO.KMD).
  - Menet: (1) Kalisto: KALISTO.IMM (320x200, +9 fejléc) + .PAM, fade-in 500 ms, hang KAL, MOVIELO (36 kocka, 20 kép/mp) majd MOVIELI (21 kocka, 15 kép/mp, a 0-s szín átlátszó, a 4. képkockánál KALA) a képernyő y = 160 sorában (a 48 soros csík; az eredetiben mode-X lapváltás y = 160 / 460), 2 s várakozás + legfeljebb 2 s billentyűre, fade-out 1000 ms; (2) MINTRO1 (0. kép, fade-in 500 ms, az 1..n-1 képkockák HÁROMSZOR, 20 kép/mp), majd MINTRO2 (1..99, hangesemények a 0. jelenetből: 1 -> VAISSEAU, 79 -> ATMO), fade-out 500 ms; (3) MINTRO3 (20 kép/mp, 1. jelenet), MINTRO4 / 5 / 6 (15 kép/mp, 2. / 3. / 4. jelenet), MINTRO7 (3 kép/mp, 5. jelenet), a végén legfeljebb 3 s billentyűre; zárás: 2000 ms fade-out (a zene hangereje vele együtt), a film a képernyő-pufferbe dekódol (a különbség-képek az előző állapotra épülnek). Esc / Start: megszakítja (300 ms fade).
  - Az INTRO.DAT az exe melletti játékmappában kell legyen (A.dir/INTRO.DAT); ha hiányzik, a bevezető kimarad. A launcherben "intro on/off". Ellenőrizve: a Kalisto-logó (betűk, csillogás), a bolygó, a sivatag, a roncs, a szőrmókok jelenetei megjelennek; a teljes bevezető ~55 mp.
- JAVÍTÁSOK (a felhasználó jelezte: fekete ív a bolygó körül; a hang nem az igazi):
  - LZSS gyűrű kezdeti tartalma: az eredeti dekódoló (f50:797) a gyűrű első 0xfee bájtját SZÓKÖZZEL (0x20) tölti fel (rep stosw 0x2020); az addigi 0 miatt a MINTRO1 0. képén 256 képpont fekete lett (a bolygó peremén lévő ív: a hivatkozások a még nem írt gyűrűre mutattak). intro.hpp / intro_lz.py: init 0x20. (A DAT-bejegyzéseknél ez nem számított.)
  - .SND bejegyzés: u32 méret (BE) + u16 mintavételi frekvencia (BE: 11000 / 8363 / 5563 / 4283 Hz) + u16 (0xffff) + minta; a KAL.SND mintája egy AIFF ("FORM"), az összes többi NYERS előjeles 8 bites PCM (az addigi AIFF-olvasó ezeket eldobta, csak a KAL szólt). Audio::addRaw. A zene üteme azonos (a PIT-osztó [63c] = 0x5d39 ≈ 50 Hz, mint a játékban).
  - FURY_DEBUG=1 kiírja a betöltött intro-hangokat (név, minták száma, frekvencia).

## 95. ANDROID-PORT (a felhasználó kérte, 2026-11-28) ✔ (lefordul, eszközön még nem kipróbált)
- Kész APK: `D:\ai\compiled\Fury of the Furries\FuryOfTheFurries.apk` (arm64-v8a, armeabi-v7a, x86_64; debug kulccsal aláírva, közvetlenül telepíthető; ~8,4 MB, a játékfájlokkal együtt).
- Építés (Gradle nélkül, offline, a Tristan port módszerével; NDK r27c, SDL2 2.30.11 forrás: `D:\ai\workdir\tristan\SDL2`):
  `sh native/android/build_native.sh` (libSDL2.so + libmain.so -> android/app/jniLibs), majd `sh native/android/build_apk_manual.sh` (javac, d8, aapt2, zipalign, apksigner).
- Csomag: `org.furyport.fury`, `FuryActivity` (SDLActivity), fekvő tájolás (sensorLandscape), teljes képernyő.
- Játékfájlok: az APK `assets/fury` mappájában (DAT DEC KMD PIC SND SPR + INTRO.DAT, lista: `files.txt`, utolsó sora időbélyeg). Első induláskor (és minden új APK-nál) a belső tárba másolja (`<belső>/game`, jelző: `.files`). Ha az `Android/data/org.furyport.fury/files/DAT/DATA01.BIN` létezik, azt a mappát használja.
- Beállítások (`fury_settings.ini`) és mentés (`GAMEDAT.BIN`): `userDir()` = Androidon a belső tár, asztalon az exe mappája.
- Érintőgombok (`video.hpp` Touch, a Pad-be olvasztva, így a menükben, a launcherben és játékban is működnek): bal lent 8 irányú kereszt (fel = ugrás is), jobb oldalt egymás alatt tűz (piros) és ugrás (kék, menükben választ is), bal fent menü (= Esc). Érintés a demóban / "nyomj gombot" képernyőkön = gomb. Az Android vissza gombja = Esc (SDL_HINT_ANDROID_TRAP_BACK_BUTTON).
- Asztalon az érintőgombok az első érintéskor jelennek meg (érintőképernyős gépen); teszt: `FURY_TOUCH=1` + `FURY_VIDEOSHOT`.
- Nyitott: eszközön nem próbáltam (nincs csatlakoztatott telefon / emulátor-rendszerkép); a launcher "display" és "size" sora Androidon hatástalan.

## 96. KÖTÉL 1024 KÉPPONT FÖLÖTT (a felhasználó jelezte: 2. pálya, zöld szőrmók, x=1023-nál megakad, utána a pálya eleje látszik) ✔
- Ok: a rope.inc a játékos helyzetét `s16()`-tal (előjeles 16 bit) írta. x*32 > 32767 (x >= 1024) esetén negatív lett (pl. -965), a kamera és az ütközés a pálya elejére számolt.
- Az eredetiben a helyzet előjel nélküli szó (2048 képpontig). Javítás: `u16()` a p.xf / p.yf írásokban (rope.inc), és a 0x2070 írás (idle8710) `(uint16_t)`.
- Teszt: `FURY_ROPE=x,y [FURY_ROPE_END=n]` (3-as típus, odatétel a 30. kockán, JOBB+TŰZ). 2. pálya 980,140: a lengés átmegy az 1024-en (x 1037..1087), a kamera követi. Demók változatlanok (DATA53 883-ig, DATA36, DATA25 végig).

## 97. BÓNUSZ-ÁTMENETEK ELSÖTÉTÜLÉSE (a felhasználó kérdezte: van-e effekt a bónuszpálya kijáratánál) ✔
- Az eredetiben a bónusz kijárata (689c/69a2 -> [1fb9]=0xe, e8a6) NEM a kijárat-effekt (e539, csak a 6-os állapot). A 63 kockás várakozás alatt minden kockában 10970: a teljes paletta elsötétül (DAC = szín * [21ed] >> 6), a játékos áll. Ugyanígy a bónuszba lépés (0xa, e79a) és a bónuszban lejárt idő (0xd, e888).
- A natívban eddig csak a várakozás volt meg. Most a main.cpp a pendWait alatt a teljes képet (állapotsorral együtt) 6 bites DAC-pontossággal sötétíti.
- Teszt: FURY_TP=968,200 FURY_TP2=80,8 fury.exe <mappa> 62 <kocka> (62 -> 163 bónusz, f79 belépés, f208 kijárat, f271 vissza a 62-re).

## 98. VERZIÓSZÁM (a felhasználó kérte) ✔
- Az egyetlen hely: `native/src/version.hpp` (`FURY_VERSION "1.0.0"`, `FURY_VERSION_CODE`). Megjelenik a launcher címsorában ("fury of the furries v1.0.0"), az ablak címében (a játék közben is: "Fury v1.0.0 - palya ...") és az Android APK versionName / versionCode értékében (build_apk_manual.sh innen olvassa). Új kiadásnál itt kell átírni, majd build.bat + az android build_native.sh / build_apk_manual.sh.
