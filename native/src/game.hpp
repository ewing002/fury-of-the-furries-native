// Játékszabályok - a visszafejtett eredeti motor viselkedése (NOTES.md 11-29. fejezet)
// A port\game.js prototípus pontos C++ megfelelője.
#pragma once
#include "data.hpp"
#include "entities.hpp"
#include "sincos_tab.hpp"
#include <set>
#include <map>
#include <unordered_map>
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace fury {

struct Input { bool left = false, right = false, jump = false, fire = false, down = false; };

struct Shot { int x, y, vx, damage; };


struct Player {
    int xf = 0, yf = 0, vx = 0, vy = 0;     // fixpont: pixel*32 + 16 (a doboz KÖZEPE)
    bool ground = false;
    int cool = 0;
    int cx() const { return xf >> 5; }
    int cy() const { return yf >> 5; }
};

class Game : public EntCore {
public:
    const Image* decor = nullptr;            // aktuális világ DECOR lapja (4 bites színindexek)
    Level level;
    Player p;
    std::vector<uint8_t> cells;
    std::vector<Shot> shots;
    int coins = 0, lives = 5, frames = 0, timeLeft = 0, timeoutWait = -1;   // timeLeft: [b8eb] (1000:2825), kockánként -1, kijelzés /30 mp     // frames: a pálya óta eltelt képkockák (a mutató kéz eltűnéséhez)
    int camX2 = 0;
    // bónuszpálya ([5225] mélység): pendKind 1 = átlépés a bonusTarget pályára (állapot 0xa), 2 = vissza a szülőre (0xd/0xe); 63 kocka várakozás után bonusAction = pendKind (a main kezeli)
    int nextLevel = 0;   // a kijárat-portál célja (fájlszám)
    int bonusDepth = 0, pendKind = 0, pendWait = -1, bonusTarget = 0, bonusAction = 0;   // kamera x (a lövedék élettartamához)
    bool gameOver = false;   // 6ceb: a halál után nincs több élet ([1ef7] == 0) -> 6d79
    bool levelDone = false, faceRight = true, fireLatch = false;
    bool hasCheckpoint = false; int cpX = 0, cpY = 0;
    int furry = 1;                       // [0x558d]: szőrmók-típus 1..4 (4 = lő); pályánként az elérhetők a raw[25198..]-ben
    bool leftLatch = false, rightLatch = false;
    int charge = 0; bool charging = false;    // 1-es típus: töltött lövés ([0x2205] jelző, [0x1897] sebzés 0..12)
    std::set<int> visited;
    std::string message; int messageTimer = 0;
    // 3-as típus: kampó (1000:ce6d). mode 0 = nincs, 1 = INGA (horgony felül), 2 = KÖTÉL oldalt egy álló szilárd entitásra
    // 4-es típus buborékai (1000:45c8 indítás / 4772 mozgás): 20 hely (a DS:c445 mutatólista, 0x19 bájtos rekordok), x2/y2 fél pixelben,
    // rajz a 1fd7-es listán: SPR99 (256,8) 8x3, maszk 3 sorral lejjebb (+8 = 0x160, +0xd = 0x1d8)
    struct Flame { int x = 0, y = 0, x2 = 0, y2 = 0, vx = 0, vy = 0; bool on = false, inw = false; };
    Flame flames[20]; int flameCnt = 0, flameIdx = 0, bubbleScore = 0;   // [13f4] hangszámláló, [1c95] a c41b-es tábla indexe, [1eaf]
    int pose2094 = 0;   // a játékos animációs póza ([2094]); a main állítja a rajzolás után (úszópózok 0x28..0x52)
    void flamesClear() { for (auto& f : flames) f = Flame(); }
#include "rope.inc"

    // események (a hang / UI kapja meg)
    enum Event { EvPickup, EvDeath, EvShoot, EvHit, EvKill, EvCheckpoint, EvExit, EvTeleport, EvSwitch, EvDig, EvCharge, EvHookHit, EvHookMiss, EvHookGrab, EvFlame, EvTimeTick, EvSink, EvSwitchStart, EvSwitchEnd, EvBeam };
    std::vector<Event> events;

    void start(const Level& L, const Image* decorImg) {
        level = L; decor = decorImg; cells = L.cells; wFileY0.clear(); coins = 0; hasCheckpoint = false; gameOver = false; cine = deathCine = 0; lifeGained = bonusTimeout = false; demoOver = false;
        // 1000:ee36: a jelenlegi típus marad, ha elérhető; különben az első elérhető 1..4
        if (!L.avail[furry]) { for (int t = 1; t <= 4; t++) if (L.avail[t]) { furry = t; break; } }
        beamIn = -1; beamEX = beamEY = 0; initSparks();
        visited.clear(); shots.clear(); flamesClear(); bubbleScore = 0; frames = 0; explode = 0; deathWait = 0; swState = 0; swPhase = -1; timeLeft = L.time; timeoutWait = -1; pendKind = 0; pendWait = -1; bonusAction = 0; levelDone = false; hook = Hook();
        entInit(L.entRaw); entLayer = 0; killBoom = 0;
        respawn();
    }
    // pályakezdés (1000:e1f6 állapotok): 0 (1 kocka), 1 (63 kocka, e317), 2 (1), 3 (15: belépő animáció, a 1fc7 tábla 2 kockánként; 0x46-nál
    // a játékos a helyére kerül = a 77. kocka, 0x64 -> 4-es állapot a 80. kockán). Közben nincs irányítás/fizika, az óra jár (2825).
    static const int INTRO_FRAMES = 78; int intro = 0;   // emulátorral mérve (DATA53): a 78. kockától fut a fizika
    // a játékos-sprite ([204f+0xc]) a 3-as állapot 0x46-os lépésében (77. kocka, a 2fc9 után) kerül a pályára; a gyors belépésnél
    // ([558c] == 1: újra bejárható bónusz-bejárat, 6975) már a 0. állapotban, és nincs belépő animáció (a 2-es állapot a 4-esre ugrik)
    bool entryAnim = true, quickNext = false, hidePlayer = false;   // hidePlayer: a spirál után (titkos bejárat) az átlépésig
    bool playerVisible() const { return intro == 0 || !entryAnim; }
    // belépő animáció (e354, 3-as állapot): a 65..76. kockában a SPR99 32x32-es képkockái (x = DS:1fc7 tábla * 8, két kockánként), a kezdőhelyen
    int entryFrame() const { int i = INTRO_FRAMES - 1 - intro; if (!entryAnim || intro <= 0 || i < 65 || i > 76) return -1; static const int T[6] = {8, 12, 16, 20, 24, 28}; return T[(i - 65) / 2] * 8; }
    int entryX() const { return hasCheckpoint ? cpX : level.startX; }
    int entryY() const { return hasCheckpoint ? cpY : level.startY; }
    void respawn() {
        int sx = hasCheckpoint ? cpX : level.startX, sy = hasCheckpoint ? cpY : level.startY;
        hook = Hook(); p = Player(); p.xf = (sx + 15) << 5; p.yf = (sy + 15) << 5;
        c207c = p2084 = sx + 15; c207e = p2086 = sy + 15; plat26dd = spring558b = false; swim209a = 0;   // 1000:e38f (3-as állapot, 0x46): [2070] = ([74af]+8+7)<<5
        for (auto& d : drops) d = Drop();   // db1d: a 199d-es tábla törlése
        waterInit();                        // ef7c -> 0dd9/0deb
        if (getenv("FURY_WATERDBG")) for (auto& z : level.noSwitch) fprintf(stderr, "water %d %d %d %d\n", z.x0, z.y0, z.x1, z.y1);
        if (getenv("FURY_WATERDBG")) for (int si = BASE; si != END; si += REC) for (int k = 0; k < 10; k++) { int di = si + 0x6c + k * 0x9e; if (B(di + 0x39) || B(di + 0x3b)) fprintf(stderr, "wlv ent %d sub %d: +%d/%d -%d/%d\n", (si - BASE) / REC, k, B(di + 0x38), B(di + 0x39), B(di + 0x3a), B(di + 0x3b)); }
        intro = INTRO_FRAMES; entryAnim = true; hidePlayer = false;   // 5db / 6d6e: újratöltés -> 0..3 állapot (pályakezdés)
    }

    // ---- az entitás-réteg: a VGA-lapon (amit az f78e olvas) a képkocka adott pontján kirajzolt entitások. entLayer 0 = egy sincs
    //      (d93f törlés után, a 2fc9 / 1506 alatt), 1 = a 0-s típus (d546, a játékos-fizika előtt), 2 = + az 1-es típus (d5a9, a lövések előtt).
    //      A képpont színe a sprite-lapról; a maszk nélküli ([+4] == 0) rajz a teljes téglalapot fedi. Szélesség: bájtokra kerekítve.
    int entLayer = 0;
    const Image* sprA = nullptr; const Image* sprB = nullptr;   // SPRnnA / SPRnnB (a main állítja)
    mutable std::map<uint64_t, bool> sheetEmpty;
    const Image* sheetFor(int si, int f) const {   // a main rajzolásával azonos választás: 2-es típus vagy üres B-téglalap -> A lap
        if (!sprB) return sprA;
        if (B(si) == 2 || !sprA) return B(si) == 2 && sprA ? sprA : sprB;
        int x0 = W(f), y0 = W(f + 2), x1 = W(f + 4), y1 = W(f + 6);
        uint64_t key = ((uint64_t)(uint16_t)x0 << 48) | ((uint64_t)(uint16_t)y0 << 32) | ((uint64_t)(uint16_t)x1 << 16) | (uint16_t)y1;
        auto it = sheetEmpty.find(key);
        if (it == sheetEmpty.end()) {
            bool e = true; const Image& im = *sprB;
            for (int yy = y0; yy <= y1 && yy < im.h && e; yy++) for (int xx = x0; xx <= x1 && xx < im.w; xx++) if (xx >= 0 && yy >= 0 && im.at(xx, yy) != 0) { e = false; break; }
            it = sheetEmpty.emplace(key, e).first;
        }
        return it->second ? sprA : sprB;
    }
    int entPixel(int x, int y) const {   // -1: nincs ott kirajzolt entitás; különben a színindex (a legutoljára rajzolt nyer)
        if (!entLayer || !sprB) return -1;
        for (int pass = entLayer >= 2 ? 2 : 0; pass >= 0; pass--)
            for (int k = NENT - 1; k >= 0; k--) {
                int si = rec(k); if (W(si + 0x34) == 0 || !drawSel(si, pass)) continue;
                int f = (int)UW(si + 0x34); int x0 = W(f), y0 = W(f + 2), w = (W(f + 4) - x0) & ~7, h = W(f + 6) - y0 + 1;
                int ex = x - W(si + 0x48), ey = y - W(si + 0x4a);
                if (ex < 0 || ey < 0 || ex >= w || ey >= h) continue;
                const Image* im = sheetFor(si, f); if (!im) continue;
                int sx = x0 + ex, sy = y0 + ey; if (sx < 0 || sy < 0 || sx >= im->w || sy + h >= im->h) continue;
                if (W(si + 4) != 0 && !im->whiteish(im->at(sx, sy + h))) continue;
                return im->at(sx, sy) & 15;
            }
        return -1;
    }
    // ---- ütközés: 1000:f78e -----------------------------------------------
    bool solid(int px, int py) const {
        if (px < 0 || py < 0 || px >= level.w * TILE) return true;
        if (py >= level.h * TILE) return false;
        int i = ((py >> 4) * STRIDE + (px >> 4)) * 2; int a = cells[i], b = cells[i + 1];
        if (b == 3) { if (a <= 4) return false; }
        else if (a == 0) { if (b >= 1 && b <= 6) return false; }
        else if (a == 1) { if (b >= 4 && b <= 6) return false; }
        int c = entPixel(px, py);
        if (c < 0) c = ovRam.empty() ? decor->px[(b * TILE + (py & 15)) * decor->w + a * TILE + (px & 15)] : ramColor(px, py);
        if (c == 0) return true;
        if (c < 8) return false;
        return c >= level.threshold;
    }
    bool groundProbe(int cx, int cy) const { for (int i = -4; i < 4; i++) if (solid(cx + i, cy + 8)) return true; return false; }
    bool groundFlag(int cx, int cy) const { for (int i = -6; i < 6; i++) if (solid(cx + i, cy + 9)) return true; return false; }

    // sin/cos tábla (1000:d25e / d27f): az szög fél fokban, az érték 640*sin / 640*cos
    static int tsin(int a) { return (int)std::lround(640 * std::sin(a * M_PI / 360)); }
    static int tcos(int a) { return (int)std::lround(640 * std::cos(a * M_PI / 360)); }

    // szilárd, ÁLLÓ entitás a ponton (1000:765b: gravitációs alrekord, mostani helyzet; a hívó cf0b: alrekord +6 sebesség == 0)
    bool staticSolidEntity(int x, int y) const {
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc); if (st == 0 || st >= 4) continue;
            if (x < W(si + 0x48) || y < W(si + 0x4a)) continue;
            int di = si + 0x6c + W(si + 0x56) * 0x9e; if (B(di + 0xa) != 1) continue;
            int f = di + 0x46; if (W(f) == -1) continue;
            if (x > W(si + 0x48) + fw8(f) || y > W(si + 0x4a) + fh(f)) continue;
            return W(di + 6) == 0;   // az első találat dönt
        }
        return false;
    }
    // 1000:6768..6792: az entitás veszély-bájtjának az aktuális szőrmók-típushoz tartozó bitje kell az érintéses halálhoz (1->2, 2->8, 3->4, 4->1)
    static int dangerBit(int furry) { static const int b[5] = {0, 2, 8, 4, 1}; return b[furry]; }
    void flash(const char* m) { message = m; messageTimer = 60; }
    // halál: a szőrmók szétrobban (1000:49e8, hang 8); a részecskéket a main játssza le, a végén explodeFinished()
    int explode = 0, deathWait = 0;
    // típusváltás (1875 állapotgép + 4a88 animáció): swState 1 = LE nyomva, 2 = választás, 3 = megerősítve, 4/5 = bal/jobb engedésre vár;
    // swPhase 0 = szétnyílás (12 kocka), 1 = keringés (vár), 2 = keringés a 12. lépésig, 3 = összeállás (11 kocka, dupla lépés); swUse = az e kockában használt lökés-index (0..23)
    int swState = 0, swPhase = -1, swBase = 0, swUse = 0; bool swDouble = false;
    void switchStep(const Input& in) {
        auto cycle = [&](int dir) { for (int i = 0; i < 4; i++) { furry = (furry - 1 + dir + 4) % 4 + 1; if (level.avail[furry]) break; } events.push_back(EvSwitch); };
        switch (swState) {
            case 1: if (!in.down) swState = 2; break;
            case 2: if (in.left) { cycle(-1); swState = 4; } else if (in.right) { cycle(+1); swState = 5; }
                    else if (swPhase == 1 && (in.down || in.jump || in.fire)) { swState = 3; swPhase = 2; } break;
            case 3: if (!in.down) swState = 0; break;
            case 4: if (!in.left) swState = 2; break;
            case 5: if (!in.right) swState = 2; break;
        }
        swUse = swBase; swDouble = (swPhase == 0 && swBase <= 10) || (swPhase == 2 && swBase == 11) || swPhase == 3;   // 4b1c: a szétnyílás 0..10. lépése és az összeállás (a 11. lépéstől) dupla lökés
        swBase++;
        if (swPhase == 0) { if (swBase == 12) swPhase = 1; }
        else if (swPhase == 1) { if (swBase == 24) swBase = 0; }
        else if (swPhase == 2) { if (swBase == 24) swBase = 0; if (swBase == 12) { swPhase = 3; events.push_back(EvSwitchEnd); } }
        else if (swPhase == 3) { if (swBase == 23) { swPhase = -1; explode = 0; if (swState != 3) swState = 0; } }
    }   // explode 3 = teleport (4db9), 4 = süllyedés folyadékba (4c87)
    int tpFromX = 0, tpFromY = 0, tpToX = 0, tpToY = 0, liquidY = 0;   // 1 = halál, 2 = egyszeri bónusz-bejárat (697b: [1fbf]=0xa)
    // mode 0: szétrobbanás (1fbf=1, 4d4e) + 63 kocka; 1: csak 63 kocka (leesés, 0xb: e7d3); 2: azonnal (lejárt idő: a 63 kocka már letelt)
    void die(const char* why, int mode = 0) {
        if (getenv("FURY_DEBUG")) printf("DEATH %s frames=%d pos=%d,%d tl=%d depth=%d\n", why, frames, p.cx(), p.cy(), timeLeft, bonusDepth);
        if (explode || deathWait) return;
        if (mode) { if (lives > 0) lives--; flash(why); if (mode == 1) { deathWait = 0x3f; deathCine = 0; hook = Hook(); } else { cine = CINE_TIME; } return; }   // 0xc -> e858: TIME animáció
        events.push_back(EvDeath); deathCine = CINE_EXP;   // 0x10 -> e7f1: EXP animáció
        if (lives > 0) lives--;
        flash(why); explode = 1; hook = Hook(); shots.clear(); flamesClear(); charging = false;
    }
    // átvezető animációk (89fa:0 / e7 / 142 / 23b): a main játssza le, utána afterDeath()
    enum { CINE_TIME = 1, CINE_VIE = 2, CINE_EXP = 3, CINE_ACID = 4 };
    int cine = 0, deathCine = 0; bool lifeGained = false, bonusTimeout = false;   // lifeGained = [0xc] (5ee2/5f2f), bonusTimeout: 0xd (nem 0xe)
    bool demoMode = false, demoOver = false;   // 6cef: demóban a halál vége = a demó vége
    void afterDeath() { if (demoMode) { demoOver = true; return; } if (lives == 0) gameOver = true; else respawn(); }   // 6ceb
    void explodeFinished() {
        int k = explode; explode = 0;
        if (k == 1) { deathWait = 0x3f + 2; }   // 4ff3 + 4d9a: a szétrobbanás vége 2 kockával később ([1fb9] = 0x10, vx = vy = 0)   // 4d8d: utána [1fb9]=0x10, 63 kocka, majd újrakezdés
        else if (k == 2) { pendWait = 0x3f; hidePlayer = true; }
        else if (k == 3) { p.xf = (tpToX + 7) << 5; p.yf = (tpToY + 7) << 5; p.vx = p.vy = 0; p.cool = 2; }   // 4d9a a következő kockában nulláz: addig nincs fizika   // 4e12: a játékos a célon ([1f05]+7)
        else if (k == 4) { deathWait = 0x3f; p.vx = p.vy = 0; }   // 4cb9: [1fb9]=0x11, 63 kocka, majd újrakezdés   // utána [1fb9]=0xa: 63 kocka, majd átlépés
    }

    // ---- az entitásrendszer (entities.hpp) gazda-szolgáltatásai: az eredeti globálisai a natív állapotból
    Input curIn;                         // a kocka nyers bemenete ([1f91] / [1f93])
    int camY2 = 0;                       // [21a6] (a main állítja a rajzoláskor, a következő kockában érvényes)
    std::vector<int> sfx;                // közvetlen hangok (428f számmal), a main játssza le
    bool flashDraw[NENT] = {};           // d79f: a 0xa állapot ebben a kockában a maszkot rajzolja (fehér villanás)
    bool F(int x, int y) override { return solid(x, y); }
    bool inWater(int x, int y) override { for (auto& z : level.noSwitch) if (x >= z.x0 && x <= z.x1 && y >= z.y0 && y <= z.y1) return true; return false; }
    void entSound(int n) override { sfx.push_back(n); }
    // ---- csobbanás cseppjei (1000:44ea indítás, 4555 mozgás, a 1fd7-es rajzlistán dd8d): 40 hely (DS:199d, 0x13 bájt), 8x2 kép (SPR99 256,14; maszk 2 sorral lejjebb)
    struct Drop { int x = 0, y = 0, vx = 0, vy = 0; bool on = false; };
    Drop drops[40];
    static constexpr int8_t DROP_TAB[80] = {-2,-3,2,-2,-3,-3,2,-3,-3,-4,3,-2,-3,-5,3,-4,-4,-6,4,-4,-3,-5,3,-5,-4,-2,3,-2,-5,-7,5,-5,-7,-5,6,-5,-4,-6,5,-3,-2,-5,6,-9,-4,-9,4,-8,-9,-4,6,-2,-5,-4,4,-8,-3,-4,8,-6,-5,-2,9,-7,-5,-3,8,-7,-5,-8,9,-5,-9,-2,8,-7,-9,-4,9,-5};   // DS:c3cb (vx, vy) párok
    void splash(int vy, int x, int surf, int y) override {
        (void)y; if (vy < 0x40) return;
        sfx.push_back(10);
        int n = (((vy - 0x40) >> 4) + 1) << 2;   // [199b]
        for (int i = 0, si = 0; i < 40; i++, si += 2) {
            Drop& d = drops[i];
            if (!d.on) { d.on = true; d.vx = DROP_TAB[si]; d.vy = DROP_TAB[si + 1]; d.y = surf - 1; d.x = (n & 1) ? x + 15 : x; }
            if (--n == 0) break;
        }
    }
    void dropsStep() {   // 4555: mozgás + gravitáció; vége: a pálya alja, szilárd entitás (757b), terep (f78e) vagy víz (490f)
        for (auto& d : drops) if (d.on) {
            d.x += d.vx; d.y += d.vy; d.vy++;
            if (d.y + 2 >= level.h * TILE || solidEntAt(d.x, d.y) || F(d.x, d.y) || inWater(d.x, d.y)) d.on = false;
        }
    }
    // ---- vízszint (1000:0deb init, 0f28 kockánként, 12fe/139d képernyő-sor, 0a28 -> 10fa/11fc a lap sora a következő kockában)
    //      [b8e9] = víz színe (level.switchByte), [b8ea] = "levegő" színe (level.waterAir); [522b+2k] = waterLv[k] képpont-keret (entitások töltik),
    //      [523f+2k] = a fájlbeli y0 (emelkedés eddig). A lap (ütközés) és a képernyő módosított képpontjai: ovRam / ovDisp.
    std::unordered_map<int, uint8_t> ovRam, ovDisp;
    struct WRow { int x0, x1, y, type; };   // b943 lista: 0 = apadás (10fa), 1 = emelkedés (11fc)
    std::vector<WRow> wPend; std::vector<int> wFileY0;
    static int ovKey(int x, int y) { return y * 8192 + x; }
    int ramColor(int x, int y) const {      // a lap (DS 1405..140b síkok) képpontja: csempe + vízszint-módosítás, entitások nélkül
        if (x < 0 || y < 0 || x >= level.w * TILE || y >= level.h * TILE) return 0;
        if (!ovRam.empty()) { auto it = ovRam.find(ovKey(x, y)); if (it != ovRam.end()) return it->second; }
        int i = ((y >> 4) * STRIDE + (x >> 4)) * 2; int a = cells[i], b = cells[i + 1];
        return decor->px[(b * TILE + (y & 15)) * decor->w + a * TILE + (x & 15)];
    }
    int dispColor(int x, int y) const {     // -1: a csempe képe
        if (ovDisp.empty()) return -1;
        auto it = ovDisp.find(ovKey(x, y)); return it == ovDisp.end() ? -1 : it->second;
    }
    void waterInit() {
        if (wFileY0.size() != level.noSwitch.size()) { wFileY0.clear(); for (auto& r : level.noSwitch) wFileY0.push_back(r.y0); }
        for (size_t i = 0; i < level.noSwitch.size(); i++) level.noSwitch[i].y0 = wFileY0[i];   // 0db8 / újratöltés: a fájlbeli y0
        ovRam.clear(); ovDisp.clear(); wPend.clear(); memset(waterLv, 0, sizeof waterLv);
        int wc = level.switchByte;
        for (auto& r : level.noSwitch) {    // 0deb: a felszín = az első sor, ahol 11 egymás melletti képpont vízszínű
            int x = r.x0, y = r.y0;
            for (;;) {
                if (ramColor(x, y) == wc) {
                    int sx = x; bool ok = true;
                    for (int c = 0; c < 10; c++) { x++; if (ramColor(x, y) != wc) { ok = false; break; } }
                    if (ok) break;
                    x = sx;
                }
                if (x + 1 <= r.x1) x++;
                else { x = r.x0; y++; if (y > r.y1) break; }
            }
            r.y0 = y;
        }
    }
    void waterRow(int x0, int x1, int y, int from, int to, bool ram) {   // 12fe / 139d (ram = false), 10fa / 11fc (ram = true)
        for (int x = x0; x <= x1; x++) {
            if (ramColor(x, y) != from) continue;
            if (ram) ovRam[ovKey(x, y)] = (uint8_t)to;
            ovDisp[ovKey(x, y)] = (uint8_t)to;
        }
    }
    void waterApply() {   // 0a28
        for (auto& w : wPend)
            if (w.type == 0) waterRow(w.x0, w.x1, w.y, level.switchByte, level.waterAir, true);
            else waterRow(w.x0, w.x1, w.y, level.waterAir, level.switchByte, true);
        wPend.clear();
    }
    void waterStep() {   // 0f28
        int wc = level.switchByte, air = level.waterAir;
        for (size_t i = 0; i < level.noSwitch.size(); i++) {
            int k = level.waterIdx[i]; Rect& r = level.noSwitch[i];
            int16_t& lv = waterLv[k];
            if (lv == 0) continue;
            if (lv > 0) {   // apadás: a felső sor vízszínű képpontjai
                if (r.y0 > r.y1) { lv = 0; continue; }
                int cnt = 0; for (int x = r.x0; x < r.x1; x++) if (ramColor(x, r.y0) == wc) cnt++;
                if (cnt > lv) continue;
                lv -= cnt; waterRow(r.x0, r.x1, r.y0, wc, air, false); wPend.push_back({r.x0, r.x1, r.y0, 0}); r.y0++; if (getenv("FURY_WATERDBG")) fprintf(stderr, "wstep f%d k%d le y0=%d cnt=%d lv=%d\n", frames, k, r.y0, cnt, lv);
            } else {        // emelkedés: a felszín fölötti sor "levegő" színű képpontjai, legfeljebb a fájlbeli y0-ig
                if (r.y0 <= wFileY0[i]) { lv = 0; continue; }
                int cnt = 0; for (int x = r.x0; x < r.x1; x++) if (ramColor(x, r.y0 - 1) == air) cnt++;
                if (-cnt < lv) continue;
                lv += cnt; waterRow(r.x0, r.x1, r.y0 - 1, air, wc, false); r.y0--; wPend.push_back({r.x0, r.x1, r.y0, 1}); if (getenv("FURY_WATERDBG")) fprintf(stderr, "wstep f%d k%d fel y0=%d cnt=%d lv=%d\n", frames, k, r.y0, cnt, lv);
            }
        }
    }
    int waterTop(int x, int y) override { for (auto& z : level.noSwitch) if (x >= z.x0 && x <= z.x1 && y >= z.y0 && y <= z.y1) return z.y0; return -1; }
    void windSet(int idx, bool off) override { for (auto& w : level.wind) if (w.idx == idx) { if (off) w.flags |= 0x8000; else w.flags &= 0x7fff; } }
    int& PX() override { return p.xf; }
    int& PY() override { return p.yf; }
    bool playerOn() override { return playerVisible(); }
    bool pGround() override { return p.ground; }
    bool hookRope() override { return hook.mode != 0; }
    bool hookBusy() override { return false; }
    bool keyLeft() override { return curIn.left; }
    bool keyRight() override { return curIn.right; }
    int pushPose() override { return i2094 == 1 && i2098 >= 0xc8 ? i2190 : 0; }   // 3b51..3bcc: a 2-es típus fal mellett "tol" (8ce2)
    // ---- üresjárati (1-es) animációs állapot: 1000:8710 gépi átírása (idle8710.inc, native/tools/asm2cpp_idle.py)
    uint16_t i2094 = 0, i2096 = 0, i2098 = 0, i2190 = 0x191b, i18a3 = 0, i189d = 0, i189f = 0, i18a1 = 0, i1899 = 0, i189b = 0, i513d = 0, i21ef = 0, i21f1 = 0;
    uint16_t IR(int a) const {
        switch (a) {
            case 0x2094: return i2094; case 0x2096: return i2096; case 0x2098: return i2098; case 0x2190: return i2190;
            case 0x18a3: return i18a3; case 0x189d: return i189d; case 0x189f: return i189f; case 0x18a1: return i18a1;
            case 0x1899: return i1899; case 0x189b: return i189b; case 0x513d: return i513d; case 0x21ef: return i21ef; case 0x21f1: return i21f1;
            case 0x2070: return (uint16_t)p.xf; case 0x2072: return (uint16_t)p.yf; case 0x2060: return (uint16_t)p.vx; case 0x2062: return (uint16_t)p.vy;
            case 0x209a: return (uint16_t)swim209a; case 0x558d: return (uint16_t)furry; case 0xb805: return level.avail[3] ? 1 : 0; case 0x26e8: return curIn.fire ? 1 : 0;
        }
        fprintf(stderr, "idle8710: ismeretlen olvasas %04x\n", a); return 0;
    }
    void IW(int a, uint16_t v) {
        switch (a) {
            case 0x2094: i2094 = v; return; case 0x2096: i2096 = v; return; case 0x2098: i2098 = v; return; case 0x2190: i2190 = v; return;
            case 0x18a3: i18a3 = v; return; case 0x189d: i189d = v; return; case 0x189f: i189f = v; return; case 0x18a1: i18a1 = v; return;
            case 0x1899: i1899 = v; return; case 0x189b: i189b = v; return; case 0x513d: i513d = v; return; case 0x21ef: i21ef = v; return; case 0x21f1: i21f1 = v; return;
            case 0x2070: p.xf = (uint16_t)v; return;
        }
        fprintf(stderr, "idle8710: ismeretlen iras %04x\n", a);
    }
    void pose8318() {}                                   // a sprite-cím (a main a [2190]+3*[2096]-ból rajzol)
    uint8_t idleF(int x, int y) { int sv = entLayer; entLayer = 1; bool r = F(x, y); entLayer = sv; return r ? 1 : 0; }   // f78e a 55a1-nél (d546 után)
#include "idle8710.inc"
    // 560a (4-es típus): [189b] / [1899] = egy aktív entitás a játékos közelében (bal / jobb oldali tartomány; az eredeti +0x4e-t használja a 2. ágban)
    void f560a() {
        i189b = 0; i1899 = 0; if (furry != 4) return;
        int bx = c207c - 8, by = c207e - 8;
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc); if (st == 0 || st >= 4) continue;
            if (bx < W(si + 0x48) - 0x39 || by < W(si + 0x4a) - 0x11) continue;
            int di = si + W(si + 0x56) * 0x9e + 0xb2; if (W(di + 0x50) == -1) continue;
            if (bx > (int16_t)(uint16_t)((W(di + 4) - W(di) - 8)) / 2 + W(si + 0x48)) continue;
            if (by > W(si + 0x4a) + W(di + 6) - W(di + 2) + 0x14) continue;
            i189b = 1; return;
        }
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc); if (st == 0 || st >= 4) continue;
            if (bx < W(si + 0x48) - 0x11 || by < W(si + 0x4a) - 0x11) continue;
            int di = si + W(si + 0x56) * 0x9e + 0xb2; if (W(di + 0x50) == -1) continue;
            if (bx > (int16_t)(uint16_t)((W(di + 4) - W(di) - 8)) / 2 + W(si + 0x48) - 0x28) continue;
            if (by > W(si + 0x4e) + W(di + 6) - W(di + 2) + 0x14) continue;
            i1899 = 1; return;
        }
    }
    void stopVX() override { p.vx = 0; }
    int& hookX() override { return hook.ax; }
    int& hookY() override { return hook.ay; }
    int levelRight() override { return level.w * TILE; }
    int levelBottom() override { return level.h * TILE; }
    int camX() override { return camX2; }
    int camY() override { return camY2; }
    int teleCount() override { return (int)level.teleports.size(); }
    void teleAt(int i, int& x, int& y, int& tx, int& ty) override { auto& t = level.teleports[i]; x = t.x; y = t.y; tx = t.tx; ty = t.ty; }
    int waterCount() override { return (int)level.noSwitch.size(); }
    void waterAt(int i, int& x0, int& y0, int& x1, int& y1) override { auto& r = level.noSwitch[i]; x0 = r.x0; y0 = r.y0; x1 = r.x1; y1 = r.y1; }

    // rajzolási menetek: 0 = d546 (0-s típus), 1-2 = d5a9 (1-es típus), 3 = d67a (2-es típus). A [34] a látható képkocka.
    int passDone = -1;
    void markPasses(int upto) {
        for (int pass = passDone + 1; pass <= upto; pass++)
            for (int k = 0; k < NENT; k++) { int si = rec(k); if (!drawSel(si, pass)) continue; int st = W(si + 0xc); bool fl = markDrawn(si, camX2, camY2); flashDraw[k] = fl && st == 0xa; }
        if (upto > passDone) passDone = upto;
        entLayer = passDone >= 2 ? 2 : passDone >= 0 ? 1 : 0;
    }
    // a kilőtt ellenség szétrobbanása (2481 / 4856 -> 09a5): 10 törmelék-felhő 10 kockán át a DS:d3cf tábla szerint
    int boomCycle = 0, killBoom = 0, boomSize = 0, boomX = 0, boomY = 0;   // [5589] [5587] [1831] [5583] [5585]
    void killEnt(int si) {
        SW(si + 0xc, 2); events.push_back(EvKill);
        if (W(si + 0xa) == 0) return;
        int f = si + W(si + 0x56) * 0x9e + 0xb2;
        boomX = (int)((unsigned)(uint16_t)fw8(f) >> 1) + W(si + 0x48); boomY = (int)((unsigned)(uint16_t)fh(f) >> 1) + W(si + 0x4a);
        boomSize = W(si + 0xa); killBoom += 10;
    }
    void boomStep() {
        static const int16_t T[56] = {-2,-2,8,11,15,22,20,-1,-14,2,28,2,-26,-28,31,-13,-24,30,-24,13,17,16,3,-16,-3,17,21,7,-29,19,14,24,13,14,-16,7,-25,-6,-10,13,22,-27,-26,-20,-2,-2,8,11,15,22,20,-1,-14,2,28,2};
        if (boomCycle <= 0) boomCycle = 0x28;
        boomCycle--;
        if (!killBoom) return;
        killBoom--;
        int i = std::min(54, killBoom + boomCycle), sh = std::max(0, 5 - boomSize);
        debris((T[i] >> sh) + boomX, (T[i + 1] >> sh) + boomY, 2);
    }
    // a találat (2481 lövés / 47e8 láng): villanás (ha maszkolt), hang 21, élet - sebzés; <= 0 -> eltűnik + szétrobbanás
    void hitEnt(int si, int dmg) {
        if (W(si + 4) != 0) SW(si + 0xc, 0xa);
        sfx.push_back(0x15); events.push_back(EvHit);
        int hp = (int8_t)(uint8_t)(B(si + 9) - dmg); SB(si + 9, hp);
        if (hp <= 0) killEnt(si);
    }
    // 76c9: az első (1..3 állapotú) entitás, amelynek dobozában a pont van (mostani helyzet); 0 = nincs
    int entAt(int x, int y) {
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc); if (st == 0 || st >= 4) continue;
            if (x < W(si + 0x48) || y < W(si + 0x4a)) continue;
            int f = subOf(si) + 0x46; if (W(f) == -1) continue;
            if (x > W(si + 0x48) + fw8(f) || y > W(si + 0x4a) + fh(f)) continue;
            return si;
        }
        return 0;
    }
    // a kocka eleje az eredeti főciklus sorrendjében: 198c/178e (törlés), d93f, 2fc9, 5361, 1974, 1506
    void entFrameBegin() {
        puffsAfterDraw(); bulletsFrameStart(); entFrameStart();
        passDone = -1; entLayer = 0; for (auto& f : flashDraw) f = false;
        entUpdate(); teleStep(); puffsStep(); bulletsStep();
    }

    // ---- átváltoztató sugarak (1000:6ad8 / 6bf5): a játékos dobozával teljesen áthaladva az adott típus elérhetősége átbillen (hang 9)
    int beamIn = -1, beamEX = 0, beamEY = 0;   // [187d] (a sugár sorszáma), [183f]/[1841] = a belépés előtti doboz-sarok
    static int beamType(int idx) { return idx < 5 ? 2 : idx < 10 ? 3 : idx < 15 ? 1 : 4; }
    void beamStep(int bx0, int by0) {
        auto inside = [&](const Rect& r) { return bx0 <= r.x1 && bx0 + 15 >= r.x0 && by0 <= r.y1 && by0 + 15 >= r.y0; };
        if (beamIn < 0) {
            for (auto& b : level.beams) if (inside(b.r)) { beamIn = b.idx; return; }
            beamEX = bx0; beamEY = by0; return;
        }
        const Level::Beam* bm = nullptr; for (auto& b : level.beams) if (b.idx == beamIn) bm = &b;
        if (!bm) { beamIn = -1; return; }
        const Rect& r = bm->r; bool cross;
        if (bx0 > r.x1) cross = beamEX + 15 < r.x0;          // jobbra ki: balról jött-e
        else if (bx0 + 15 < r.x0) cross = beamEX > r.x1;     // balra ki
        else if (by0 > r.y1) cross = beamEY + 15 < r.y0;     // lefelé ki
        else if (by0 + 15 < r.y0) cross = beamEY > r.y1;     // felfelé ki
        else return;                                         // még bent
        int k = beamIn; beamIn = -1;
        if (cross) { int t = beamType(k); level.avail[t] = !level.avail[t]; events.push_back(EvBeam); }
        beamEX = bx0; beamEY = by0;
    }
    // szikrák (0b52 kezdés, 0cce kockánként, csak ha a sugár a képernyőn van): sugaranként 30 db, DS:d03f kezdőtábla, átlós +-1 lépés, a széleken visszapattan
    struct Spark { int x, y, dx, dy; };
    std::vector<std::vector<Spark>> sparks;
    void initSparks() {
        static const int T[30][2] = {{73,33},{182,178},{110,104},{22,74},{183,162},{80,148},{195,6},{68,27},{46,163},{115,198},{147,150},{138,184},{44,81},{57,98},{134,79},
                                     {92,17},{45,108},{83,160},{42,52},{115,6},{108,80},{44,23},{193,86},{93,162},{134,124},{12,146},{62,112},{79,120},{95,58},{162,100}};
        sparks.assign(level.beams.size(), {});
        for (size_t b = 0; b < level.beams.size(); b++) { const Rect& r = level.beams[b].r;
            for (int k = 0; k < 30; k++) {
                int x = r.x0 + T[k][0]; while (x > r.x1) x += r.x0 - r.x1;
                int y = r.y0 + T[k][1]; while (y > r.y1) y += r.y0 - r.y1;
                int c = (30 - k) & 3; sparks[b].push_back({x, y, (c == 0 || c == 2) ? 1 : -1, c < 2 ? 1 : -1});
            } }
    }
    void sparkStep(int camx, int camy) {
        for (size_t b = 0; b < level.beams.size() && b < sparks.size(); b++) { const Rect& r = level.beams[b].r;
            if (camx > r.x1 || camx + 320 < r.x0 || camy > r.y1 || camy + 200 < r.y0) continue;
            for (auto& s : sparks[b]) {
                s.x += s.dx; if (s.x > r.x1) { s.dx = -s.dx; s.x = r.x1; } else if (s.x < r.x0) { s.dx = -s.dx; s.x = r.x0; }
                s.y += s.dy; if (s.y > r.y1) { s.dy = -s.dy; s.y = r.y1; } else if (s.y < r.y0) { s.dy = -s.dy; s.y = r.y0; }
            } }
    }

    // ---- egy képkocka: 77fe -> 79c6 -> 7e00 / vízszintes -> 5733 -------------
    // 75eb: 1-es típusú, veszélyes, aktív entitás dobozában (mostani helyzet) a terep átjárható
    bool passable75eb(int x, int y) {
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc); if (st == 0 || st >= 4 || B(si + 1) == 0 || B(si) != 1) continue;
            if (x < W(si + 0x48) || y < W(si + 0x4a)) continue;
            int f = subOf(si) + 0x46; if (W(f) == -1) continue;
            if (x <= W(si + 0x48) + fw8(f) && y <= W(si + 0x4a) + fh(f)) return true;
        }
        return false;
    }
    // 81ff: a játékos pontjából (dx, dy) lépésekkel, amíg szabad; a maradék lépésszám (0 = végig szabad)
    int probe81ff(int dx, int dy, int cnt) {
        int X = p.xf >> 5, Y = p.yf >> 5;
        for (;;) {
            bool fr = Y >= level.h * TILE || !solid(X, Y) || passable75eb(X, Y);
            if (!fr) return cnt;
            X += dx; Y += dy;
            if (--cnt < 1) return 0;
        }
    }
    // 643f: a játékos feje fölött / lába alatt / mellett mozgó 0-s típusú entitás, és arra az oldalra nincs hely -> halál (1fbf=1)
    void crushCheck() {
        if (explode || deathWait || pendWait >= 0 || timeoutWait >= 0 || !playerOn()) return;   // 643f: csak [1fb9] == 5
        int X = (int)((unsigned)(uint16_t)p.xf >> 5), Y = (int)((unsigned)(uint16_t)p.yf >> 5);
        struct C { int x, y, axis, sign, dx, dy, n; };
        const C cs[4] = {{X, Y - 7, 1, 1, 0, 1, 8}, {X, Y + 9, 1, -1, 0, -1, 6}, {X + 9, Y, 0, -1, -1, 0, 8}, {X - 9, Y, 0, 1, 1, 0, 8}};
        for (auto& c : cs) {
            int si = entAt(c.x, c.y);
            if (!si || B(si) != 0) continue;
            int d = c.axis ? W(si + 0x4a) - W(si + 0x4e) : W(si + 0x48) - W(si + 0x4c);
            if (c.sign > 0 ? d <= 0 : d >= 0) continue;
            if (probe81ff(c.dx, c.dy, c.n) == 0) continue;
            die("osszenyomva"); return;
        }
    }
    // 2481: a lövések mozgása és találata (doboz: x >= e.x-16, y >= e.y-7, x <= e.x+(x1-x0)-8, y <= e.y+(y1-y0); csak 1-es állapot, nem 0 élet)
    void shotsStep() {
        for (int i = 0; i < (int)shots.size(); i++) {
            Shot& b = shots[i]; b.x += b.vx;
            bool gone = false;
            for (int si = BASE; si != END && !gone; si += REC) {
                if (W(si + 0xc) != 1 || B(si + 8) == 0) continue;
                if (b.x < W(si + 0x48) - 0x10 || b.y < W(si + 0x4a) - 7) continue;
                int f = si + W(si + 0x56) * 0x9e + 0xb2;
                if (b.x > W(si + 0x48) + fw8(f) || b.y > W(si + 0x4a) + fh(f)) continue;
                hitEnt(si, b.damage); gone = true;
            }
            if (!gone) {
                int lo = std::max(0, camX2 - 0x10), hi = std::min(lo + 0x150, level.w * TILE - 0x10);
                if (b.x < lo || b.x > hi) gone = true;
                else if (F(b.x + 4, b.y + 3)) { debris(b.x - 4, b.y - 5, 1); gone = true; }
                else if (inWater(b.x + 4, b.y + 3)) gone = true;
                else if (F(b.x + 8, b.y + 4) || F(b.x + 12, b.y + 3)) { debris(b.x - 4, b.y - 5, 1); gone = true; }
            }
            if (gone) { shots.erase(shots.begin() + i); i--; }
        }
    }
    // 45c8: buborék indítása (4-es típus, elérhető, víz alatt [209a] >= 2, nincs halál, játék állapot 4/5, TŰZ nyomva)
    void flamesStep(const Input& in) {
        if (!in.fire) flameCnt = 0;                                  // 45cf
        else if (furry == 4 && level.avail[4] && swim209a >= 2 && !explode) {
            Flame* f = nullptr; for (auto& q : flames) if (!q.on) { f = &q; break; }
            if (f) {
                f->on = true;                                         // dbde
                if (flameCnt == 0) { events.push_back(EvFlame); flameCnt = 5 + (((p.xf + p.yf + timeLeft)) & 3); }
                flameCnt--;
                static const int8_t RND[40] = {-4,2,4,3,3,-5,0,-1,-4,5,2,0,5,-2,5,5,0,1,2,2,3,2,-1,-2,-4,3,0,-1,-5,3,0,1,3,2,-3,0,-4,0,-5,-2};   // DS:c41b (0x9c zárja)
                int dx = f->x, dy = f->y;                             // nem úszópóz: si a rekordra mutat ([si], [si+2])
                switch (pose2094) {                                   // DS:1c97..1cb7
                    case 0x28: dx = 0; dy = 0; break;
                    case 0x32: case 0x33: case 0x34: dx = 0; dy = -17; break;
                    case 0x3c: case 0x40: case 0x43: dx = 25; dy = 0; break;
                    case 0x46: case 0x4a: case 0x4d: dx = -25; dy = 0; break;
                    case 0x50: case 0x51: case 0x52: dx = 0; dy = 17; break;
                    case 0x48: case 0x4b: dx = -15; dy = -15; break;
                    case 0x49: case 0x4c: dx = -15; dy = 15; break;
                    case 0x3e: case 0x41: dx = 15; dy = -15; break;
                    case 0x3f: case 0x42: dx = 15; dy = 15; break;
                }
                if (flameIdx >= 40) flameIdx = 0;
                int i = flameIdx; flameIdx += 2;
                f->x2 = (c207c - 8 + 7) * 2; f->y2 = (c207e - 8 + 7) * 2;   // ([5591]+7)*2
                f->vx = RND[i] + dx; f->vy = RND[i + 1] + dy; f->inw = false;
            }
        }
        // 4772: mozgás (vy--, vx a 0 felé), találat (47d3), terep (f78e) -> vége; vízben marad, a vízből kiérve vége (+5 [1eaf])
        for (auto& f : flames) if (f.on) {
            f.vy--; if (f.vx > 0) f.vx--; else if (f.vx < 0) f.vx++;
            f.x2 += f.vx; f.x = (int)((unsigned)(uint16_t)f.x2 >> 1);
            f.y2 += f.vy; f.y = (int)((unsigned)(uint16_t)f.y2 >> 1);
            bool hit = false;
            for (int si = BASE; si != END; si += REC) {
                int st = W(si + 0xc); if (B(si + 8) == 0 || st == 0 || st >= 4) continue;
                if (f.x < W(si + 0x48) - 3 || f.y < W(si + 0x4a) - 3) continue;
                int fr = si + W(si + 0x56) * 0x9e + 0xb2;
                if (f.x > W(si + 0x48) + fw8(fr) || f.y > W(si + 0x4a) + fh(fr)) continue;
                hitEnt(si, 1); hit = true; break;
            }
            if (!hit) {
                if (!F(f.x + 1, f.y + 1) && inWater(f.x + 1, f.y + 1)) { f.inw = true; continue; }
            }
            if (f.inw) bubbleScore += 5;
            f.on = false;                                             // állapot 3 -> a rajzlista törli
        }
    }
    // 66d8: ellenséges lövedék a játékos 18x18-as környezetében
    bool bulletHitsPlayer() {
        int L = (int)((unsigned)(uint16_t)p.xf >> 5) - 8, T = (int)((unsigned)(uint16_t)p.yf >> 5) - 8;
        for (auto& b : eb) {
            if (b.kind <= 0) continue;
            int bx = (int)((unsigned)b.x >> 2) + 3, by = (int)((unsigned)b.y >> 2) + 3;
            if (bx < L || bx - 0x12 > L || by < T || by - 0x12 > T) continue;
            b.kind = -1; return true;
        }
        return false;
    }
    // 6740: veszélyes (a típushoz tartozó bit), kirajzolt ([34]) entitás doboza fedi a játékost, és a játékos 4 szélső pontjának
    // valamelyike "szilárd" a lapon (a 0-s és 1-es típusú entitások ekkor már rajta vannak)
    bool enemyTouch() {
        int L = (int)((unsigned)(uint16_t)p.xf >> 5) - 8, T = (int)((unsigned)(uint16_t)p.yf >> 5) - 8;
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc); if (st == 0 || st >= 4) continue;
            if (B(si + 1) == 0 || W(si + 0x34) == 0) continue;
            if (!(B(si + 1) & dangerBit(furry))) continue;
            if (L + 0xf < W(si + 0x48) || T + 0xf < W(si + 0x4a)) continue;
            int f = si + W(si + 0x56) * 0x9e + 0xb2; if (W(f) == -1) continue;
            if (L > W(si + 0x48) + fw8(f) || T > W(si + 0x4a) + fh(f)) continue;
            if (solid(L, T + 8) || solid(L + 0xf, T + 8) || solid(L + 8, T + 0xf) || solid(L + 8, T)) return true;
        }
        return false;
    }
    bool boomDone = false;
    void step(const Input& inRaw) {
        curIn = inRaw;
        ropeFrameStart();                       // 0639 (d2a2)
        entFrameBegin();
        waterApply();                           // 0664 (0a28): az előző kocka sorai a lapra
        waterStep();                            // 0667 (0f28): vízszint-változás
        boomDone = false;
        stepPlayer(inRaw);
        if (!boomDone) boomStep();
        markPasses(3);
    }
    void stepPlayer(const Input& inRaw) {
        if (explode == 5) { if (timeLeft > 1) timeLeft--; switchStep(inRaw); return; }
        if (explode) { if (timeLeft > 1) timeLeft--; return; }
        if (deathWait > 0) { if (timeLeft > 1) timeLeft--; if (deathWait == 0x3f + 1) { p.vx = p.vy = 0; } if (--deathWait == 0) { if (deathCine) { cine = deathCine; deathCine = 0; } else afterDeath(); } return; }   // 2825 a főciklusban fut: az óra halál közben is jár
        if (intro > 0) { intro--; if (timeLeft > 0) timeLeft--; return; }
        if (digPose) { if (digStep == 1) digStep = 2; else digPose = 0; }   // az ásó póz 2. kockája, utána vége ([2094] = 0)
        if (p.cool > 0 && --p.cool > 0) return;
        Input in = (timeoutWait >= 0 || pendWait >= 0) ? Input() : inRaw;
        const int waitX = p.xf, waitY = p.yf;   // várakozás alatt (0xa/0xc/0xd/0xe) nincs fizika: a pozíció marad   // lejárt idő: a játékos nem irányít (állapot 0xc)
        Player& s = p;
        int px = s.cx(), py = s.cy();
        bool wind = false;
        for (auto& w : level.wind) {
            if (w.flags & 0x8000) continue;
            if (px - 8 <= w.r.x1 && px + 7 >= w.r.x0 && py - 8 <= w.r.y1 && py + 7 >= w.r.y0) {
                wind = true; int d = w.flags & 7, k = d >= 4 ? 12 : 6;
                switch (d & 3) { case 0: s.vy += k; break; case 1: s.vx += k; break; case 2: s.vy -= k; break; case 3: s.vx -= k; break; }
            }
        }
        // lövés (1000:2428 / 2481)
        if (in.right) faceRight = true;
        if (in.left) faceRight = false;
        // típusváltás indítása (1000:5f5a/6041): állva, talajon, TŰZ/kampó nélkül, LE gomb, ha van másik elérhető típus, és a láb alatt nincs tiltó felület
        if (swState == 3 && !in.down) swState = 0;
        if (swState == 0 && s.ground && s.vx == 0 && s.vy == 0 && in.down && !in.fire && hook.mode == 0 && !plat26dd && !swim209a) {
            int n = 0; for (int t = 1; t <= 4; t++) n += level.avail[t];
            bool other = n >= 2 || (n == 1 && !level.avail[furry]);
            int fx = px - 8 + 7, fy = py - 8 + 16; bool inZone = false;
            for (auto& z : level.noSwitch) if (fx >= z.x0 && fx <= z.x1 && fy >= z.y0 && fy <= z.y1) inZone = true;
            bool ok = !inZone || (level.switchByte != 0 && level.threshold > level.switchByte);
            if (other && ok) { swState = 1; swPhase = 0; swBase = 0; explode = 5; events.push_back(EvSwitchStart); leftLatch = rightLatch = false; return; }
        }
        leftLatch = in.left; rightLatch = in.right;
        // 1-es típus (1000:59b5): TÖLTÖTT LÖVÉS - a TŰZ nyomva: [1897] 0..12 nő; elengedéskor lövedék (2428), sebzés = töltés.
        // Töltés közben nem mozog és nem ugrik (1000:7846).
        if (furry == 1 && level.avail[1]) {
            if (in.fire) { if (!charging) { charging = true; charge = 0; events.push_back(EvCharge); } else charge = std::min(12, charge + 1); }
            else if (charging) {
                charging = false;
                if (shots.size() < 4) { shots.push_back({px + (faceRight ? 0 : -16), py, faceRight ? 7 : -7, charge}); events.push_back(EvShoot); }
            }
        } else charging = false;
        // 2-es típus (1000:5a36): ÁSÓ - a TŰZ lenyomásakor a szomszéd csempe (bal/jobb: 15 px, különben lefelé) törik: 0/1. sor -> +1 sor, 2. sor -> eltűnik (0. oszlop nem)
        if (furry == 2 && level.avail[2] && in.fire && !fireLatch) {
            int tx = px, ty = py + 15;
            if (in.left) { tx = px - 15; ty = py; } else if (in.right) { tx = px + 15; ty = py; }
            tx = std::max(0, std::min(level.w * TILE - 1, tx)); ty = std::max(0, std::min(level.h * TILE - 1, ty));
            int i = ((ty >> 4) * STRIDE + (tx >> 4)) * 2; int a = cells[i], b = cells[i + 1];
            events.push_back(EvDig);
            digPose = in.left ? 0x55 : in.right ? 0x54 : 0x53; digStep = 1;   // 5a9b/5ac1/5ad5: ásó póz (2 kocka, 84f4/8539/857e)
            if (b < 3 && a != 0) { i189f = 0x258; if (b == 2) { cells[i] = 0; cells[i + 1] = 0; } else cells[i + 1] = b + 1; }   // 5b3b/5b46: [189f] = 600
        }
        fireLatch = in.fire;
        int cx = s.cx(), cy = s.cy();
        markPasses(0);                          // d546: a 0-s típusú entitások a lapon (a fizika látja őket)
        bool climbing = climbPose != 0;         // 5522: kimászás a vízből (0x56 / 0x57): a fizika helyett csak az animáció fut
        if (climbing) climbStep(); else climbStart(in);   // 582f: a felszínen a perem felé -> kimászás
        if (getenv("FURY_PIXDBG") && p.xf == atoi(getenv("FURY_PIXDBG"))) {   // teszt: a lap képpontjai a játékos körül (a fizika előtt)
            int X = (unsigned)(uint16_t)p.xf >> 5, Y = (unsigned)(uint16_t)p.yf >> 5;
            for (int y = Y - 4; y <= Y + 10; y++) { printf("PIX %d ", y); for (int x = X - 4; x < X + 14; x++) printf("%x", pixColor(x, y) & 15); printf("\n"); }
        }
        if (!climbing) {
        platform73cf();                         // 73cf: mozgó platform viszi
        rope6e5a();                             // 6e5a: kötél / horgony mozgó entitáson
        // ---- az eredeti játékos-fizika szó szerint (1000:550d lánc): 5733 -> 77fe -> 79c6 -> 6dc3 -> 7b50 / 7e00 ----
        // koordináták: [2070]/[2072] = xf/yf (1/32 px), a "pont" (X, Y) = (xf>>5, yf>>5); F = f78e (terep-képpont szilárd-e)
        auto F = [&](int x, int y) { return solid(x, y); };
        auto passable = [&](int x, int y) {   // 75eb: 1-es típusú, nem 0 jelzőjű aktív entitás dobozában a terep átjárható
            for (int si = BASE; si != END; si += REC) {
                int st = W(si + 0xc); if (st == 0 || st >= 4 || B(si + 1) == 0 || B(si) != 1) continue;
                if (x < W(si + 0x48) || y < W(si + 0x4a)) continue;
                int f = subOf(si) + 0x46; if (W(f) == -1) continue;
                if (x <= W(si + 0x48) + fw8(f) && y <= W(si + 0x4a) + fh(f)) return true;
            }
            return false;
        };
        auto scanGround = [&](int dy) {   // 5733 (dy = 8) / 5712 (dy = 7): a láb sorában X, majd X+1..X+15; találatnál onnan visszafelé 16 pont
            int X = s.xf >> 5, Y = (s.yf >> 5) + dy;
            if (F(X, Y)) return true;
            int k = 1; for (; k <= 15; k++) if (F(X + k, Y)) break;
            if (k > 15) return false;
            int x = X + k; for (int n = 0; n <= 15; n++) { x--; if (F(x, Y)) return true; }
            return false;
        };
        int ex = 0, ey = 0;
        auto probe = [&](int dx, int dy, int cnt) {   // 81ff: a (X, Y) pontból (dx, dy) lépésekkel, amíg szabad; a maradék lépésszám (0 = végig szabad)
            int X = s.xf >> 5, Y = s.yf >> 5;
            while (true) {
                bool fr = Y >= level.h * TILE || !F(X, Y) || passable(X, Y);
                if (!fr) { ex = X; ey = Y; return cnt; }
                X += dx; Y += dy;
                if (--cnt < 1) { ex = X; ey = Y; return 0; }
            }
        };
        auto setX = [&](int v) { s.xf = (v << 5) + 16; };
        auto setY = [&](int v) { s.yf = (v << 5) + 16; };
        auto r80 = [](int v) { return v * 80 / 100; };
        // 5733: talajjelző [206e] (a 7b50 alatt elmentve, utána visszaállítva)
        s.ground = scanGround(8);
        // 77fe: sebesség (úszás közben - az előző kockai [209a] - nem fut: b890 helyettesíti)
        if (s.ground) spring558b = false;
        if (!swim209a) {
        if (!s.ground) s.vy += 8;
        bool locked = furry == 1 && in.fire;       // 7846: 1-es típus + TŰZ: nincs gyorsítás/ugrás
        if (!locked) {
            if (in.right) s.vx += 9;
            if (in.left) s.vx -= 9;
            if (!hook.c && !hook.e && in.jump && s.ground) { if (s.vy >= 0) s.vy = -s.vy; s.vy -= 0x5a; }   // 7887: kötélen nincs ugrás
        }
        { int bx = s.ground ? 0x5f : 0x62; s.vx = s.vx * bx / 100; s.vy = s.vy * bx / 100; hook.omega = hook.omega * bx / 100; }
        if (s.ground && !wind && s.vy < 0x20 && s.vy > -0x20) s.vy = 0;
        if (!spring558b) s.vy = std::max(-0xb0, std::min(0xd0, s.vy));
        s.vx = std::max(-0xd0, std::min(0xd0, s.vx));
        if (hook.c) {   // 7976: [2090] = hossz; FEL: rövidebb (10 felett), LE: hosszabb (amíg a teljes < 100)
            hook.r2 = hook.r;
            if (in.jump && hook.r > 10) hook.r2--;
            if (in.down && hook.pts[0].len < 0x64) hook.r2++;
        }
        }
        spring71ec(in);                         // 71ec: rugó
        // 77b1: legördülés a peremről - a láb alatt talaj, de jobbra (különben balra) mellette nincs -> vx +-6
        if (!swim209a) { int X = s.xf >> 5, Y = (s.yf >> 5) + 8;   // úszás közben nem fut
          if (F(X, Y)) { if (!F(X + 1, Y)) s.vx += 6; else if (!F(X - 1, Y)) s.vx -= 6; } }
        swimB890(in);                           // b890: úszás
        // 79c6: integrálás; ha vy == 0 és a régi láb alatt talaj volt: lejtő lefelé követése (max 7 px), különben oldalt 1-3 px -> vy = |vx|
        {
            rope7092();                         // 7092: kötélen a sebesség szögsebességgé
            int Xo = s.xf >> 5, Yo = (s.yf >> 5) + 8;
            s.xf += s.vx; s.yf += s.vy;
            hook.omega = s16(hook.omega + hook.om2); hook.th2 = s16(hook.theta + hook.omega);   // 79fd
            if (s.vy == 0 && F(Xo, Yo)) {
                int Xn = s.xf >> 5, Yn = (s.yf >> 5) + 8;
                if (!F(Xn, Yn)) {
                    int k = 1; for (; k <= 7; k++) if (F(Xn, Yn + k)) break;
                    if (k <= 7) s.yf += 0x20 * k;
                    else {
                        bool hit = false; int d0 = s.vx <= 0 ? 1 : -1;
                        for (int d = 1; d <= 3 && !hit; d++) hit = F(Xo + d0 * d, Yo - 1);
                        if (hit) { int a = std::abs(s.vx); s.vy = a; s.yf += a; }
                    }
                }
            }
        }
        rope70f0();                             // 70f0: helyzet a szögből
        // 6dc3: a pálya bal/felső/jobb széle (16 bites előjel nélküli összevetés)
        {
            uint16_t ux = (uint16_t)s.xf, uy = (uint16_t)s.yf, mx = (uint16_t)(((level.w * TILE) << 5) - 0x100);
            if (ux < 0x100) { s.xf = 0x100; if (s.vx <= 0) s.vx = -s.vx; } else s.xf = ux;
            if (uy < 0x100) { s.yf = 0x100; if (s.vy <= 0) s.vy = -s.vy; } else s.yf = uy;
            if ((uint16_t)s.xf > mx) { s.xf = mx; if (s.vx >= 0) s.vx = -s.vx; }
        }
        // 7b50 (vy > 0) / 7e00 (vy <= 0): kitolás a terepből, 0,8-es pattanás, lejtőn csúszás (70%)
        int guard = 0;
        if (s.vy > 0) {
            while (guard++ < 64) {   // 7b5a
                if (scanGround(7)) {
                    setY((s.yf >> 5) - 1); if (s.vy >= 0) s.vy = -s.vy; s.vy = r80(s.vy);
                    while (scanGround(7) && guard++ < 64) setY((s.yf >> 5) - 1);
                    break;
                }
                int n = probe(0, 1, 8); if (n == 0) break;
                setY((s.yf >> 5) - n);
                bool bounce;
                if (!F(ex + 1, ey)) { bounce = F(ex + 2, ey + 1); if (!bounce) { s.vx = s.vx * 7 / 10 + s.vy * 7 / 10; s.vy = 0; continue; } }
                else { bounce = F(ex - 1, ey) || F(ex - 2, ey + 1); if (!bounce) { s.vx = -((-s.vx) * 7 / 10 + s.vy * 7 / 10); s.vy = 0; continue; } }
                if (s.vy >= 0) s.vy = -s.vy;   // 7c7d
                s.vy = r80(s.vy);
            }
            int n;   // 7c9b
            if ((n = probe(-1, 1, 3))) { setX((s.xf >> 5) + n); if (s.vx < 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if ((n = probe(1, 1, 3))) { setX((s.xf >> 5) - n); if (s.vx > 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if ((n = probe(1, 0, 8))) { setX((s.xf >> 5) - n); if (s.vx > 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if ((n = probe(-1, 0, 8))) { setX((s.xf >> 5) + n); if (s.vx < 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if ((n = probe(0, -1, swim209a ? 8 : 6))) setY((s.yf >> 5) + n);   // 7dd5: úszás közben 8
        } else if (s.vy == 0) {
            bool f557f = false, f5581 = false;
            while (guard++ < 64) {   // 7e16
                if (scanGround(7)) {
                    setY((s.yf >> 5) - 1); s.vy = r80(-s.vy);
                    while (scanGround(7) && guard++ < 64) setY((s.yf >> 5) - 1);
                    break;
                }
                int n = probe(0, 1, 8); if (n == 0) break;
                setY((s.yf >> 5) - n);
                if (F(ex - 1, ey - 1) && !passable(ex - 1, ey - 1)) f557f = true;
                if (!F(ex + 1, ey - 1) || passable(ex + 1, ey - 1)) continue;
                f5581 = true; break;
            }
            int n;   // 7eda
            if (!f5581 && (n = probe(1, 0, 8))) { setX((s.xf >> 5) - n); if (s.vx > 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if (!f557f && (n = probe(-1, 0, 8))) { setX((s.xf >> 5) + n); if (s.vx < 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if ((n = probe(-1, -1, 5))) { setX((s.xf >> 5) + n); setY((s.yf >> 5) + n); s.vx = r80(-s.vx); }
            if ((n = probe(1, -1, 5))) { setX((s.xf >> 5) - n); setY((s.yf >> 5) + n); s.vx = r80(-s.vx); }
        } else {
            int n;   // 8029
            while ((n = probe(0, -1, swim209a ? 8 : 6)) && guard++ < 64)   /* 803b */ { setY((s.yf >> 5) + n); if (s.vy <= 0) s.vy = -s.vy; s.vy = r80(s.vy); }
            if ((n = probe(1, 0, 8))) { setX((s.xf >> 5) - n); if (s.vx > 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if ((n = probe(-1, 0, 8))) { setX((s.xf >> 5) + n); if (s.vx < 0) s.vx = -s.vx; s.vx = r80(s.vx); }
            if ((n = probe(-1, -1, 4))) { setY((s.yf >> 5) + n); setX((s.xf >> 5) + n); int a = s.vx; s.vx = r80(-s.vy); s.vy = r80(-a); }
            if ((n = probe(1, -1, 4))) { setY((s.yf >> 5) + n); setX((s.xf >> 5) - n); int a = s.vx; s.vx = r80(s.vy); s.vy = r80(a); }
        }
        rope6e14(); rope7149(); rope7292();     // 6e14 oldalkötél, 7149 kötél-ütközés, 7292 platform
        c207c = (int)((unsigned)(uint16_t)s.xf >> 5); c207e = (int)((unsigned)(uint16_t)s.yf >> 5);   // 82f9
        }
        f560a();                                // 559e
        if (i189f) i189f--; if (i18a1) i18a1--;   // 8390 (83aa/83b5): ásás / úszás utáni időzítők
        dropsStep();                            // 4555 (0688)
        boomStep(); boomDone = true;            // 09a5 (068e)
        crushCheck();                           // 643f: összenyomás egy mozgó 0-s típusú entitással
        markPasses(2);                          // d5a9: az 1-es típusú entitások is a lapon
        shotsStep();                            // 2481
        flamesStep(in);                         // 45c8
        cx = s.cx(); cy = s.cy();
        // gyűjthetők (5eab): (0,1) érme, (0,2) élet, (0,3) bónusz
        {
            int i = ((cy >> 4) * STRIDE + (cx >> 4)) * 2; int a = cells[i], b = cells[i + 1];
            if (a == 0 && (b == 1 || b == 2 || b == 3)) {
                cells[i] = 0; cells[i + 1] = 0; events.push_back(EvPickup);
                if (b == 1) { if (++coins >= 100) { coins = 0; lives = std::min(99, lives + 1); lifeGained = true; } }
                else if (b == 2) { lives = std::min(99, lives + 1); lifeGained = true; }
                else { timeLeft += 900; flash("ido +30"); }   // 5f12: [b8eb] += 0x384
            }
        }
        // entitások mozgása (1000:3e6a): az alrekord[4] a KÖVETKEZŐ útpont indexe, [6] sebesség, [8] mozgástípus
        frames++;
        // 1000:2825: időszámláló; 35 kockánként, az utolsó 10 lépésben figyelmeztető hang (24); 0-nál "lejárt" (állapot 0xc) -> halál, újra teljes idő
        if (timeLeft > 0) { timeLeft--; if (timeLeft % 35 == 0 && timeLeft / 35 <= 9) events.push_back(EvTimeTick); }
        // 0 -> állapot 0xc: 0x3f (63) kocka várakozás, a szőrmók áll (e858: vx=vy=0), utána élet le és újrakezdés (6ceb)
        if (pendWait >= 0) { s.vx = s.vy = 0; s.xf = waitX; s.yf = waitY; if (--pendWait <= 0) { pendWait = -1; bonusAction = pendKind; pendKind = 0; } }
        if (timeLeft == 0 && level.time > 0 && bonusDepth > 0) { if (pendWait < 0 && !bonusAction) { pendKind = 2; pendWait = 0x3f; bonusTimeout = true; flash("lejart az ido"); } }   // 0xd: bónuszban vissza a szülőre
        else if (timeLeft == 0 && level.time > 0) {
            if (timeoutWait < 0) { timeoutWait = 0x3f; flash("lejart az ido"); }
            s.vx = s.vy = 0; s.xf = waitX; s.yf = waitY;
            if (--timeoutWait <= 0) { timeoutWait = -1; timeLeft = level.time; die("lejart az ido", 2); }
        }
        // zónák (65f8)
        beamStep(cx - 8, cy - 8);
        int x0 = cx - 8, y0 = cy - 8, x1 = x0 + 15, y1 = y0 + 15;
        auto hit = [&](const Rect& r) { return x0 <= r.x1 && x1 >= r.x0 && y0 <= r.y1 && y1 >= r.y0; };
        if (pendWait >= 0 || timeoutWait >= 0 || bonusAction) return;   // 65f8: [1fb9] > 5 (0xa/0xc/0xd/0xe várakozás) -> nincs zóna-, ellenség- és lövedék-vizsgálat
        if (cy - 7 >= level.h * TILE) { die("leesett", 1); return; }   // 6623: [1fb9]=0xb, robbanás nélkül
        for (auto& z : level.hazards) if (hit(z)) { die("veszely"); return; }
        if (bulletHitsPlayer()) { die("lovedek"); return; }   // 66d8
        if (enemyTouch()) { die("ellenseg"); return; }          // 6740
        // 6630: a 0x754b téglalapok (fájl 8118, 5 db) = FOLYADÉK: [1fbf]=4, felszín = a téglalap teteje -> süllyedés-animáció, élet -1
        for (auto& z : level.goals) if (hit(z)) { if (lives > 0) lives--; flash("elsullyedt"); liquidY = z.y0; explode = 4; deathCine = CINE_ACID; hook = Hook(); events.push_back(EvSink); return; }
        // 69c3: teleport: [1fbf]=3, cél = (tx-8, ty-8) bal felső sarok; 65 kockás örvény-animáció (4db9), utána a játékos a célon
        for (auto& t : level.teleports) if (x0 <= t.x && x1 >= t.x && y0 <= t.y && y1 >= t.y) { tpFromX = x0; tpFromY = y0; tpToX = t.tx - 8; tpToY = t.ty - 8; s.vx = s.vy = 0; hook = Hook(); explode = 3; events.push_back(EvTeleport); return; }
        for (auto& pt : level.portals) if (x0 <= pt.x && x1 >= pt.x && y0 <= pt.y && y1 >= pt.y) {
            if (pt.target & 0x8000) {
                if (!visited.count(pt.target) && pendWait < 0 && !bonusAction) {
                    hasCheckpoint = true;   // 6923: újraéledési pont a táblából, ha van; különben a 8 px-re igazított pozíció
                    if (pt.rx != -1) { cpX = pt.rx; cpY = pt.ry; } else { cpX = std::max(0, ((x0 + 4) & ~7) - 8); cpY = std::max(0, ((y0 + 4) & ~7) - 8); }
                    // MINDEN bit15-ös portál bónuszpálya-bejárat ([558f] = cél, a [5227] = szülő): jelző != 0 -> azonnal 0xa (újra bejárható);
                    // jelző == 0 -> egyszeri (látogatott), előbb a szétrobbanás-animáció ([1fbf]=0xa, 49e8: hang 8, részecskék), utána 0xa. Natív: várakozás (az animáció még nincs).
                    bonusTarget = pt.target & 0x7fff; pendKind = 1;
                    quickNext = pt.bonus; if (pt.bonus) pendWait = 0x3f; else { visited.insert(pt.target); explode = 2; events.push_back(EvDeath); }
                    flash("bonusz palya");
                }
            } else if (bonusDepth > 0) { if (pendWait < 0 && !bonusAction) { pendKind = 2; pendWait = 0x3f; } }   // 689c -> 0xe: bónusz kijárata = vissza a szülőre
            else if (!levelDone) { levelDone = true; nextLevel = (pt.target & 0x7fff) + 1; events.push_back(EvExit); flash("palya kesz!"); }   // [558f] = cél, fájl = DATA(cél+1); több kijárat -> más-más folytatás (pl. 11 -> 12 vagy 21)
        }
        ropeAfterZones();                       // 06a3..06f5: szögváltozás, feltekeredés, letekeredés
        ropeFire(in);                           // 0707 (ce6d): kilövés / fenntartás / elengedés
    }
};

}  // namespace fury
