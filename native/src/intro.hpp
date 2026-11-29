// Az eredeti bevezető (INTRO.EXE + INTRO.DAT) adatai: tároló, LZSS, filmek (.LMH / .LMO) - NOTES.md 94. fejezet
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "data.hpp"

namespace fury {

// LZSS (Okumura): jelzőbájt LSB-first (1 = nyers bájt, 0 = 2 bájtos hivatkozás), gyűrűpuffer 4096 (kezdő írási hely 4078), hossz = (b1 & 15) + 3
inline std::vector<uint8_t> introUnpack(const uint8_t* src, size_t n, size_t outLen) {
    std::vector<uint8_t> out; out.reserve(outLen);
    std::vector<uint8_t> ring(4096, 0x20); size_t r = 4078, i = 0; unsigned flags = 0;   // az eredeti (f50:797): a gyűrű 0xfee bájtja szóköz (0x20)
    while (out.size() < outLen && i < n) {
        flags >>= 1;
        if (!(flags & 0x100)) { flags = src[i++] | 0xff00; }
        if (flags & 1) {
            if (i >= n) break;
            uint8_t c = src[i++]; out.push_back(c); ring[r] = c; r = (r + 1) & 4095;
        } else {
            if (i + 1 >= n) break;
            unsigned b0 = src[i], b1 = src[i + 1]; i += 2;
            unsigned pos = b0 | ((b1 & 0xf0) << 4), len = (b1 & 15) + 3;
            for (unsigned k = 0; k < len && out.size() < outLen; k++) { uint8_t c = ring[(pos + k) & 4095]; out.push_back(c); ring[r] = c; r = (r + 1) & 4095; }
        }
    }
    return out;
}

// INTRO.DAT: rekord = név (12 bájt) + jelző + u32 kibontott + u32 tömörített méret + módbájt (0 LZSS, 1 nyers) + adat; az első rekord a 2. bájttól
struct IntroDat {
    struct Ent { std::string name; uint32_t unp = 0, pack = 0, off = 0; int method = 0; };
    std::vector<uint8_t> raw; std::vector<Ent> ents;
    static bool nameAt(const std::vector<uint8_t>& d, size_t p, std::string* out = nullptr) {
        size_t i = p, a = 0; while (i < d.size() && a < 8 && ((d[i] >= 'A' && d[i] <= 'Z') || (d[i] >= '0' && d[i] <= '9') || d[i] == '_')) { i++; a++; }
        if (a == 0 || i + 4 > d.size() || d[i] != '.') return false;
        for (int k = 1; k <= 3; k++) if (d[i + k] < 'A' || d[i + k] > 'Z') return false;
        if (out) out->assign((const char*)&d[p], i + 4 - p);
        return true;
    }
    bool load(const std::string& path) {
        raw = readFile(path); ents.clear(); if (raw.size() < 64) return false;
        size_t pos = 2;
        while (pos + 20 < raw.size()) {
            std::string nm; if (!nameAt(raw, pos, &nm)) break;
            size_t q = pos + 12; bool ok = false;
            for (int hdr = 1; hdr <= 3 && !ok; hdr++) {
                if (q + hdr + 8 > raw.size()) break;
                uint32_t ul, pl; memcpy(&ul, &raw[q + hdr], 4); memcpy(&pl, &raw[q + hdr + 4], 4);
                size_t ds = q + hdr + 8 + 1, nx = ds + pl;
                if (nx <= raw.size() && (nx >= raw.size() || nameAt(raw, nx))) { Ent e; e.name = nm; e.unp = ul; e.pack = pl; e.off = (uint32_t)ds; e.method = raw[ds - 1]; ents.push_back(e); pos = nx; ok = true; }
            }
            if (!ok) break;
        }
        return !ents.empty();
    }
    std::vector<uint8_t> get(const std::string& name) const {
        for (auto& e : ents) if (e.name == name) {
            if (e.method == 0) return introUnpack(&raw[e.off], e.pack, e.unp);
            return std::vector<uint8_t>(raw.begin() + e.off, raw.begin() + e.off + e.pack);
        }
        return {};
    }
};

// film: .LMH (u16 képkockaszám, u16 szélesség, u16 magasság, u16 0, (n-1) db u32 eltolás) + .LMO (képkockák); a dekódolás a képernyő-pufferbe történik
struct IntroMovie {
    int n = 0, w = 0, h = 0; std::vector<uint8_t> lmo; std::vector<uint32_t> offs;
    bool load(const IntroDat& d, const std::string& base) {
        auto hh = d.get(base + ".LMH"); lmo = d.get(base + ".LMO");
        if (hh.size() < 10 || lmo.empty()) return false;
        uint16_t c, W, H; memcpy(&c, &hh[0], 2); memcpy(&W, &hh[2], 2); memcpy(&H, &hh[4], 2);
        n = c; w = W; h = H; offs.assign(1, 0);
        for (int i = 0; i + 1 < n && 10 + 4 * i + 4 <= (int)hh.size(); i++) { uint32_t o; memcpy(&o, &hh[10 + 4 * i], 4); offs.push_back(o); }
        offs.push_back((uint32_t)lmo.size());
        return (int)offs.size() == n + 1;
    }
    // a k. képkocka a bufferre (w*h bájt); a különbség-kép a buffer jelenlegi tartalmán dolgozik (az eredeti 153a0 rutinja)
    void decode(int k, uint8_t* buf) const {
        if (k < 0 || k >= n) return;
        const uint8_t* f = &lmo[offs[k]]; size_t len = offs[k + 1] - offs[k], total = (size_t)w * h;
        if (len == 0) return;
        int t = f[0];
        if (t == 0x10) { auto o = introUnpack(f + 3, len - 3, total); memcpy(buf, o.data(), std::min(total, o.size())); }
        else if (t == 0) memcpy(buf, f + 3, std::min(total, len - 3));
        else if (t == 1) {
            const uint8_t* p = f + 3; size_t pl = len - 3, i = 0, pos = 0; bool flag = false;
            while (pos < total && i < pl) {
                int b0 = p[i], b1 = i + 1 < pl ? p[i + 1] : 0, nn = b0 & 0x3f; i++;
                if (flag) { flag = false; pos += nn; }
                else if (b0 & 0x80) pos += nn;
                else if (b0 & 0x40) { if (pos < total) buf[pos] = (uint8_t)(nn + (b1 & 0xc0)); pos++; flag = true; }
                else { for (int j = 0; j < nn && i < pl && pos < total; j++) buf[pos++] = p[i++]; }
            }
        }
    }
};

}  // namespace fury
