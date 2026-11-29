// KMD zenelejátszó: a FURY.EXE 8dd3 szegmensének OPL2-trackere (ProTracker-szerű, Amiga-periódusokkal) C++-ra fordítva.
// Belépési pontok az eredetiben: 32c9 = betöltés, 33cc = indítás, 34d2 = tick (az INT 1Ch hívja, PIT 50 Hz), 3e04 = OPL írás (gyorsítótárral).
// A szándékos hűség kedvéért az eredeti hibái is benne vannak (lásd "EREDETI HIBA" megjegyzések).
#pragma once
#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>
#include <functional>
#include "kmd_tables.hpp"

namespace fury {

class KmdPlayer {
public:
    std::function<void(int reg, int val)> out;   // tényleges OPL-írás (a gyorsítótár után)
    bool playing = false;

    // 3d4c/3d5d: a 256 regiszter kezdőértéke, majd 01=20, 08=00
    void initOpl() {
        for (int r = 0; r < 256; r++) { cache[r] = KMD_INITREG[r]; if (out) out(r, KMD_INITREG[r]); }
        w(0x01, 0x20); w(0x08, 0x00);
    }

    // 32c9: fejléc (0x8a bájt), hangszínek (n * 0x1c), majd a minták (64 sor x 30 bájt)
    bool load(const std::string& path) {
        FILE* f = fopen(path.c_str(), "rb"); if (!f) return false;
        std::vector<uint8_t> d; uint8_t buf[4096]; size_t n;
        while ((n = fread(buf, 1, sizeof buf, f)) > 0) d.insert(d.end(), buf, buf + n);
        fclose(f);
        return loadMem(d);
    }
    bool loadMem(const std::vector<uint8_t>& d) {
        if (d.size() < 0x8a) return false;
        hdr.assign(d.begin(), d.begin() + 0x8a);
        size_t ni = hdr[0] * 0x1c;
        if (d.size() < 0x8a + ni) return false;
        inst.assign(d.begin() + 0x8a, d.begin() + 0x8a + ni);
        pat.assign(d.begin() + 0x8a + ni, d.end());
        return true;
    }

    // 33cc: indítás (a sebesség [8b] NEM nullázódik: az előző dalból marad, kezdetben 6)
    void start() {
        tick8c = 0; order8d = 0; row9c = 0; off98 = 0; pat9a = hdr.size() > 3 ? hdr[3] : 0;
        for (int c = 0; c < 6; c++) { Chan& ch = chan[c]; uint8_t op = ch.op, a0 = ch.a0, b0 = ch.b0, c0 = ch.c0, tl = ch.tl; ch = Chan(); ch.op = op; ch.a0 = a0; ch.b0 = b0; ch.c0 = c0; ch.tl = tl; ch.inst = 0xff; }
        percInit();
        playing = true;
    }
    void stop() { playing = false; }
    int speed8b = 6;
    int dbgTick = -1; long dbgNow = 0;   // [8b]: tick/sor; az EXE-ben 6, dalváltáskor NEM nullázódik

    // 34d2: egy 50 Hz-es tick
    void tick() {
        if (!playing || pat.empty()) return;
        esPat = pat9a; esOff = off98;
        tick8c++;
        if (speed8b > tick8c) { tickEffects(); checkBreak(); return; }
        tick8c = 0;
        int di = 0;
        for (int c = 0; c < 6; c++) { rowChan(chan[c], di); di += 4; }
        percRow(di);
        advance();
    }

private:
    struct Chan {
        uint8_t op = 0, a0 = 0, b0 = 0, c0 = 0, tl = 0;   // [0..4] operátor-eltolás, A0/B0/C0 regiszter, vivő TL regiszter
        uint8_t note = 0, ins = 0, eff = 0, prm = 0;        // [5..8] az aktuális cella
        uint8_t inst = 0xff;                                // [9] betöltött hangszín
        int per = 0;                                        // [a] periódus
        int vol = 0;                                        // [c] hangerő 0..63(64)
        uint8_t pdir = 0, pspd = 0; int ptgt = 0;           // [d] [e] [f] hangmagasság-csúszás iránya, sebessége, célja
        uint8_t vcmd = 0; int8_t vpos = 0;                  // [11] [12] vibrato
        uint8_t tcmd = 0; int8_t tpos = 0;                  // [13] [14] tremolo
        uint8_t wave = 0;                                   // [15] hullámforma-vezérlés
        uint8_t key = 0;                                    // [16] 0x20 = billentyű lenyomva
        uint8_t itl = 0;                                    // [17] a hangszín vivő-TL bájtja
    };
    Chan chan[6] = {
        {0, 0xa0, 0xb0, 0xc0, 0x43}, {1, 0xa1, 0xb1, 0xc1, 0x44}, {2, 0xa2, 0xb2, 0xc2, 0x45},
        {8, 0xa3, 0xb3, 0xc3, 0x4b}, {9, 0xa4, 0xb4, 0xc4, 0x4c}, {10, 0xa5, 0xb5, 0xc5, 0x4d}};
    struct Perc { uint8_t reg, vol, ksl; };
    Perc perc[4] = {{KMD_PERC0[0], KMD_PERC0[1], KMD_PERC0[2]}, {KMD_PERC0[3], KMD_PERC0[4], KMD_PERC0[5]}, {KMD_PERC0[6], KMD_PERC0[7], KMD_PERC0[8]}, {KMD_PERC0[9], KMD_PERC0[10], KMD_PERC0[11]}};   // 0x12d.. (HH, CY, SD, BD vivő)
    std::vector<uint8_t> hdr, inst, pat;
    int cache[256] = {};
    int tick8c = 0, order8d = 0, row9c = 0, off98 = 0, pat9a = 0;
    int break8e = 0, brk8f = 0, finefix91 = 0xff;

    void w(int r, int v) { r &= 255; v &= 255; if (cache[r] == v) return; cache[r] = v; if (out) out(r, v); }   // 3e04
    int esPat = 0, esOff = 0;   // les di,[0x98]: a tick elején rögzített mintacím (a B-ugrás a soron belül nem hat a többi csatornára)
    uint8_t cell(int di) const { size_t o = (size_t)esPat * 0x780 + esOff + di; return o < pat.size() ? pat[o] : 0; }
    const uint8_t* instPtr(int n) const { size_t o = (size_t)(n - 1) * 0x1c + 0x10; return (n >= 1 && o + 12 <= inst.size()) ? &inst[o] : nullptr; }   // 0x221d mutatótábla: rekord + 0x10
    // a 8dd3 szegmens 0x9d..0x138 bájtja (csatorna- és ütőhangszer-struktúrák) - a negatív periódus (pl. vibrato 0 perióduson) ide indexel
    int segByte(int a) const {
        if (a >= 0x9d && a < 0x12d) { const Chan& c = chan[(a - 0x9d) / 24]; int o = (a - 0x9d) % 24;
            switch (o) { case 0: return c.op; case 1: return c.a0; case 2: return c.b0; case 3: return c.c0; case 4: return c.tl; case 5: return c.note; case 6: return c.ins;
                case 7: return c.eff; case 8: return c.prm; case 9: return c.inst; case 10: return c.per & 255; case 11: return (c.per >> 8) & 255; case 12: return c.vol & 255;
                case 13: return c.pdir; case 14: return c.pspd; case 15: return c.ptgt & 255; case 16: return (c.ptgt >> 8) & 255; case 17: return c.vcmd; case 18: return (uint8_t)c.vpos;
                case 19: return c.tcmd; case 20: return (uint8_t)c.tpos; case 21: return c.wave; case 22: return c.key; default: return c.itl; } }
        if (a >= 0x12d && a < 0x139) { const Perc& q = perc[(a - 0x12d) / 3]; int o = (a - 0x12d) % 3; return o == 0 ? q.reg : o == 1 ? q.vol : q.ksl; }
        return 0;
    }
    int freqWord(int per) const {   // cs:[0x139 + 2*per] (16 bites index, az eredeti nem ellenőriz)
        if (per >= 0 && per <= 0xd60) return KMD_FREQ[per];
        if (per < 0) { int a = 0x139 + 2 * per; return segByte(a) | (segByte(a + 1) << 8); }
        return KMD_FREQ[0xd60];
    }
    void freqOut(Chan& c, int per, uint8_t keyflag) { int f = freqWord(per); w(c.a0, f & 255); w(c.b0, (f >> 8) | keyflag); }
    void setVol(Chan& c, int v) {   // 3b25
        if (v == c.vol) return;
        c.vol = v & 0xff; w(c.tl, (c.itl & 0xc0) | KMD_VOL[v & 0xff]);
    }
    void setInst(Chan& c, int n) {   // 359a / 3321
        const uint8_t* s = instPtr(n); if (!s) return;
        int ah = c.op;
        for (int k = 0; k < 4; k++) { ah += 0x20; w(ah, s[2 * k]); w(ah + 3, s[2 * k + 1]); }
        ah += 0x60; w(ah, s[8]); w(ah + 3, s[9]);
        w(c.c0, s[10]);
        c.itl = s[3];
    }

    // 3444: ütőhangszerek beállítása a fejléc 0x83..0x89 bájtjaiból (BD, SD, CY, HH hangszín; a 6/7/8 csatorna hangja)
    void percInit() {
        // EREDETI: 0 vagy 0xff hangszínnél a (n-1)*0x1c+0x232d cím a 3e75-ös regiszter-gyorsítótárba mutat -> annak bájtjait olvassa
        uint8_t garb[12];
        auto pi = [&](int n) -> const uint8_t* {
            if (const uint8_t* s = instPtr(n)) return s;
            int a = 0x232d + ((n - 1) & 0xff) * 0x1c;
            if (a >= 0x3e75 && a + 12 <= 0x3f75) { for (int k = 0; k < 12; k++) garb[k] = (uint8_t)cache[a - 0x3e75 + k]; return garb; }
            return nullptr; };
        if (const uint8_t* s = pi(hdr[0x83])) { perc[3].ksl = s[3]; int ah = 0x10; for (int k = 0; k < 4; k++) { ah += 0x20; w(ah, s[2 * k]); w(ah + 3, s[2 * k + 1]); } ah += 0x60; w(ah, s[8]); w(ah + 3, s[9]); w(0xc6, s[10]); }
        auto one = [&](int n, int op, int pidx) {   // 3cc5/3cfb/3d13: egy operátor (a páratlan bájtok)
            const uint8_t* s = pi(n); if (!s) return;
            perc[pidx].ksl = s[3]; int ah = op; for (int k = 0; k < 4; k++) { ah += 0x20; w(ah, s[2 * k + 1]); } ah += 0x60; w(ah, s[9]);
        };
        w(0xbd, 0x00); one(hdr[0x84], 0x14, 2);
        one(hdr[0x85], 0x15, 1);
        one(hdr[0x86], 0x11, 0);
        for (int k = 0; k < 3; k++) {   // 3d2b: a 6/7/8 csatorna frekvenciája (billentyű nélkül); a hang-index itt NINCS -0xc-vel eltolva
            int note = hdr[0x87 + k]; int per = KMD_NOTE2PER[note < 96 ? note : 95]; int f = KMD_FREQ[per];
            w(0xa6 + k, f & 255); w(0xb6 + k, f >> 8);
        }
    }

    // 3739: ütőhangszer-sor (a 6 csatorna utáni 6 bájt)
    void percRow(int di) {
        w(0xbd, 0xe0); w(0xbd, 0xe0 | cell(di));
        static const int map[4][2] = {{1, 0}, {2, 1}, {4, 2}, {5, 3}};
        for (auto& m : map) { int v = cell(di + m[0]); if (v) { Perc& p = perc[m[1]]; p.vol = v; w(p.reg, (p.ksl & 0xc0) | KMD_VOL[v & 0xff]); } }
    }

    // 3571: egy csatorna sor-feldolgozása
    void rowChan(Chan& c, int di) {
        if (c.note == 0 && c.eff == 0) freqOut(c, c.per, c.key);   // 37d3
        c.note = cell(di); c.ins = cell(di + 1); c.eff = cell(di + 2); c.prm = cell(di + 3);
        if (c.ins) {
            if (c.ins != c.inst) { c.inst = c.ins; setInst(c, c.ins); }
            if (c.eff != 0xc) setVol(c, ((c.itl & 0x3f) << 1 & 0xff) ^ 0x3f);
        }
        if (c.note == 0) { rowEffect(c); return; }
        if (c.note == 0xf0) { c.key = 0; trigger(c); rowEffect(c); return; }
        if (c.eff == 3 || c.eff == 5) { portaTarget(c); rowEffect(c); return; }
        if (c.eff == 9) rowEffect(c);
        int ni = c.note - 0xc; c.per = KMD_NOTE2PER[ni < 0 ? 0 : ni > 95 ? 95 : ni];
        if (c.eff == 0xe && (c.prm & 0xf0) == 0xd0) { rowEffect(c); return; }
        if (!(c.wave & 2)) c.vpos = 0;
        if (!(c.wave & 0x20)) c.tpos = 0;
        c.key = 0x20;
        trigger(c); rowEffect(c);
    }
    void trigger(Chan& c) {   // 3663: billentyű fel, majd újra le; a hangerő-hívás no-op (azonos érték)
        int f = KMD_FREQ[c.per]; w(c.a0, f & 255); w(c.b0, f >> 8); w(c.a0, f & 255); w(c.b0, (f >> 8) | c.key);
        setVol(c, c.vol);
    }
    void portaTarget(Chan& c) {   // 3904
        int ni = c.note ? c.note - 0xc : 0; int t = KMD_NOTE2PER[ni < 0 ? 0 : ni > 95 ? 95 : ni];
        c.ptgt = t; c.pdir = 0;
        if (c.per == t) c.ptgt = 0; else if (!((unsigned)c.per < (unsigned)t)) c.pdir = 1;
    }

    // 3b74: sor-szintű effektusok (B..F)
    void rowEffect(Chan& c) {
        int e = (c.eff & 0xf) - 0xb; if (e < 0 || e > 4) return;
        switch (e) {
            case 0: {   // B: pozícióugrás
                int o = (c.prm - 1) & 0xff; order8d = o; pat9a = hdr[(3 + o) & 0xff]; break8e = 0; brk8f = 1; } break;
            case 1: setVol(c, c.prm > 0x3f ? 0x3f : c.prm); break;   // C
            case 2: { int r = (c.prm >> 4) * 10 + (c.prm & 0xf); if (r >= 0x3f) { break8e = 0; brk8f = 1; } else { break8e = r; brk8f = 1; } } break;   // D
            case 3: eCmd(c); break;   // E
            case 4: if (c.prm) { tick8c = 0; speed8b = c.prm; } break;   // F
        }
    }

    // 3b96: E-parancsok (sor- és tick-szinten is fut)
    void eCmd(Chan& c) {
        int x = c.prm & 0xf;
        switch (c.prm >> 4) {
            case 1: if (tick8c == 0) { int b = 2 & 0xf; c.per -= b; if (c.per <= 0xe) c.per = 0xe; freqOut(c, c.per, c.key); } break;   // EREDETI HIBA: E1x mindig 2-vel csúszik
            case 2: if (tick8c == 0) { c.per += x; if (c.per >= 0xd60) c.per = 0xd60; freqOut(c, c.per, c.key); } break;
            case 4: c.wave = (c.wave & 0xf0) | x; break;
            case 7: c.wave = (c.wave & 0x0f) | (x << 4); break;
            case 9: if (x) { int t = tick8c; if (t == 0 && c.note != 0) break; if (t % x == 0) retrig(c); } break;
            case 0xa: if (tick8c == 0) { int v = x + c.vol; if (v > 0x3f) v = 0x3f; setVol(c, v); } break;
            case 0xb: if (tick8c == 0) { int v = c.vol - x; if (v <= 0) v = 0; setVol(c, v); } break;
            case 0xc: if (tick8c == x) { c.vol = 0; setVol(c, c.vol); } break;   // EREDETI HIBA: előbb nulláz, így nincs írás
            case 0xd: if (tick8c == x && c.note != 0) retrig(c); break;
            default: break;
        }
    }
    void retrig(Chan& c) { int f = KMD_FREQ[c.per]; w(c.a0, f & 255); w(c.b0, f >> 8); w(c.a0, f & 255); w(c.b0, (f >> 8) | 0x20); c.key = 0x20; setVol(c, c.vol); }

    // 34fd/37b7: tick-effektusok; false = az arpeggio veremhibája miatt a többi csatorna kimarad
    void tickEffects() {
        for (int k = 0; k < 6; k++) if (!tickChan(chan[k])) return;
    }
    bool tickChan(Chan& c) {
        if (c.eff == 0 && c.prm == 0) { freqOut(c, c.per, c.key); return true; }
        switch (c.eff) {
            case 0: {   // arpeggio (3821)
                int ph = tick8c % 3;
                if (ph == 0) { freqOut(c, c.per, c.key); return false; }   // EREDETI HIBA: pop di/ret a hívó hívójába -> a tick többi csatornája elmarad
                int semi = ph == 1 ? (c.prm >> 4) : (c.prm & 0xf);
                for (int i = 0; i < 0x60; i++) if (c.per >= KMD_NOTE2PER[i]) { int idx = i + semi; freqOut(c, KMD_NOTE2PER[idx < 96 ? idx : 95], c.key); return true; }
                return true; }
            case 1: { int b = c.prm & finefix91; c.per -= b; if (c.per <= 0xe) c.per = 0xe; freqOut(c, c.per, c.key); } return true;
            case 2: { int b = c.prm & finefix91; c.per += b; if (c.per >= 0xd60) c.per = 0xd60; freqOut(c, c.per, c.key); } return true;
            case 3: if (c.prm) { c.pspd = c.prm; c.prm = 0; } porta(c); return true;
            case 4: vibrato(c, true); return true;
            case 5: porta(c); volSlide(c); return true;
            case 6: vibrato(c, false); volSlide(c); return true;
            case 7: tremolo(c); return true;
            case 0xa: volSlide(c); return true;
            case 0xe: eCmd(c); return true;
            default: return true;
        }
    }
    void porta(Chan& c) {   // 3940
        if (c.ptgt == 0) return;
        int s = c.pspd;
        if (c.pdir == 0) { c.per += s; if (!((int16_t)c.ptgt > (int16_t)c.per)) { c.per = c.ptgt; c.ptgt = 0; } }
        else { c.per -= s; if (!((int16_t)c.ptgt < (int16_t)c.per)) { c.per = c.ptgt; c.ptgt = 0; } }
        freqOut(c, c.per, c.key);
    }
    int waveVal(int pos7, int wsel, int8_t signPos) {   // 39c1 / 3a62
        int idx = ((uint8_t)pos7 >> 2) & 0x1f;
        if (wsel == 0) return KMD_VIB[idx];
        idx = (idx << 3) & 0xff;
        if (wsel == 1) return signPos < 0 ? 0xff - idx : idx;
        return 0xff;
    }
    void vibrato(Chan& c, bool upd) {
        if (upd && c.prm) { uint8_t a = c.vcmd; if (c.prm & 0xf) a = (a & 0xf0) | (c.prm & 0xf); if (c.prm & 0xf0) a = (a & 0x0f) | (c.prm & 0xf0); c.vcmd = a; }
        int al = waveVal(c.vpos, c.wave & 3, c.vpos);
        int d = (al * (c.vcmd & 0xf)) >> 7;
        int p = c.vpos < 0 ? c.per - d : c.per + d;
        freqOut(c, p, c.key);
        c.vpos = (int8_t)(c.vpos + ((c.vcmd >> 4) << 2));
    }
    void tremolo(Chan& c) {   // 3a3f
        if (c.prm) { uint8_t a = c.tcmd; if (c.prm & 0xf) a = (a & 0xf0) | (c.prm & 0xf); if (c.prm & 0xf0) a = (a & 0x0f) | (c.prm & 0xf0); c.tcmd = a; }
        int al = waveVal(c.tpos, (c.wave >> 4) & 3, c.vpos);   // EREDETI HIBA: a fűrészfog előjelét a vibrato pozícióból veszi
        int d = (al * (c.tcmd & 0xf)) >> 7;
        int v;
        if (c.tpos >= 0) { v = (c.vol + d) & 0xff; if (v > 0x40) v = 0x40; }
        else { v = c.vol - d; if (v < 0) v = 0; }
        setVol(c, v);
        c.tpos = (int8_t)(c.tpos + ((c.tcmd >> 2) & 0x3c));
    }
    void volSlide(Chan& c) {   // 3aca
        int up = c.prm >> 4;
        if (up) { int v = up + c.vol; if (v > 0x3f) v = 0x3f; setVol(c, v); }
        else { int v = c.vol - (c.prm & 0xf); if (v <= 0) v = 0; setVol(c, v); }
    }

    // 3699..3738: továbblépés a következő sorra / mintára
    void advance() {
        off98 += 0x1e; row9c++;
        if (off98 >= 0x780) nextOrder();
        checkBreak();
    }
    void checkBreak() { while (brk8f) nextOrder(); }   // 3731
    void nextOrder() {   // 36ec
        row9c = break8e; off98 = break8e * 0x1e; break8e = 0; brk8f = 0;
        order8d = (order8d + 1) & 0x7f;
        if (order8d == hdr[1]) order8d = 0;
        pat9a = hdr[3 + order8d];
    }
};

}  // namespace fury
