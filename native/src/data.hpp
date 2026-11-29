// Fury of the Furries - natív újraimplementáció: eredeti adatfájlok olvasása
// (formátumok: lásd ../../NOTES.md 4., 5., 8., 19-25. fejezet)
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>

namespace fury {

// ---------------------------------------------------------------- fájl segéd
inline std::vector<uint8_t> readFile(const std::string& path) {
    std::vector<uint8_t> d;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return d;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    d.resize(n);
    if (n && fread(d.data(), 1, n, f) != (size_t)n) d.clear();
    fclose(f);
    return d;
}

// ---------------------------------------------------------------- IFF ILBM
struct Image {
    int w = 0, h = 0;
    std::vector<uint8_t> px;      // 8 bites színindex (a 4 bites képeknél 0..15)
    uint8_t pal[256][3] = {};
    bool ok() const { return w > 0; }
    uint8_t at(int x, int y) const { return px[y * w + x]; }
    bool whiteish(int idx) const { return pal[idx][0] + pal[idx][1] + pal[idx][2] > 600; }
};

inline uint32_t be32(const uint8_t* p) { return (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }
inline uint16_t be16(const uint8_t* p) { return (p[0] << 8) | p[1]; }
inline uint16_t le16(const uint8_t* p) { return p[0] | (p[1] << 8); }
inline int16_t  sle16(const uint8_t* p) { return (int16_t)le16(p); }

inline Image loadILBM(const std::string& path) {
    Image im; auto d = readFile(path);
    if (d.size() < 12 || memcmp(d.data(), "FORM", 4)) return im;
    int planes = 0, mask = 0, comp = 0; const uint8_t* body = nullptr; size_t bodyLen = 0;
    for (size_t pos = 12; pos + 8 <= d.size();) {
        uint32_t sz = be32(&d[pos + 4]); const uint8_t* c = &d[pos + 8];
        if (!memcmp(&d[pos], "BMHD", 4)) { im.w = be16(c); im.h = be16(c + 2); planes = c[8]; mask = c[9]; comp = c[10]; }
        else if (!memcmp(&d[pos], "CMAP", 4)) for (uint32_t i = 0; i < sz / 3 && i < 256; i++) memcpy(im.pal[i], c + 3 * i, 3);
        else if (!memcmp(&d[pos], "BODY", 4)) { body = c; bodyLen = std::min<size_t>(sz, d.size() - pos - 8); }
        pos += 8 + sz + (sz & 1);
    }
    if (!body || im.w <= 0) { im.w = 0; return im; }
    int rb = ((im.w + 15) / 16) * 2, nrow = planes + (mask == 1 ? 1 : 0);
    std::vector<uint8_t> raw;
    if (comp == 1) {
        size_t need = (size_t)rb * nrow * im.h; raw.reserve(need);
        for (size_t i = 0; raw.size() < need && i < bodyLen;) {
            int n = (int8_t)body[i++];
            if (n >= 0) { for (int k = 0; k <= n && i < bodyLen; k++) raw.push_back(body[i++]); }
            else if (n != -128) { if (i >= bodyLen) break; raw.insert(raw.end(), 1 - n, body[i++]); }
        }
        raw.resize(need, 0);
    } else raw.assign(body, body + bodyLen);
    im.px.assign((size_t)im.w * im.h, 0);
    for (int y = 0; y < im.h; y++)
        for (int p = 0; p < planes; p++) {
            const uint8_t* row = &raw[((size_t)y * nrow + p) * rb];
            for (int x = 0; x < im.w; x++) if (row[x >> 3] & (0x80 >> (x & 7))) im.px[y * im.w + x] |= 1 << p;
        }
    return im;
}

// ---------------------------------------------------------------- RLE (DATAnn.BIN)
// 4 bájtos címke ("byt4", ...), majd 16 bites LE számlálók: 0 = vége, >32000: (n-32000)x ismétlés, különben n literál
inline std::vector<uint8_t> unrle(const std::vector<uint8_t>& d) {
    std::vector<uint8_t> out;
    for (size_t i = 4; i + 2 <= d.size();) {
        int n = le16(&d[i]); i += 2;
        if (n == 0) break;
        if (n > 32000) { if (i >= d.size()) break; out.insert(out.end(), n - 32000, d[i++]); }
        else { size_t m = std::min<size_t>(n, d.size() - i); out.insert(out.end(), d.begin() + i, d.begin() + i + m); i += m; }
    }
    return out;
}

// ---------------------------------------------------------------- pálya
struct Rect { int x0, y0, x1, y1; };
struct Portal { int x, y, target; bool bonus = false; int rx = -1, ry = -1; };   // bonus: a b937+2i jelző (átlépés a célpályára); rx,ry: b923+4i újraéledési pont
struct Teleport { int x, y, tx, ty; };
struct WindZone { Rect r; int flags; int idx = 0; };   // idx: a sorszám a DS:b8ed táblában (entitás-kapcsoló)

struct EntityDef {
    int index, type, danger, hp, cur0;    // danger = a +1 bájt (15: minden oldalról öl)
    int x, y, bw, bh;
    struct Sub { int x, y, next, speed, mtype; bool solid; Rect frame; };   // alrekord: útpont, következő index, sebesség, mozgástípus, sprite-téglalap
    std::vector<Sub> subs;
};

constexpr int STRIDE = 78, TILE = 16;

struct Level {
    int number = 0, w = 0, h = 0, world = 0, startX = 0, startY = 0, threshold = 9, time = 18000;   // time: [b8eb] időszámláló (1/30 mp egység, kockánként -1)
    std::vector<uint8_t> cells;      // STRIDE * h * 2 bájt: (oszlop, sor) a DECOR lapon
    std::vector<Portal> portals;
    std::vector<Teleport> teleports;
    std::vector<Rect> goals, hazards;
    std::vector<Rect> noSwitch; std::vector<int> waterIdx; int waterAir = 0;   // waterIdx: a téglalap eredeti sorszáma 0..9 ([522b] indexe); waterAir = [b8ea] (fájl 25429)
    int switchByte = 0; bool dark = false;   // dark: [b920] (fájl 25483) == 1 -> a test színe fele fényerő   // 490f: típusváltás-tiltó felületek (DS 0x74d3 = fájl 7998, 0xb8b7 = 25378, 5-5 db), [b8e9] = fájl 25428
    std::vector<WindZone> wind;
    struct Beam { int idx; Rect r; };   // átváltoztató sugár (DS:0xb817, fájl 25218, 20 db): 0-4 -> 2-es, 5-9 -> 3-as, 10-14 -> 1-es, 15-19 -> 4-es típus
    std::vector<Beam> beams;
    std::vector<EntityDef> ents;
    std::vector<uint8_t> entRaw;     // a 10 nyers entitás-rekord (fájl 8318.., 10 x 0x698 bájt = DS:7613..b803)
    bool avail[5] = {false, false, false, false, false};   // [1..4]: melyik szőrmók-típus érhető el (raw[25198..]: típus4,3,2,1)
    bool ok = false;
};

inline Level loadLevel(const std::string& gameDir, int n) {
    Level L; L.number = n;
    char name[64]; snprintf(name, sizeof name, "/DAT/DATA%02d.BIN", n);
    auto raw = unrle(readFile(gameDir + name));
    if (raw.size() < 25400) return L;
    raw.resize(25518, 0);
    const uint8_t* d = raw.data();
    L.w = le16(d); L.h = le16(d + 2);
    if (L.w < 4 || L.w > STRIDE || L.h < 4 || L.h > 51) return L;
    L.cells.assign(d + 4, d + 4 + 2 * STRIDE * L.h);
    L.world = le16(d + 7960); L.startX = le16(d + 7962); L.startY = le16(d + 7964); L.threshold = d[7966]; if (raw.size() > 25431) L.time = le16(d + 25430);
    for (int i = 0; i < 5; i++) {                      // portálok: 6 bájt
        const uint8_t* p = d + 7968 + i * 6;
        if (sle16(p) == -1) continue;
        L.portals.push_back({sle16(p), sle16(p + 2), le16(p + 4), le16(d + 25506 + 2 * i) != 0, sle16(d + 25486 + 4 * i), sle16(d + 25488 + 4 * i)});
    }
    for (int i = 0; i < 5; i++) {                      // teleportok: 8 bájt
        const uint8_t* p = d + 8038 + i * 8;
        if (sle16(p) == -1) continue;
        L.teleports.push_back({sle16(p), sle16(p + 2), sle16(p + 4), sle16(p + 6)});
    }
    auto rects = [&](int off, int cnt, std::vector<Rect>& out) {
        for (int i = 0; i < cnt; i++) {
            const uint8_t* p = d + off + i * 8;
            if (sle16(p) == -1) continue;
            out.push_back({sle16(p), sle16(p + 2), sle16(p + 4), sle16(p + 6)});
        }
    };
    for (int i = 0; i < 20; i++) { const uint8_t* p = d + 25218 + 8 * i; if (sle16(p) != -1) L.beams.push_back({i, {sle16(p), sle16(p + 2), sle16(p + 4), sle16(p + 6)}}); }
    rects(8118, 5, L.goals); rects(8158, 20, L.hazards); for (int i = 0; i < 10; i++) { const uint8_t* p = d + (i < 5 ? 7998 + 8 * i : 25378 + 8 * (i - 5)); if (sle16(p) != -1) { L.noSwitch.push_back({sle16(p), sle16(p + 2), sle16(p + 4), sle16(p + 6)}); L.waterIdx.push_back(i); } }
    L.switchByte = d[25428]; L.waterAir = d[25429]; L.dark = d[25483] == 1;
    for (int i = 0; i < 5; i++) {                      // szél-zónák: 10 bájt
        const uint8_t* p = d + 25432 + i * 10;
        if (sle16(p) == -1) continue;
        L.wind.push_back({{sle16(p), sle16(p + 2), sle16(p + 4), sle16(p + 6)}, (int)le16(p + 8), i});
    }
    for (int i = 0; i < 4; i++) L.avail[4 - i] = sle16(d + 25198 + 2 * i) == 1;
    L.entRaw.assign(d + 8318, d + 8318 + 10 * 0x698);
    for (int i = 0; i < 10; i++) {                     // entitások: 0x698 bájt
        const uint8_t* r = d + 8318 + i * 0x698;
        if (sle16(r + 0xc) == 0) continue;
        EntityDef e{}; e.index = i; e.type = r[0]; e.danger = r[1]; e.hp = r[8]; e.cur0 = sle16(r + 0x56);
        e.x = sle16(r + 0x48); e.y = sle16(r + 0x4a);
        for (int k = 0; k < 10; k++) {
            const uint8_t* s = r + 0x6c + k * 0x9e;
            EntityDef::Sub u{sle16(s), sle16(s + 2), sle16(s + 4), sle16(s + 6), s[8], s[0xa] == 1, {sle16(s + 0x46), sle16(s + 0x48), sle16(s + 0x4a), sle16(s + 0x4c)}};
            if (u.frame.x1 <= 0) break;
            e.subs.push_back(u);
        }
        if (e.subs.empty()) continue;
        e.bw = e.subs[0].frame.x1 - e.subs[0].frame.x0 + 1; e.bh = e.subs[0].frame.y1 - e.subs[0].frame.y0 + 1;
        L.ents.push_back(std::move(e));
    }
    L.ok = true;
    return L;
}

}  // namespace fury
