// Entitásrendszer - az eredeti 1000:2fc9 (entitás-frissítés) és alrutinjai SZÓ SZERINT, a nyers 0x698 bájtos rekordokon (DS:7613..b803).
// A címzés is az eredeti DS-címekkel történik (W(si + 0x48) stb.), hogy a kód soronként összevethető legyen a seg1000.asm-mel.
// Rekord: +0 típus (0 = háttérbe rajzolt/szilárd, 1 = háttérbe rajzolt/átjárható, 2 = sprite), +1 veszély-bitek, +2 csobbanás-fajta,
//   +4 maszkolt rajz (0 = teli téglalap), +6 törlendő, +8 max. élet, +9 élet, +0xa robbanás-méret, +0xc állapot (0 inaktív, 1 aktív,
//   2 eltűnik, 4 teleportál, 0xa találat-villanás), +0x10..0x32 aktiválási feltételek, +0x34/0x36 kirajzolt képkocka (most/előző),
//   +0x48/0x4a x,y, +0x4c/0x4e előző x,y, +0x50 lassú mozgás időzítője, +0x52/0x53 animáció- és alrekord-időzítő, +0x56 alrekord,
//   +0x58 animációs képkocka, +0x5a/0x5c esés (y*32, vy), +0x5e/0x60 x*4,y*4 (átlós mozgás), +0x66 kényszerített cél, +0x68/0x69/0x6a lövés.
// Alrekord (+0x6c + k*0x9e): +0 x, +2 y, +4 következő, +6 sebesség, +8 mozgástípus, +9 víz-cél, +0xa gravitáció, +0xb szél-kapcsoló,
//   +0xc aktivál, +0xe..0x34 cél-feltételek, +0x36 eltűnik, +0x38..0x3b vízszint, +0x3c/0x3e lövéspont, +0x40..0x44 víz-téglalap,
//   +0x46 10 képkocka-téglalap (x0,y0,x1,y1; x1 kizáró), +0x96 animáció-sebesség, +0x98 ismétlés, +0x9a/0x9b időzített cél, +0x9c víz-y1.
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <algorithm>

namespace fury {

// DS:c46f - 24 irány (0 = jobbra, 6 = fel, 12 = balra, 18 = le) x 3 sebesség, (dx, dy) negyed-pixelben
static const int8_t ENT_DIR[144] = {4,0,4,-1,3,-2,3,-3,2,-3,1,-4,0,-4,-1,-4,-2,-3,-3,-3,-3,-2,-4,-1,-4,0,-4,1,-3,2,-3,3,-2,3,-1,4,0,4,1,4,2,3,3,3,3,2,4,1,
    8,0,4,-2,6,-4,6,-6,4,-6,2,-8,0,-8,-2,-8,-4,-6,-6,-6,-6,-4,-8,-2,-8,0,-8,2,-6,4,-6,6,-4,6,-2,8,0,8,2,8,4,6,6,6,6,4,8,2,
    12,0,12,-3,9,-6,9,-9,6,-9,3,-12,0,-12,-3,-12,-6,-9,-9,-9,-9,-6,-12,-3,-12,0,-12,3,-9,6,-9,9,-6,9,-3,12,0,12,3,12,6,9,9,9,9,6,12,3};
// DS:d34f - entitás-teleport: kockánként (súly 1..32, z mélység)
static const int16_t ENT_TPZ[32] = {-30,-60,-90,-118,-146,-173,-197,-220,-241,-260,-277,-291,-302,-310,-316,-319,-319,-316,-310,-302,-291,-277,-260,-241,-220,-197,-173,-146,-118,-90,-60,-30};

struct EntCore {
    enum { BASE = 0x7613, REC = 0x698, END = 0xb803, NENT = 10 };
    uint8_t m[NENT * REC] = {};
    int16_t waterLv[10] = {};                 // DS:522b - vízszint-eltolások (alrekord +0x38..0x3b)
    int tick5229 = 0;                         // DS:5229 - 0,1,2 körforgás (időzített cél)
    // entitás-teleport (3555 / 5361): [2619] kocka, [260b] entitás, [2611/2613] forrás-közép, [260d/260f] cél-közép, [2607/2609] most, [2615/2617] végső bal-felső
    int tpCnt = 0, tpEnt = 0, tpSX = 0, tpSY = 0, tpDX = 0, tpDY = 0, tpCX = 0, tpCY = 0, tpFX = 0, tpFY = 0;
    // ellenséges lövedékek (DS:51bb, 8 x 12 bájt): x, y negyed-pixelben, ox/oy a rajzhoz, kind (0 szabad, -1 törlendő, 2..5), dir (0..23)
    struct EBullet { int x = 0, y = 0, ox = 0, oy = 0, kind = 0, dir = 0; };
    EBullet eb[8];
    // törmelék-felhő (191d, DS:211e, 8 x 8 bájt): 4 kockás animáció (SPR99 0,0 16x16, maszk 16 sorral lejjebb)
    struct Puff { int x = 0, y = 0, kind = 0, frame = 0; };
    Puff puffs[8];

    virtual ~EntCore() {}
    // ---- a gazda (Game) szolgáltatásai: az eredeti globálisai
    virtual bool F(int x, int y) = 0;                 // f78e: terep-képpont szilárd-e (az aktuális rajzolási fázis entitásaival)
    virtual bool inWater(int x, int y) = 0;           // 490f: víz-téglalapban
    virtual int waterTop(int x, int y) = 0;           // 490f utáni [si+2]: a találat víz-téglalapjának y0-ja (-1: nincs)
    virtual void entSound(int n) = 0;                 // 428f
    virtual void splash(int vy, int x, int surf, int y) = 0;   // 44ea ([2062] = vy, [5591] = x, [1999] = a víz felszíne)
    virtual void windSet(int idx, bool off) = 0;      // DS:b8ed + idx*10, +8 bit15
    virtual int& PX() = 0;                            // [2070]
    virtual int& PY() = 0;                            // [2072]
    virtual bool playerOn() = 0;                      // [204f+0xc] != 0
    virtual bool pGround() = 0;                       // [206e]
    virtual bool hookRope() = 0;                      // [208e]
    virtual bool hookBusy() = 0;                      // [208c]
    virtual bool keyLeft() = 0;                       // [1f91]
    virtual bool keyRight() = 0;                      // [1f93]
    virtual int pushPose() = 0;                       // [2094]==1 && [2098]>=0xc8 ? [2190] : 0
    virtual void stopVX() = 0;                        // [2060] = 0
    virtual int& hookX() = 0;                         // [2078]
    virtual int& hookY() = 0;                         // [207a]
    virtual int levelRight() = 0;                     // [2194]
    virtual int levelBottom() = 0;                    // [2198]
    virtual int camX() = 0;                           // [21a4]
    virtual int camY() = 0;                           // [21a6]
    virtual int teleCount() = 0;                      // DS:74fb (x, y, cél x, cél y)
    virtual void teleAt(int i, int& x, int& y, int& tx, int& ty) = 0;
    virtual int waterCount() = 0;                     // DS:74d3 + b8b7
    virtual void waterAt(int i, int& x0, int& y0, int& x1, int& y1) = 0;

    // ---- memória
    bool inRange(int a) const { return a >= BASE && a + 1 < BASE + NENT * REC; }
    int W(int a) const { if (!inRange(a)) return 0; a -= BASE; return (int16_t)(m[a] | (m[a + 1] << 8)); }
    unsigned UW(int a) const { return (uint16_t)W(a); }
    void SW(int a, int v) { if (!inRange(a)) return; a -= BASE; m[a] = (uint8_t)v; m[a + 1] = (uint8_t)((unsigned)v >> 8); }
    int B(int a) const { return inRange(a) || a == BASE + NENT * REC - 1 ? m[a - BASE] : 0; }
    void SB(int a, int v) { if (a >= BASE && a < BASE + NENT * REC) m[a - BASE] = (uint8_t)v; }
    static int rec(int k) { return BASE + k * REC; }
    static int idxOf(int si) { return (si - BASE) / REC; }
    int subOf(int si) const { return si + 0x6c + W(si + 0x56) * 0x9e; }
    unsigned upx() { return (uint16_t)PX(); }
    unsigned upy() { return (uint16_t)PY(); }
    // a "doboz" az eredeti szerint: x .. x + (x1-x0) - 8, y .. y + (y1-y0), a téglalap az f címen (x0, y0, x1, y1)
    int fw8(int f) const { return W(f + 4) - W(f) - 8; }
    int fh(int f) const { return W(f + 6) - W(f + 2); }

    void entInit(const std::vector<uint8_t>& raw) {
        memset(m, 0, sizeof m); size_t n = std::min(raw.size(), sizeof m); memcpy(m, raw.data(), n);
        memset(waterLv, 0, sizeof waterLv); tick5229 = 0; tpCnt = 0;
        for (auto& b : eb) b = EBullet(); for (auto& p : puffs) p = Puff();
        // 4196: minden rekord az első alrekord helyére
        for (int si = BASE; si != END; si += REC) {
            int di = si + 0x6c;
            SW(si + 0x48, W(di)); SW(si + 0x4c, W(di)); SW(si + 0x4a, W(di + 2)); SW(si + 0x4e, W(di + 2));
            SW(si + 0x5e, W(si + 0x48) << 2); SW(si + 0x60, W(si + 0x4a) << 2);
            SW(si + 0x34, 0); SW(si + 0x36, 0); SB(si + 9, B(si + 8));
            SW(si + 0x50, 5); SW(si + 0x52, 5); SW(si + 0x54, 0); SW(si + 0x56, 0); SW(si + 0x58, 0); SW(si + 0x66, -1); SB(si + 0x69, 0);
            SW(si + 0x5a, W(si + 0x4a) << 5); SW(si + 0x5c, 0);
        }
    }

    // ---- 15a8: irány (0..23) a ([521b], [521d]) = (dx, dy) vektorból
    static int dir15a8(int dx, int dy) {
        auto m16 = [](int v) { return (int)(int16_t)(uint16_t)v; };
        if (dy <= 0) {
            if (dx >= 0) {
                dy = -dy;
                if (dx > m16(dy * 4)) return 0; if (dx > m16(dy * 3)) return 1; if (dx > m16(dy * 2)) return 2;
                if (dx > dy / 2) return 3; if (dx > dy / 3) return 4; if (dx > dy / 4) return 5; return 6;
            }
            dy = -dy; dx = -dx;
            if (dx > m16(dy * 4)) return 12; if (dx > m16(dy * 3)) return 11; if (dx > m16(dy * 2)) return 10;
            if (dx > dy / 2) return 9; if (dx > dy / 3) return 8; if (dx > dy / 4) return 7; return 6;
        }
        if (dx <= 0) {
            dx = -dx;
            if (dx > m16(dy * 4)) return 12; if (dx > m16(dy * 3)) return 13; if (dx > m16(dy * 2)) return 14;
            if (dx > dy / 2) return 15; if (dx > dy / 3) return 16; if (dx > dy / 4) return 17; return 18;
        }
        if (dx > m16(dy * 4)) return 0; if (dx > m16(dy * 3)) return 23; if (dx > m16(dy * 2)) return 22;
        if (dx > dy / 2) return 21; if (dx > dy / 3) return 20; if (dx > dy / 4) return 19; return 18;
    }

    // ---- 3038 (és 30d9, 31a1, 3263): aktiválás az első alrekordon
    void activate(int si) {
        SW(si + 0xc, 1);
        int di = si + 0x6c;
        SW(si + 0x48, W(di)); SW(si + 0x4c, W(di)); SW(si + 0x4a, W(di + 2)); SW(si + 0x4e, W(di + 2));
        SW(si + 0x5e, W(si + 0x48) << 2); SW(si + 0x60, W(si + 0x4a) << 2); SW(si + 0x5a, W(si + 0x60) << 3);
        SB(si + 9, B(si + 8));
        SW(si + 0x50, 5); SW(si + 0x52, 5); SW(si + 0x54, 0); SW(si + 0x56, 0); SW(si + 0x34, 0); SW(si + 0x36, 0);
        SW(si + 0x58, 0); SW(si + 0x5c, 0); SW(si + 0x66, -1);
    }

    // ---- d93f (a képkocka elején): a régi helyzet = a mostani, [36] = [34]; a 2-es állapot -> 0 (eltűnt)
    void entFrameStart() {
        for (int si = BASE; si != END; si += REC) {
            if (W(si + 0xc) == 0 || W(si + 6) == 0) continue;
            SW(si + 0x4c, W(si + 0x48)); SW(si + 0x4e, W(si + 0x4a)); SW(si + 0x36, W(si + 0x34));
            if (W(si + 0xc) == 2) { SW(si + 0xc, 0); SW(si + 0x56, 0); SW(si + 0x34, 0); SW(si + 0x36, 0); }
        }
    }

    // ---- 2fc9: az entitások kockánkénti frissítése
    void entUpdate() {
        if (++tick5229 == 3) tick5229 = 0;
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc);
            if (st != 1 && st < 4) {
                bool act = false;
                if (playerOn()) {
                    if (W(si + 0x10) != -1) {
                        int ax = (int)(upx() >> 5) - 7, ay = (int)(upy() >> 5) - 7;
                        if (ax >= W(si + 0x10) && ax + 0xe <= W(si + 0x14) && ay >= W(si + 0x12) && ay + 0xe <= W(si + 0x16)) act = true;
                    }
                    if (!act && W(si + 0x18) != -1) {
                        int ax = (int)(upx() >> 5) - 7, ay = (int)(upy() >> 5) - 7;
                        if (ax < W(si + 0x18) || ax + 0xe > W(si + 0x1c) || ay < W(si + 0x1a) || ay + 0xe > W(si + 0x1e)) act = true;
                    }
                }
                bool skip = false;
                if (!act && W(si + 0x22) != -1) {   // 3143: egy másik entitás helyzete (az eredeti a +0x6c alrekord-mezőit használja doboznak)
                    int bx = rec(W(si + 0x20));
                    if (W(bx + 0xc) != 0) {
                        int ax = W(bx + 0x48), dx = W(bx + 0x4a); int sb = bx + W(bx + 0x56) * 0x9e + 0x6c;
                        if (ax <= W(si + 0x26) && dx <= W(si + 0x28)) {
                            ax += W(sb + 4) - W(sb) - 8; dx += W(sb + 6) - W(sb + 2);
                            if (ax >= W(si + 0x22) && dx >= W(si + 0x24)) act = true;
                        }
                    }
                }
                if (!act && W(si + 0x2c) != -1) {   // 320b
                    int bx = rec(W(si + 0x2a));
                    if (W(bx + 0xc) == 0) skip = true;
                    else {
                        int ax = W(bx + 0x48), dx = W(bx + 0x4a); int sb = bx + W(bx + 0x56) * 0x9e + 0x6c;
                        if (ax > W(si + 0x30) || dx > W(si + 0x32)) act = true;
                        else {
                            ax += W(sb + 4) - W(sb) - 8; dx += W(sb + 6) - W(sb + 2);
                            if (ax < W(si + 0x2c) || dx <= W(si + 0x2e)) act = true;
                        }
                    }
                }
                (void)skip;
                if (!act) continue;
                activate(si);
            }
            entTick(si);
        }
    }

    // ---- 32cf: egy aktív (vagy >= 4 állapotú) entitás
    void entTick(int si) {
        int di = subOf(si);
        if (B(di + 0x39)) { int k = B(di + 0x38); if (k < 10) waterLv[k] += B(di + 0x39); }
        if (B(di + 0x3b)) { int k = B(di + 0x3a); if (k < 10) waterLv[k] -= B(di + 0x3b); }
        if (W(si + 0xc) > 3) return;
        int al = B(di + 0xb);
        if (al && (al & 0xc0)) windSet(al & 0x3f, (al & 0xc0) == 0x40);
        if (W(di + 0x96) != 0) anim37e7(si, di);
        if (W(di + 6) != 0) move3e6a(si, di);
        if (B(di + 0xa) != 0) {
            if (W(si + 0x5c) == 0) {
                if (push3b16(si, di)) return;
                if (hookPull3d8b(si, di)) return;
            }
            grav38af(si, di); fall399b(si, di); tele3555(si, di);
        }
        if (B(si + 0x68) && W(di + 0x3c) != -1) shoot143c(si);
        if (arrive4036(si, di)) return;
        trig361e(si, di);
        // 33a5: a pálya alja alatt -> eltűnik
        { int f = di + 0x46; if (W(si + 0x4a) + fh(f) >= levelBottom()) SW(si + 0xc, 2); }
    }

    // ---- 37e7: animáció
    void anim37e7(int si, int di) {
        int bx = di + 0x46;
        SB(si + 0x52, B(si + 0x52) - 1);
        if (W(bx + 0x50) - 1 != B(si + 0x52)) return;
        SB(si + 0x52, 5);
        int mt = B(di + 8);
        if (mt == 2 || mt == 3 || mt == 4) {
            int ax = (int)(upx() >> 5) - 0x10;
            if (W(si + 0x48) == ax) { SW(si + 0x58, W(si + 0x58) < 4 ? 4 : 5); return; }
            if (W(si + 0x48) > ax) {
                for (int g = 0; g < 16; g++) { SW(si + 0x58, W(si + 0x58) + 1); if ((unsigned)UW(si + 0x58) >= 4) SW(si + 0x58, 0); if (W(bx + W(si + 0x58) * 8) != -1) break; }
            } else {
                for (int g = 0; g < 16; g++) { SW(si + 0x58, W(si + 0x58) - 1); if (W(si + 0x58) <= 5) SW(si + 0x58, 9); if (W(bx + W(si + 0x58) * 8) != -1) break; }
            }
            return;
        }
        int ax = W(si + 0x58); bx += ax * 8;
        for (;;) {
            bx += 8; ax++;
            if (ax == 10) { if (B(di + 0x46 + 0x52) == 0) return; SW(si + 0x58, 0); return; }
            if (W(bx) == -1) continue;
            SW(si + 0x58, ax); return;
        }
    }

    // ---- 3e6a: mozgás a cél-alrekord felé (0: tengelyenként, 1/5: 24 irányú tábla negyed-pixelben, 2/3/4: a játékos követése)
    void move3e6a(int si, int di) {
        int step;
        if (W(di + 6) < 3) {
            SW(si + 0x50, W(si + 0x50) - 1);
            if (W(si + 0x50) >= 2 + W(di + 6)) return;
            SW(si + 0x50, 5); step = 1;
        } else step = W(di + 6) - 2;
        int tgt = W(si + 0x66) != -1 ? W(si + 0x66) : W(di + 4);
        int bx = di + (tgt - W(si + 0x56)) * 0x9e;
        int mt = B(di + 8);
        if (mt == 5) { step *= 3; mt = 1; }
        if (mt == 0) {
            for (;;) {
                if (W(si + 0x48) <= W(bx) - step) { SW(si + 0x48, W(si + 0x48) + step); return; }
                if (W(si + 0x48) >= W(bx) + step) { SW(si + 0x48, W(si + 0x48) - step); return; }
                if (W(si + 0x4a) <= W(bx + 2) - step) { SW(si + 0x4a, W(si + 0x4a) + step); return; }
                if (W(si + 0x4a) >= W(bx + 2) + step) { SW(si + 0x4a, W(si + 0x4a) - step); return; }
                if (step == 1) return;
                step--;
            }
        }
        if (mt == 1) {
            int dx = W(bx) - W(si + 0x48), dy = W(bx + 2) - W(si + 0x4a);
            if (dx == 0 && dy == 0) return;
            int d = dir15a8(dx, dy);
            SW(si + 0x5e, W(si + 0x5e) + (int16_t)(ENT_DIR[d * 2] * (int8_t)step));       // imul cl: 8x8 -> 16 bit
            SW(si + 0x60, W(si + 0x60) + (int16_t)(ENT_DIR[d * 2 + 1] * (int8_t)step));
            SW(si + 0x48, UW(si + 0x5e) >> 2); SW(si + 0x4a, UW(si + 0x60) >> 2);
            return;
        }
        for (;;) {   // 2: függőleges, 3: vízszintes, 4: mindkettő
            if (mt == 3 || mt == 4) {
                int ax = (int)(upx() >> 5) - 8;
                if (W(si + 0x48) < ax) SW(si + 0x48, W(si + 0x48) + 1);
                if (W(si + 0x48) > ax) SW(si + 0x48, W(si + 0x48) - 1);
            }
            if (mt == 2 || mt == 4) {
                int ay = (int)(upy() >> 5) - 0x10;
                if (W(si + 0x4a) < ay) SW(si + 0x4a, W(si + 0x4a) + 1);
                if (W(si + 0x4a) > ay) SW(si + 0x4a, W(si + 0x4a) - 1);
            }
            if (mt < 2 || mt > 4) return;
            push33bf(si, di);
            if (step == 1) return;
            step--;
        }
    }

    // ---- 33bf: a követő entitás kitolása a terepből (bal, fent, jobb, lent)
    void push33bf(int si, int di) {
        int f = di + 0x46; int w = W(f + 4) - W(f), h = W(f + 6) - W(f + 2);
        int g = 0;
        auto X = [&]() { return W(si + 0x48); }; auto Y = [&]() { return W(si + 0x4a); };
        auto incX = [&](int d) { SW(si + 0x48, X() + d); }; auto incY = [&](int d) { SW(si + 0x4a, Y() + d); };
        while (g++ < 4000) {
            if (F(X(), Y() + h - 1) || F(X(), Y() + 1) || F(X(), Y() + 0xe)) { incX(1); continue; }
            break;
        }
        while (g++ < 4000) {
            if (F(X() + 1, Y()) || F(X() + w - 9, Y()) || F(X() + 0xe, Y())) { incY(1); continue; }
            break;
        }
        while (g++ < 4000) {
            if (F(X() + w - 8, Y() + h - 1) || F(X() + w - 8, Y() + 1) || F(X() + w - 8, Y() + 0xe)) { incX(-1); continue; }
            break;
        }
        while (g++ < 4000) {
            if (F(X() + 1, Y() + h) || F(X() + w - 9, Y() + h) || F(X() + 0xe, Y() + h)) { incY(-1); continue; }
            break;
        }
    }
    // Az eredeti ciklusai újrakezdenek a bal oldali vizsgálattól, ha fent találat volt (33e0 -> 33c4 csak a balra; 3433 -> 341d ...):
    // a fenti while-szerkezet ugyanezt adja, mert mindegyik ciklus a saját címkéjére ugrik vissza.

    // ---- 757b: szilárd (0-s típusú, ártalmatlan) entitás a ponton, a RÉGI helyzettel; az első találat rekordja (vagy 0)
    int solidEntAt(int x, int y) {
        for (int si = BASE; si != END; si += REC) {
            int st = W(si + 0xc); if (st == 0 || st >= 4) continue;
            if (B(si + 1) != 0 || B(si) != 0) continue;
            if (x < W(si + 0x4c) || y < W(si + 0x4e)) continue;
            int f = subOf(si) + 0x46; if (W(f) == -1) continue;
            if (x > W(si + 0x4c) + fw8(f)) continue;
            if (y > W(si + 0x4e) + fh(f)) continue;
            return si;
        }
        return 0;
    }
    // 3afa: terep vagy MÁSIK szilárd entitás
    bool blocked(int si, int x, int y) { if (F(x, y)) return true; int o = solidEntAt(x, y); return o != 0 && o != si; }

    // ---- 38af: van-e alátámasztás (a láb alatti 3 pont); ha nincs, gyorsul lefelé
    void grav38af(int si, int di) {
        int f = di + 0x46; int y = W(si + 0x4a) + fh(f) + 1;
        int xs[3] = { W(si + 0x48), W(si + 0x48) + (int)((unsigned)(uint16_t)fw8(f) >> 1), W(si + 0x48) + fw8(f) };
        for (int x : xs) if (blocked(si, x, y)) { int v = W(si + 0x5c); if (v < 0x20 && v > -0x20) v = 0; SW(si + 0x5c, v); return; }
        SW(si + 0x5c, W(si + 0x5c) + 8); if (W(si + 0x5c) > 0xd0) SW(si + 0x5c, 0xd0);
    }

    // ---- 399b: esés, víz (fékezés + csobbanás), földetérés (visszapattanás 0,8, hang 11)
    void fall399b(int si, int di) {
        if (W(si + 0x5c) == 0) return;
        int f = di + 0x46;
        SW(si + 0x5a, W(si + 0x5a) + W(si + 0x5c)); SW(si + 0x4a, UW(si + 0x5a) >> 5);
        int half = (int)(int16_t)(fw8(f)) >> 1;
        int cx = 0x62;
        if (inWater(half + W(si + 0x48), fh(f) + W(si + 0x4a))) {
            cx = 0x50;
            { int wt = waterTop(half + W(si + 0x4c), fh(f) + W(si + 0x4e)); if (wt >= 0) splash(W(si + 0x5c), half + W(si + 0x4c) - 7, wt, 0); }   // 3a18: si = a víz-téglalap -> [1999] = y0
        }
        SW(si + 0x5c, (int16_t)(W(si + 0x5c) * cx) / 100);
        int y = W(si + 0x4a) + fh(f);
        int hx = W(si + 0x48) + (int)((unsigned)(uint16_t)fw8(f) >> 1);
        int k = 1;
        for (;;) {
            bool hit = blocked(si, W(si + 0x48) + fw8(f), y) || blocked(si, W(si + 0x48), y) || blocked(si, hx, y) || blocked(si, hx + 1, y);
            if (hit) { y--; k++; if (k <= 10) continue; break; }
            if (k == 1) return;
            k--; break;
        }
        SW(si + 0x5c, (int16_t)(-W(si + 0x5c) * 0x50) / 100);
        if (W(si + 0x36) != 0) entSound(0xb);
        SW(si + 0x4a, W(si + 0x4a) - k); SW(si + 0x5a, W(si + 0x5a) - (k << 5));
    }

    // ---- 3e2d: a pont az entitás (mostani) dobozában
    bool inBox(int si, int di, int x, int y) {
        int f = di + 0x46;
        return x >= W(si + 0x48) && y >= W(si + 0x4a) && x <= W(si + 0x48) + fw8(f) && y <= W(si + 0x4a) + fh(f);
    }
    // ---- 3c06 / 3cbb: tolás után a bal/jobb oldal 1/4, 2/4, 3/4 magasságában akadály -> visszalép
    void sideFix(int si, int di, bool left) {
        int f = di + 0x46; int h = fh(f);
        int x = left ? W(si + 0x48) : W(si + 0x48) + fw8(f);
        for (int k = 1; k <= 3; k++) {
            int y = (int)((unsigned)(uint16_t)(h * k) / 4) + W(si + 0x4a);
            if (blocked(si, x, y)) { SW(si + 0x48, W(si + 0x48) + (left ? 1 : -1)); return; }
        }
    }
    // ---- 3b16: a játékos tolja a gravitációs tömböt (BAL/JOBB nyomva, talajon, kampó nélkül): a tömb és a játékos 1 px-t mozdul
    bool push3b16(int si, int& di) {
        if (!playerOn() || !pGround() || hookRope() || hookBusy()) return false;
        int x = (int)(upx() >> 5), y = (int)(upy() >> 5);
        int pose = pushPose();
        bool L = keyLeft(), R = false;
        if (!L && pose) { if (pose == 0x4603) L = true; else if (pose == 0x4609) { x -= 1; L = true; } }
        if (L) {
            x -= 8; if (!inBox(si, di, x, y)) return false;
            if (pose != 0x4603 && pose != 0x4609) { PX() = (int)(uint16_t)(PX() - 0x20); stopVX(); }
            SW(si + 0x48, W(si + 0x48) - 1); sideFix(si, di, true); return arrive4036(si, di);
        }
        R = keyRight();
        if (!R && pose) { if (pose == 0x5dc3) R = true; else if (pose == 0x5dc9) { x += 1; R = true; } }
        if (!R) return false;
        x += 8; if (!inBox(si, di, x, y)) return false;
        if (pose != 0x5dc3 && pose != 0x5dc9) { PX() = (int)(uint16_t)(PX() + 0x20); stopVX(); }
        SW(si + 0x48, W(si + 0x48) + 1); sideFix(si, di, false); return arrive4036(si, di);
    }
    // ---- 3d8b: kötéllel húzás (a horgony a tömbben, a játékos legalább 16 px-re)
    bool hookPull3d8b(int si, int& di) {
        if (!playerOn() || !hookRope()) return false;
        int hx = hookX(), hy = hookY();
        if (keyLeft()) {
            if ((int)(upx() >> 5) - hx > -16) return false;
            if (!inBox(si, di, hx, hy)) return false;
            int ox = W(si + 0x48); SW(si + 0x48, ox - 1); sideFix(si, di, true);
            int d = W(si + 0x48) - ox; hookX() += d; PX() = (int)(uint16_t)(PX() + (d << 5));
            return arrive4036(si, di);
        }
        if (keyRight()) {
            if ((int)(upx() >> 5) - hx < 16) return false;
            if (!inBox(si, di, hx, hy)) return false;
            int ox = W(si + 0x48); SW(si + 0x48, ox + 1); sideFix(si, di, false);
            int d = W(si + 0x48) - ox; hookX() += d; PX() = (int)(uint16_t)(PX() + (d << 5));
            return arrive4036(si, di);
        }
        return false;
    }

    // ---- 3555: a gravitációs tömb teleportba ér (egyszerre csak egy; állapot 4, 31 kockás repülés)
    void tele3555(int si, int di) {
        for (int bx = BASE; bx != END; bx += REC) if (W(bx + 0xc) > 3) return;
        int f = di + 0x46; if (W(f) == -1) return;
        for (int i = 0; i < teleCount(); i++) {
            int tx, ty, dx, dy; teleAt(i, tx, ty, dx, dy);
            if (W(si + 0x48) > tx || W(si + 0x48) + fw8(f) < tx) continue;
            if (W(si + 0x4a) > ty || W(si + 0x4a) + fh(f) < ty) continue;
            tpDX = dx; tpDY = dy;
            tpSX = tpCX = (int)((unsigned)(uint16_t)fw8(f) >> 1) + W(si + 0x48);
            tpSY = tpCY = (int)((unsigned)(uint16_t)fh(f) >> 1) + W(si + 0x4a);
            tpEnt = si;
            tpFX = ((int)(int16_t)(W(f) - W(f + 4) + 8) >> 1) + dx;
            tpFY = ((int)(int16_t)(W(f + 2) - W(f + 6)) >> 1) + dy;
            SW(si + 0xc, 4); tpCnt = 1;
            return;
        }
    }
    // ---- 5361: a teleportáló tömb kockája (a 2fc9 után)
    void teleStep() {
        if (tpCnt <= 0 || tpCnt >= 0x20) return;
        int w = tpCnt;   // d34f: súly = a kocka sorszáma
        tpCX = (int)((unsigned)(uint16_t)(tpSX * (0x20 - w) + tpDX * w) >> 5);
        tpCY = (int)((unsigned)(uint16_t)(tpSY * (0x20 - w) + tpDY * w) >> 5);
        if (++tpCnt == 0x20) {
            int di = tpEnt;
            SW(di + 0x48, tpFX); SW(di + 0x4a, tpFY);
            SW(di + 0x5e, tpFX << 2); SW(di + 0x60, tpFY << 2); SW(di + 0x5a, W(di + 0x60) << 3); SW(di + 0x5c, 0); SW(di + 0xc, 1);
        }
    }
    int teleZ() const { return tpCnt >= 1 && tpCnt <= 0x20 ? ENT_TPZ[tpCnt - 1] : 0; }

    // ---- 143c / 1499: lövés (időzítő: (6 - [68])*16 - 12 kocka), a lövéspont a sprite-téglalaphoz képest
    void shoot143c(int si) {
        if (B(si + 0x69) != 0) { SB(si + 0x69, B(si + 0x69) - 1); return; }
        SB(si + 0x69, (uint8_t)(((6 - B(si + 0x68)) << 4) - 0xc));
        int ax = W(si + 0x48), dx = W(si + 0x4a), cx = W(si + 0x6a);
        if (W(si + 0xc) < 4) {
            int di = subOf(si), f = di + 0x46;
            if (W(f) != -1) { ax = W(si + 0x48) - W(f) + W(di + 0x3c); dx = W(si + 0x4a) - W(f + 2) + W(di + 0x3e); }
        }
        for (auto& b : eb) {
            if (b.kind != 0) continue;
            b.x = b.ox = (int)(uint16_t)(ax << 2); b.y = b.oy = (int)(uint16_t)(dx << 2); b.kind = cx;
            if (cx == 2) b.dir = 0;
            else if (cx == 3) b.dir = 12;
            else b.dir = dir15a8(((int)(upx() >> 5) - 8 + 7) - (int)((unsigned)b.x >> 2), ((int)(upy() >> 5) - 8 + 7) - (int)((unsigned)b.y >> 2));
            return;
        }
    }
    // ---- 1506: lövedékek mozgása (a 2fc9 után); falba csapódva törmelék (2), a képernyőn kívül eltűnik
    void bulletsStep() {
        for (auto& b : eb) {
            if (b.kind <= 0) continue;
            int d = b.dir; if (b.kind == 4) d += 0x18; if (b.kind == 5) d += 0x30;
            b.x = (int)(uint16_t)(b.x + ENT_DIR[d * 2]); b.y = (int)(uint16_t)(b.y + ENT_DIR[d * 2 + 1]);
            int x = (int)((unsigned)b.x >> 2) + 1, y = (int)((unsigned)b.y >> 2) + 1;
            if (F(x, y)) { debris((int)((unsigned)b.x >> 2) - 6 - 3, (int)((unsigned)b.y >> 2) - 6, 2); b.kind = -1; continue; }
            if (x < camX() || x > camX() + 0x13e || y < camY() + 2 || y > camY() + 2 + 0xc4) b.kind = -1;
        }
    }
    // 178e: a rajz előtt (a következő kocka elején) a törölt lövedék felszabadul; a régi helyzet = a mostani
    void bulletsFrameStart() { for (auto& b : eb) if (b.kind != 0) { b.ox = b.x; b.oy = b.y; if (b.kind == -1) b.kind = 0; } }

    // ---- 191d / 1974: törmelék-felhő (hang 20)
    void debris(int x, int y, int kind) {
        for (auto& p : puffs) {
            if (p.kind != 0) continue;
            if (x <= 0) x = 0; if (y <= 0) y = 0;
            x += 0x10; if (x >= levelRight()) x = levelRight(); x -= 0x10;
            y += 0x10; if (y >= levelBottom()) y = levelBottom(); y -= 0x10;
            p.x = x; p.y = y; p.kind = kind; p.frame = 0; entSound(0x14); return;
        }
    }
    void puffsStep() { for (auto& p : puffs) if (p.kind != 0) p.frame++; }
    void puffsAfterDraw() { for (auto& p : puffs) if (p.kind != 0 && p.frame == 4) p.kind = 0; }

    // ---- 4036: célba érkezés (tűrés: max(sebesség-3, 0), az 5-ös típusnál (tűrés+1)*3) -> a cél lesz az aktuális alrekord;
    //      +0x36 -> eltűnik (2-es állapot, a kocka többi része kimarad), +0xc -> egy másik (inaktív) entitás aktiválása. true = eltűnt
    bool arrive4036(int si, int& di) {
        int tgt = W(si + 0x66) != -1 ? W(si + 0x66) : W(di + 4);
        if (tgt - W(si + 0x56) == 0) return false;
        int bx = di + (tgt - W(si + 0x56)) * 0x9e;
        int tol = W(di + 6) - 3; if (tol < 0) tol = 0;
        if (B(di + 8) == 5) tol = (tol + 1) * 3;
        if (std::abs(W(bx) - W(si + 0x48)) > tol) return false;
        if (std::abs(W(bx + 2) - W(si + 0x4a)) > tol) return false;
        if (B(di + 0xa) != 0 && W(si + 0x5c) != 0) return false;
        SW(si + 0x48, W(bx)); SW(si + 0x5e, W(bx) << 2); SW(si + 0x4a, W(bx + 2)); SW(si + 0x60, W(bx + 2) << 2); SW(si + 0x5a, W(si + 0x60) << 3);
        SW(si + 0x56, tgt);
        di = subOf(si);
        SW(si + 0x58, 0); SW(si + 0x50, 5); SW(si + 0x52, 5); SW(si + 0x66, -1); SB(si + 0x69, 0);
        if (B(di + 0x36) != 0) { SW(si + 0xc, 2); return true; }
        if (W(di + 0xc) == -1) return false;
        int o = rec(W(di + 0xc));
        if (W(o + 0xc) != 0) return false;
        SW(o + 0xc, 1); SB(o + 9, B(o + 8));
        SW(o + 0x50, 5); SW(o + 0x52, 5); SW(o + 0x54, 0); SW(o + 0x56, 0); SW(o + 0x34, 0); SW(o + 0x36, 0); SW(o + 0x58, 0); SW(o + 0x5c, 0); SW(o + 0x66, -1); SB(o + 0x69, 0);
        int ax = W(o + 0x6c), dx = W(o + 0x6e);
        SW(o + 0x48, ax); SW(o + 0x4c, ax); SW(o + 0x4a, dx); SW(o + 0x4e, dx);
        SW(o + 0x5e, ax << 2); SW(o + 0x60, dx << 2); SW(o + 0x5a, W(o + 0x60) << 3);
        return false;
    }

    // ---- 361e: cél-feltételek (csak ha nincs már kényszerített cél): játékos be/ki, másik entitás be/ki, időzítő, vízszint
    void trig361e(int si, int di) {
        if (W(si + 0x66) != -1) return;
        if (playerOn()) {
            if (W(di + 0x10) != -1) {
                int ax = (int)(upx() >> 5) + 7, ay = (int)(upy() >> 5) + 7;
                if (ax >= W(di + 0x10) && ax - 0xe <= W(di + 0x14) && ay >= W(di + 0x12) && ay - 0xe <= W(di + 0x16)) { SW(si + 0x66, W(di + 0xe)); return; }
            }
            if (W(di + 0x1a) != -1) {
                int ax = (int)(upx() >> 5) + 7, ay = (int)(upy() >> 5) + 7;
                if (ax < W(di + 0x1a) || ax - 0xe > W(di + 0x1e) || ay < W(di + 0x1c) || ay - 0xe > W(di + 0x20)) { SW(si + 0x66, W(di + 0x18)); return; }
            }
        }
        if (W(di + 0x24) != -1) {
            for (int bx = BASE; bx != END; bx += REC) {
                if (W(bx + 0xc) == 0 || bx == si) continue;
                int ax = W(bx + 0x48), dx = W(bx + 0x4a);
                if (ax > W(di + 0x28) || dx > W(di + 0x2a)) continue;
                int f = bx + W(bx + 0x56) * 0x9e + 0xb2; if (W(f) == -1) continue;
                ax += fw8(f); if (ax < W(di + 0x24)) continue;
                dx += fh(f); if (dx < W(di + 0x26)) continue;
                SW(si + 0x66, W(di + 0x22)); return;
            }
        }
        bool skipTimer = false;
        if (W(di + 0x2e) != -1) {
            bool found = false;
            for (int bx = BASE; bx != END && !found; bx += REC) {
                if (W(bx + 0xc) == 0 || bx == si) continue;
                int ax = W(bx + 0x48), dx = W(bx + 0x4a);
                if (ax > W(di + 0x32) || dx > W(di + 0x34)) continue;
                int f = bx + W(bx + 0x56) * 0x9e + 0xb2; if (W(f) == -1) continue;
                ax += fw8(f); if (ax < W(di + 0x2e)) continue;
                dx += fh(f); if (dx < W(di + 0x30)) continue;
                found = true;
            }
            if (!found) { SW(si + 0x66, W(di + 0x2c)); return; }
            skipTimer = false;
        }
        (void)skipTimer;
        if (tick5229 == 0 && B(di + 0x9a) != 0) {
            SB(si + 0x53, B(si + 0x53) + 1);
            if (B(di + 0x9a) == B(si + 0x53)) SW(si + 0x66, (int8_t)B(di + 0x9b));
        }
        if (W(di + 0x40) != -1) {
            for (int i = 0; i < waterCount(); i++) {
                int x0, y0, x1, y1; waterAt(i, x0, y0, x1, y1);
                if (W(di + 0x40) > x1 || W(di + 0x44) < x0 || W(di + 0x42) > y0) continue;
                if (W(di + 0x9c) >= y0) { SW(si + 0x66, B(di + 9)); return; }
            }
        }
    }

    // ---- a rajzolás (d546 / d5a9 / d67a) kiválasztó feltétele és a [34] (látható képkocka) beállítása; a 0xa villanás -> 1
    // pass 0: 0-s típus; 1: 1-es típus, ártalmatlan; 2: 1-es típus, veszélyes; 3: 2-es típus
    bool drawSel(int si, int pass) const {
        int st = W(si + 0xc); if (st != 1 && st != 0xa) return false;
        int t = B(si); bool dang = B(si + 1) != 0;
        int di = si + 0x6c + W(si + 0x56) * 0x9e; bool a2 = W(di + 0xa) == 2;
        switch (pass) {
            case 0: return t == 0 && !a2;
            case 1: return !dang && (a2 || t == 1);
            case 2: return dang && (a2 || t == 1);
            default: return t == 2;
        }
    }
    int frameRect(int si) const { int di = si + 0x6c + W(si + 0x56) * 0x9e; return di + 0x46 + W(si + 0x58) * 8; }
    // d6d7 / d7ef: a képernyőn kívül [34] = 0 (nem rajzolódik)
    bool markDrawn(int si, int cx, int cy) {
        int bx = frameRect(si);
        if (W(bx) == -1) return false;
        SW(si + 0x34, bx);
        if (cx < W(si + 0x48) - 0x140 || cy < W(si + 0x4a) - 0xc8 || cx > W(si + 0x48) + fw8(bx) || cy > W(si + 0x4a) + fh(bx)) { SW(si + 0x34, 0); return false; }
        if (W(si + 4) != 0 && W(si + 0xc) == 0xa) SW(si + 0xc, 1);
        return true;
    }
};

} // namespace fury
