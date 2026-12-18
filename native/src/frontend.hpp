// Fury of the Furries - az eredeti menü- és átvezető képernyők (FURY.EXE 89fa szegmens) hű átirata
// Az eredeti blokkoló, VGA-visszafutásonként (70 Hz) lépő kódját blokkoló függvényekként követjük: minden vsync() egy visszafutás.
#pragma once
#include <SDL.h>
#include "data.hpp"
#include "audio.hpp"
#include "map_tab.hpp"
#include "video.hpp"
#include "intro.hpp"
#include <map>
#include <string>
#include <vector>
#include <functional>
#include <cstring>

namespace fury {

// DAT\GAMEDAT.BIN (1000:1d46 olvasás, 1dfe írás): 10 szó a DS:20e2-től, bájtonként írás: ror 2 ^ 0xe9, olvasás: ^ 0xe9, rol 2
struct Save {
    int slot = 0, prog[4] = {0, 0, 0, 0}, soundOff = 0, musicFun = 0, menuCur = 0, restartCur = 0, epi = 0;
    void load(const std::string& path) {
        auto d = readFile(path); if (d.size() < 20) return;   // hiányzik: a DS:20f6 alapértékei (csupa 0)
        int w[10];
        for (int i = 0; i < 10; i++) { uint8_t b[2]; for (int k = 0; k < 2; k++) { uint8_t x = d[2 * i + k] ^ 0xe9; b[k] = (uint8_t)((x << 2) | (x >> 6)); } w[i] = b[0] | (b[1] << 8); }
        slot = w[0] <= 3 ? w[0] : 0;                                  // 1d7a.. tartomány-ellenőrzések
        for (int i = 0; i < 4; i++) prog[i] = w[1 + i] <= 0x52 ? w[1 + i] : 0;
        soundOff = w[5] <= 1 ? w[5] : 1; musicFun = w[6] <= 1 ? w[6] : 0;
        menuCur = w[7] <= 7 ? w[7] : 0; restartCur = w[8] <= 4 ? w[8] : 4; epi = w[9] <= 1 ? w[9] : 0;
    }
    void store(const std::string& path) const {
        int w[10] = {slot, prog[0], prog[1], prog[2], prog[3], soundOff, musicFun, menuCur, restartCur, epi};
        if (path.empty()) return; FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
        for (int i = 0; i < 10; i++) for (int k = 0; k < 2; k++) { uint8_t b = (uint8_t)(w[i] >> (8 * k)); b = (uint8_t)((b >> 2) | (b << 6)); fputc(b ^ 0xe9, f); }
        fclose(f);
    }
};

// DAT\MESSAGES.xxx: a "txxt<key>" line, then the text(s) line by line (CR LF); an empty line or the next txxt ends the list.
// The English file is always the base; what the game shows goes through T() (lang/game/<code>.txt, "English => translation"). For the
// languages the original had (de, fr, es, it) a line without a translation comes from the original MESSAGES.DEU / FRA / ESP / ITA.
inline std::string cp437ToUtf8(const std::string& in) {
    static const uint16_t hi[128] = {0xC7,0xFC,0xE9,0xE2,0xE4,0xE0,0xE5,0xE7,0xEA,0xEB,0xE8,0xEF,0xEE,0xEC,0xC4,0xC5,0xC9,0xE6,0xC6,0xF4,0xF6,0xF2,0xFB,0xF9,0xFF,0xD6,0xDC,0xA2,0xA3,0xA5,0x20A7,0x192,
        0xE1,0xED,0xF3,0xFA,0xF1,0xD1,0xAA,0xBA,0xBF,0x2310,0xAC,0xBD,0xBC,0xA1,0xAB,0xBB};
    std::string o;
    for (unsigned char c : in) {
        uint32_t u = c < 0x80 ? c : (c - 0x80 < 48 ? hi[c - 0x80] : '?');
        if (u < 0x80) o += (char)u; else if (u < 0x800) { o += (char)(0xC0 | (u >> 6)); o += (char)(0x80 | (u & 63)); }
        else { o += (char)(0xE0 | (u >> 12)); o += (char)(0x80 | ((u >> 6) & 63)); o += (char)(0x80 | (u & 63)); }
    }
    return o;
}
struct Messages {
    struct Raw {
        std::string s;
        size_t at(const std::string& key) const { size_t p = s.find(key); return p == std::string::npos ? p : p + key.size() + 2; }   // 2105: the first occurrence, + CR LF
        std::string lineAt(size_t p) const { if (p == std::string::npos || p >= s.size()) return ""; size_t e = s.find('\r', p); return s.substr(p, e == std::string::npos ? std::string::npos : e - p); }
        // 1f7e/2013: the n-th item of the list; at the end of the list (empty line or "txxt") it counts on from its start
        std::string item(const std::string& key, unsigned n) const {
            size_t st = at(key); if (st == std::string::npos) return ""; size_t p = st;
            while (n > 0) {
                size_t e = s.find('\r', p); if (e == std::string::npos) return ""; p = e + 2; n--;
                if (p >= s.size() || s[p] == '\r' || !s.compare(p, 4, "txxt")) p = st;
            }
            return lineAt(p);
        }
    } eng, orig;
    void load(const std::string& dir, const std::string& lang) {
        auto d = readFile(dir + "/DAT/MESSAGES.ENG"); eng.s.assign(d.begin(), d.end()); orig.s.clear();
        const char* ext = lang == "de" ? "DEU" : lang == "fr" ? "FRA" : lang == "es" ? "ESP" : lang == "it" ? "ITA" : nullptr;
        if (ext) { auto o = readFile(dir + "/DAT/MESSAGES." + ext); orig.s.assign(o.begin(), o.end()); }
    }
    // the language files are trimmed: the spaces around a line (menu alignment) are looked up without them and put back
    std::string tr(const std::string& en, const std::string& fallback) const {
        size_t a = en.find_first_not_of(' '), b = en.find_last_not_of(' ');
        if (a == std::string::npos) return en;
        std::string core = en.substr(a, b - a + 1); const char* t = T(core.c_str());
        if (!strcmp(t, core.c_str()) && !fallback.empty()) return cp437ToUtf8(fallback);
        return en.substr(0, a) + t + en.substr(b + 1);
    }
    std::string line(const std::string& key) const { return tr(eng.lineAt(eng.at(key)), orig.s.empty() ? "" : orig.lineAt(orig.at(key))); }
    std::string item(const std::string& key, unsigned n) const { return tr(eng.item(key, n), orig.s.empty() ? "" : orig.item(key, n)); }
};

// one letter of a UTF-8 text: the plain letter of the game's font (case kept) and the mark over it
// (1 acute, 2 grave, 3 two dots, 4 double acute, 5 circumflex, 6 tilde, 7 ring, 8 cedilla)
inline int fontLetter(const char*& s, int& mark) {
    static const char base[] = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTS";
    static const int marks[32] = {2, 1, 5, 6, 3, 7, 0, 8, 2, 1, 5, 3, 2, 1, 5, 3, 0, 6, 2, 1, 5, 6, 3, 0, 0, 2, 1, 5, 3, 1, 0, 0};
    unsigned c = (unsigned char)*s++; mark = 0;
    if (c < 0x80) return (int)c;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; c &= 0x3F >> more;
    while (more-- && (*s & 0xC0) == 0x80) c = c << 6 | (unsigned)(*s++ & 0x3F);
    if (c == 0x150 || c == 0x151) { mark = 4; return c == 0x150 ? 'O' : 'o'; }
    if (c == 0x170 || c == 0x171) { mark = 4; return c == 0x170 ? 'U' : 'u'; }
    if (c == 0xDF) return 's';
    bool lower = c >= 0xE0 && c <= 0xFE; if (lower) c -= 0x20;
    if (c >= 0xC0 && c < 0xE0) { mark = marks[c - 0xC0]; int b = base[c - 0xC0]; return lower && b >= 'A' && b <= 'Z' ? b + 32 : b; }
    return '?';
}
inline int textLength(const std::string& t) { int n = 0, m; for (const char* p = t.c_str(); *p;) { fontLetter(p, m); n++; } return n; }

struct Front {
    static const int W = 320, H = 200;
    std::string dir; Audio* audio = nullptr; Video* video = nullptr; Pad* pad = nullptr; Settings* cfg = nullptr;
    Save save; std::string savePath; Messages msg;
    uint8_t fb[W * H] = {}, bg[W * H] = {};   // a látható lap ([5135]=0) és a háttér-lap (0x9600, a mutató alóli visszaállításhoz)
    Image buf;                                // a 0x5092 puffer: az utoljára betöltött kép (képpontok + paletta a fa00-n)
    uint8_t dac[256][3] = {};                 // a VGA DAC-ba írt, már fényerővel szorzott 6 bites paletta
    bool escPressed = false;   // az Esc / Start lenyomva (a bevezető megszakítása)
    bool quit = false, anyKey = false, escQuits = true;        // anyKey = [140d] (bármely billentyű leütve, a kód törli)
    bool kUp = false, kDown = false, kLeft = false, kRight = false, kFire = false, kLevel = false, kBack = false;   // kLevel: L, kBack: Backspace (a natív pályaválasztóhoz)
    int pickLevel = -1;   // a pályaválasztó eredménye (pályaindex = DATA szám - 1), -1 = nincs   // [1f95], [1f97], [1f91], [1f93], [26e8]
    // ablak nélküli teszt: a vsync-számláló adott értékénél képmentés és kilépés; FURY_KEYS="vsync:kulcs,..." (u d l r f k = bármely)
    const char* shotPath = nullptr; long shotAt = -1, vs = 0; std::vector<std::pair<long, char>> script; size_t scriptPos = 0;
    long holdUntil[7] = {0, 0, 0, 0, 0, 0, 0};

    // ---- alap
    void loadBuf(const char* name) { buf = loadILBM(dir + "/PIC/" + name); if (buf.w < W || buf.h < H) { Image b; b.w = W; b.h = H; b.px.assign(W * H, 0); for (int y = 0; y < std::min(H, buf.h); y++) for (int x = 0; x < std::min(W, buf.w); x++) b.px[y * W + x] = buf.at(x, y); memcpy(b.pal, buf.pal, sizeof b.pal); buf = b; } }
    uint8_t bufAt(int x, int y) const { return (x >= 0 && y >= 0 && x < buf.w && y < buf.h) ? buf.px[y * buf.w + x] : 0; }
    void bufToPage(uint8_t* page) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) page[y * W + x] = bufAt(x, y); }   // 33ba
    void clearPage() { memset(fb, 0, sizeof fb); }   // 3396
    void blit(int sx, int sy, int dx, int dy, int w, int h) {   // 31eb: a pufferből a lapra, 0 = átlátszó
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t c = bufAt(sx + x, sy + y); int X = dx + x, Y = dy + y; if (c && X >= 0 && Y >= 0 && X < W && Y < H) fb[Y * W + X] = c; }
    }
    void restore(int x, int y, int w, int h) { for (int yy = y; yy < y + h && yy < H; yy++) for (int xx = x; xx < x + w && xx < W; xx++) if (xx >= 0 && yy >= 0) fb[yy * W + xx] = bg[yy * W + xx]; }   // 315d
    void setBright(int bl) { for (int i = 0; i < 256; i++) for (int k = 0; k < 3; k++) dac[i][k] = (uint8_t)std::min(63, ((buf.pal[i][k] >> 2) * bl) >> 6); }
    const uint8_t* disp = nullptr;   // ha nem null: ezt a lapot mutatja (a világtérkép kettős pufferelése)
    void present() {
        static uint32_t px[W * H];
        for (int i = 0; i < W * H; i++) { const uint8_t* c = dac[(disp ? disp : fb)[i]]; px[i] = 0xFF000000u | ((c[0] * 255 / 63) << 16) | ((c[1] * 255 / 63) << 8) | (c[2] * 255 / 63); }
        video->present(px);
        if (shotPath && vs >= shotAt) {
            FILE* f = fopen(shotPath, "wb"); if (f) { fprintf(f, "P6\n%d %d\n255\n", W, H); for (int i = 0; i < W * H; i++) { fputc((px[i] >> 16) & 255, f); fputc((px[i] >> 8) & 255, f); fputc(px[i] & 255, f); } fclose(f); }
            quit = true;
        }
    }
    // 35be: egy visszafutás (70 Hz) + a bemenet frissítése (1000:4302)
    double nextT = 0;
    void vsync() {
        if (quit) return;
        vs++;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) quit = true;
            normKey(ev);
            if (video && settingEvent(*video, ev)) continue;   // the drop-down settings menu (Android)
            if (ev.type == SDL_FINGERDOWN) anyKey = true;
            if (pad) { pad->handle(ev); if (ev.type == SDL_CONTROLLERBUTTONDOWN) { anyKey = true; if (pad->is(P_MENU, ev.cbutton.button) || pad->is(P_BACK, ev.cbutton.button)) escPressed = true; } }   // the menu and back buttons: Esc
            if (ev.type == SDL_KEYDOWN && !ev.key.repeat && ev.key.keysym.sym == SDLK_ESCAPE) escPressed = true;
            if (video && video->key(ev)) continue;
            if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
                if (ev.key.keysym.sym == SDLK_m) { if (audio) { audio->enabled = !audio->enabled; if (cfg) cfg->set("sound", audio->enabled); osd_show(T(audio->enabled ? "Sound on" : "Sound off")); } }
                else if (ev.key.keysym.sym == SDLK_ESCAPE && !shotPath && escQuits) quit = true;   // kényelmi kilépés a bevezetőből/menüből (az eredetiben nincs)
                else anyKey = true;
            }
        }
        if (!shotPath) {
            const Uint8* k = SDL_GetKeyboardState(nullptr);
            kUp = k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]; kDown = k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S];
            kLeft = k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]; kRight = k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D];
            kFire = k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_F] || k[SDL_SCANCODE_KP_ENTER];
            kLevel = k[SDL_SCANCODE_L]; kBack = k[SDL_SCANCODE_BACKSPACE];
            if (cfg) { kUp |= cfg->bound(K_JUMP, k); kDown |= cfg->bound(K_DOWN, k); kLeft |= cfg->bound(K_LEFT, k); kRight |= cfg->bound(K_RIGHT, k); kFire |= cfg->bound(K_FIRE, k); }   // the keys set in the launcher too
            if (pad) { pad->poll(); kUp |= pad->up; kDown |= pad->down; kLeft |= pad->left; kRight |= pad->right; kFire |= pad->a || pad->fire; kBack |= pad->b; kLevel |= pad->y; }
            if (cfg && !cfg->levelSelect) kLevel = false;   // the level select (L) is an addition: off in the original settings
        } else {
            while (scriptPos < script.size() && script[scriptPos].first <= vs) {
                const char* keys = "udlrfLb"; const char* p = strchr(keys, script[scriptPos].second);
                if (p) holdUntil[p - keys] = vs + 3;
                anyKey = true; scriptPos++;
            }
            kUp = vs < holdUntil[0]; kDown = vs < holdUntil[1]; kLeft = vs < holdUntil[2]; kRight = vs < holdUntil[3]; kFire = vs < holdUntil[4]; kLevel = vs < holdUntil[5]; kBack = vs < holdUntil[6];
        }
        present();
        if (!shotPath) {   // 70 Hz ütemezés
            double now = SDL_GetTicks();
            if (nextT < now - 100) nextT = now;
            nextT += 1000.0 / 70.0;
            if (nextT > now) SDL_Delay((Uint32)(nextT - now));
        }
    }
    // 2d70 / 2df1: 64 lépéses fel-/lehalványítás, lépésenként egy visszafutás
    void fadeIn() { for (int bl = 1; bl <= 64 && !quit; bl++) { setBright(bl); vsync(); } }
    void fadeOut(int from = 0x3f) { for (int bl = from; bl >= 0 && !quit; bl--) { setBright(bl); vsync(); } }
    // n visszafutásig vár; billentyűre ([140d]) igazzal tér vissza
    bool waitKey(int n) { anyKey = false; for (int i = 0; i < n && !quit; i++) { vsync(); if (anyKey) return true; } return false; }

    // ---- szöveg
    static int glyph(unsigned char c) {   // DS:0x175 tábla
        if (c >= 'a' && c <= 'z') return c - 'a'; if (c >= 'A' && c <= 'Z') return 32 + c - 'A'; if (c >= '0' && c <= '9') return 64 + c - '0';
        switch (c) { case ' ': return 58; case '!': return 30; case ',': return 27; case '.': return 28; case ':': return 29; case '?': return 31; }
        return (c >= 130 && c <= 155) ? 32 : 26;
    }
    // 1d26: 10x10-es betűk a pufferből (FONT.LBM), soronként középre ((32 - hossz) * 5), '|' = új sor: az első sor 9-cel feljebb, soronként +14
    void bigText(int y, const std::string& t) {
        bool multi = t.find('|') != std::string::npos; if (multi) y -= 9;
        size_t p = 0;
        while (true) {
            size_t e = t.find('|', p); std::string ln = t.substr(p, e == std::string::npos ? std::string::npos : e - p);
            int x = (32 - textLength(ln)) * 5;
            for (const char* c = ln.c_str(); *c;) {
                int mark, ch = fontLetter(c, mark), g = glyph((unsigned char)ch);
                blit((g % 32) * 10, (g / 32) * 10, x, y, 10, 10);
                if (mark) accent(g, mark, x, y);
                x += 10;
            }
            if (e == std::string::npos) break; p = e + 1; y += 14;
        }
    }
    // the marks of accented letters (the game's font has none): a few pixels over the letter, in the letter's own brightest colour
    void accent(int g, int mark, int x, int y) {
        uint8_t col = 0; int best = -1;
        for (int yy = 0; yy < 10; yy++) for (int xx = 0; xx < 10; xx++) { uint8_t c = bufAt((g % 32) * 10 + xx, (g / 32) * 10 + yy); if (!c) continue; int l = buf.pal[c][0] + buf.pal[c][1] + buf.pal[c][2]; if (l > best) { best = l; col = c; } }
        if (!col) return;
        static const signed char M[9][8][2] = {{{0}}, {{5, -2}, {6, -2}, {6, -3}, {7, -3}}, {{4, -2}, {5, -2}, {3, -3}, {4, -3}}, {{3, -2}, {4, -2}, {6, -2}, {7, -2}},
            {{3, -2}, {4, -2}, {4, -3}, {5, -3}, {6, -2}, {7, -2}, {7, -3}, {8, -3}}, {{3, -2}, {4, -3}, {5, -3}, {6, -2}}, {{3, -2}, {4, -3}, {5, -2}, {6, -3}},
            {{4, -3}, {5, -3}, {4, -2}, {5, -2}}, {{4, 10}, {5, 10}, {5, 11}}};
        for (auto& d : M[mark]) { if (!d[0] && !d[1]) continue; int X = x + d[0], Y = y + d[1]; if (X >= 0 && X < W && Y >= 0 && Y < H) fb[Y * W + X] = col; }
    }
    // 1b3b / 1c21: 5x6-os betűk a LAP 97. sorából (x = (c - 0x40) * 5 + 0x2f, szóköz = 0x1b), átlátszatlanul; '|' = új sor (+6)
    void smallText(int x0, int y, const std::string& t, bool right) {
        size_t p = 0;
        while (true) {
            size_t e = t.find('|', p); std::string ln = t.substr(p, e == std::string::npos ? std::string::npos : e - p);
            int x = right ? x0 - textLength(ln) * 5 : x0;
            for (const char* cp = ln.c_str(); *cp;) {
                int mark, c = fontLetter(cp, mark); if (c >= 'a' && c <= 'z') c -= 32;   // capitals only; the marks are left out at this size
                int g = c == ' ' ? 0x1b : c - 0x40; int sx = g * 5 + 0x2f;
                for (int yy = 0; yy < 6; yy++) for (int xx = 0; xx < 5; xx++) { int X = x + xx, Y = y + yy, SX = sx + xx, SY = 97 + yy;
                    if (X >= 0 && X < W && Y >= 0 && Y < H && SX >= 0 && SX < W) fb[Y * W + X] = fb[SY * W + SX]; }
                x += 5;
            }
            if (e == std::string::npos) break; p = e + 1; y += 6;
        }
    }
    std::string gameLanguage() const {   // fury.ini language= ; empty / "system": the language whose files are in use, else the system's
        std::string c = cfg ? cfg->language : ""; if (!c.empty() && c != "system") return c;
        c = lang_current(); return c != "en" ? c : std::string(lang_system());
    }
    void loadMessages() { msg.load(dir, gameLanguage()); }   // 2120: the original chose the language with LANG.EXE ([145])

    // ---- bevezető (1000:049a..04ea)
    // 12af: TINIES + ZOOM logó-animáció; 1242: KALISTO; 1457: MADEBY. Gombnyomásra ([15d]=0) a többi kimarad.
    bool intro() {   // igaz: volt gombnyomás (menü jön); hamis: lejátszódott (az eredetiben demó jönne)
        loadBuf("TINIES.LBM"); bufToPage(fb);
        loadBuf("ZOOM.LBM");
        fadeIn(); vsync();
        static const int Z[4][4] = {{0, 0, 0x60, 0x10}, {0x84, 0, 0x60, 0x10}, {0, 0x48, 0x60, 0x10}, {0x84, 0x48, 0x64, 0x0c}};
        for (int i = 0; i < 4 && !quit; i++) { blit(Z[i][0], Z[i][1], Z[i][2], Z[i][3], 0x84, 0x48); for (int k = 0; k < (i < 3 ? 5 : 1); k++) vsync(); }
        bool key = waitKey(0x258); fadeOut(); if (key || quit) return true;
        loadBuf("KALISTO.LBM"); bufToPage(fb); fadeIn();
        key = waitKey(0x258); fadeOut(); if (key || quit) return true;
        loadBuf("MADEBY.LBM"); bufToPage(fb); loadMessages();
        static const char* L[5] = {"txxtkarl", "txxtcyrille", "txxteric", "txxtfrank", "txxtjmr"}; static const int LY[5] = {0x1c, 0x4f, 0x70, 0x8c, 0xb8};
        static const char* R[5] = {"txxtolivier", "txxtlionel", "txxtfred", "txxtilestpd", "txxtvonwloch"}; static const int RY[5] = {0x26, 0x49, 0x71, 0x95, 0xb8};
        for (int i = 0; i < 5; i++) smallText(0x45, LY[i], msg.line(L[i]), false);
        for (int i = 0; i < 5; i++) smallText(0xf7, RY[i], msg.line(R[i]), true);
        smallText(0x34, 0x61, std::string(26, ' '), false);   // a betűsor eltüntetése a képről
        fadeIn(); key = waitKey(0x4b0); fadeOut();
        return key || quit;
    }

    // ---- főmenü (89fa:06e5)
    std::string gameLine(const char* key, int slot) { return msg.line(key) + " " + msg.item("txxt***l***", save.prog[slot]); }   // 17a5: "Game A:" + a pálya neve
    void marker(int y) { blit(0, 0x20, 0, y, 0x38, 0x30); }                    // 1211 / 11e0: a mutató szőrmók (FONT.LBM (0,32), 56x48)
    void clearMarkerCol() { for (int y = 0; y < H; y++) memset(fb + y * W, 0, 56); }   // 3372
    // eredmény: 0..3 = a választott játékhely; -1 = időtúllépés (vissza a bevezetőre); -2 = kilépés
    int menu() {
        static const char* SLOT[4] = {"txxtjeua", "txxtjeub", "txxtjeuc", "txxtjeud"};
        static const int MY[8] = {25, 40, 55, 70, 105, 125, 140, 155}, RY[5] = {55, 70, 85, 100, 130};
    main_menu:
        clearPage(); loadBuf("FONT.LBM"); loadMessages();
        bigText(0x14, msg.line("txxtrejouer"));
        for (int i = 0; i < 4; i++) bigText(0x28 + 15 * i, gameLine(SLOT[i], i));
        bigText(0x78, msg.line("txxtnouvelle")); bigText(0x8c, msg.line("txxtsons")); bigText(0x9b, msg.line("txxtmusique"));
        int& cur = save.menuCur; if (cur > 6) cur = 6;   // a 7. (rejtett) pont csak [16a] >= 10 esetén létezik: normál játékban soha
        if (!cfg || cfg->levelSelect) bigText(0xb4, T("l  level select"));   // an addition of the port (not in the original), switched off in the launcher
        marker(MY[cur]); fadeIn();
        for (int t = 0x1c20; !quit; ) {
            anyKey = false; vsync();
            if (kLevel) { while (kLevel && !quit) vsync(); fadeOut(); int r = levelSelect(); if (r >= 0) { save.slot = cur < 4 ? cur : 0; pickLevel = r; return save.slot; } goto main_menu; }
            if (kDown) { if (cur < 6) { cur++; clearMarkerCol(); marker(MY[cur]); while (kDown && !quit) vsync(); } }
            else if (kUp) { if (cur > 0) { cur--; clearMarkerCol(); marker(MY[cur]); while (kUp && !quit) vsync(); } }
            else if (kFire) {
                if (cur == 5 || cur == 6) { int r = optionScreen(cur == 5); if (r < 0) return r == -2 ? -2 : (fadeOut(), -1); goto main_menu; }
                if (cur == 4) goto restart_menu;
                save.slot = cur; fadeOut(); return cur;
            }
            if (--t <= 0) { fadeOut(); return -1; }
        }
        return -2;
    restart_menu: {   // 08c4: "Restart game:" - a választott hely nullázása és indítás
        fadeOut(); clearPage(); loadBuf("FONT.LBM"); loadMessages();
        bigText(0x32, msg.line("txxteffacer"));
        for (int i = 0; i < 4; i++) bigText(0x46 + 15 * i, gameLine(SLOT[i], i));
        bigText(0x91, msg.line("txxtretour"));
        int& c2 = save.restartCur; marker(RY[c2]); fadeIn();
        for (int t = 0x1c20; !quit; ) {
            vsync();
            if (kDown) { if (c2 < 4) { c2++; clearMarkerCol(); marker(RY[c2]); while (kDown && !quit) vsync(); } }
            else if (kUp) { if (c2 > 0) { c2--; clearMarkerCol(); marker(RY[c2]); while (kUp && !quit) vsync(); } }
            else if (kFire) {
                if (c2 == 4) { fadeOut(); goto main_menu; }
                save.slot = c2; save.prog[c2] = 0;
                int y = 0x46 + 15 * c2; for (int yy = y; yy < y + 15; yy++) memset(fb + yy * W + 56, 0, W - 56);   // 09cc..: a sor törlése és újraírása
                bigText(y, gameLine(SLOT[c2], c2));
                fadeOut(); return c2;
            }
            if (--t <= 0) { fadeOut(); return -1; }
        }
        return -2; }
    }
    // natív pályaválasztó: BALRA/JOBBRA +-1, FEL/LE +-5, TŰZ/ENTER indít, Backspace vissza. Pályaindex 0..0x50 (a világtérképes fő pályák)
    // ---- AZ EREDETI BEVEZETŐ (INTRO.EXE + INTRO.DAT, NOTES.md 94. fejezet): Kalisto-logó, majd a 7 film. Igaz, ha lejátszotta (vagy megszakították); hamis, ha nincs INTRO.DAT
    double nowMs() const { return shotPath ? vs * 1000.0 / 70.0 : (double)SDL_GetTicks(); }
    bool originalIntro(const std::string& path) {
        IntroDat dat; if (!dat.load(path)) return false;
        bool oldEsc = escQuits; escQuits = false; escPressed = false; anyKey = false;
        auto pam = [&](const std::string& n) { auto v = dat.get(n); v.resize(768); return v; };
        auto fadeTo = [&](const uint8_t* tgt, int ms, bool music = false) {   // 72c:11eb: lineáris paletta-áttűnés ms alatt (tgt == null: feketébe)
            uint8_t from[256][3]; memcpy(from, dac, sizeof from); double t0 = nowMs();
            for (;;) {
                double t = ms > 0 ? std::min(1.0, (nowMs() - t0) / ms) : 1.0;
                for (int i = 0; i < 256; i++) for (int k = 0; k < 3; k++) { int tv = tgt ? tgt[i * 3 + k] : 0; dac[i][k] = (uint8_t)std::lround(from[i][k] + (tv - from[i][k]) * t); }
                if (music && audio) audio->musicGain = (float)(1.0 - t);
                if (t >= 1.0 || quit) break;
                vsync();
            }
        };
        double ref = nowMs(); int period = 50;
        auto setFps = [&](int fps) { period = 1000 / fps; ref = nowMs(); };   // c9a:731
        auto framePace = [&]() { while (nowMs() - ref < period && !quit) vsync(); ref = nowMs(); };   // c9a:752
        auto waitMs = [&](int ms, bool anyAborts) { double t0 = nowMs(); anyKey = false; while (nowMs() - t0 < ms && !quit && !escPressed && !(anyAborts && anyKey)) vsync(); };
        auto addSnd = [&](const std::vector<uint8_t>& b) -> const Sample* {   // SND: u32 méret (BE), u16 frekvencia (BE), u16, majd a minta (AIFF vagy nyers előjeles 8 bites PCM)
            if (b.size() < 12) return nullptr;
            size_t n = ((size_t)b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3]; double rate = (b[4] << 8) | b[5]; n = std::min(n, b.size() - 8);
            if (n >= 12 && !memcmp(&b[8], "FORM", 4)) return audio->addSample(std::vector<uint8_t>(b.begin() + 8, b.begin() + 8 + n));
            return audio->addRaw(&b[8], n, rate > 1000 ? rate : 11127);
        };
        std::map<std::string, const Sample*> snd;
        if (audio) for (auto& e : dat.ents) if (e.name.size() > 4 && e.name.compare(e.name.size() - 4, 4, ".SND") == 0) { auto sm = addSnd(dat.get(e.name)); snd[e.name.substr(0, e.name.size() - 4)] = sm; if (getenv("FURY_DEBUG")) fprintf(stderr, "intro hang %s: %s %zu minta, %.0f Hz\n", e.name.c_str(), sm ? "ok" : "HIBA", sm ? sm->pcm.size() : (size_t)0, sm ? sm->rate : 0.0); }
        auto play = [&](const std::string& n) { if (audio && snd.count(n)) audio->playSample(snd[n]); };
        struct Ev { int frame, idx; };
        struct Scene { const char* mv; int fps; std::vector<const char*> sounds; std::vector<Ev> ev; };
        // DS:0x94 / 0x2c4 táblák a kibontott INTRO.EXE-ből (3388: a képkockaszám egyezésekor a hang lejátszása)
        const Scene scenes[6] = {
            {"MINTRO2", 20, {"ATMO", "VAISSEAU"}, {{1, 1}, {79, 0}}},
            {"MINTRO3", 20, {"PRECRASH", "CRASH", "GROGN", "GROGN2", "PAFORT", "PAMOYEN"}, {{1, 0}, {25, 1}, {110, 2}, {140, 3}, {160, 2}, {80, 4}, {90, 5}, {100, 4}}},
            {"MINTRO4", 15, {"BIP", "TINY", "TINY2", "TINY3"}, {{12, 0}, {32, 0}, {53, 0}, {73, 0}, {15, 1}, {22, 3}, {45, 2}, {60, 3}}},
            {"MINTRO5", 15, {"TINY4", "TINY5", "TINY6", "GRAT", "GRAT2"}, {{5, 0}, {25, 1}, {58, 2}, {31, 3}, {47, 3}, {36, 4}, {54, 4}}},
            {"MINTRO6", 15, {"TINYBYE", "PAFORT", "PAMOYEN"}, {{15, 0}, {44, 0}, {31, 1}, {35, 1}, {39, 1}, {43, 1}, {28, 2}, {32, 2}, {37, 2}, {41, 2}}},
            {"MINTRO7", 3, {"BAD", "BAYON", "BAD2", "BAD3"}, {{2, 1}, {4, 0}, {7, 2}, {9, 3}}}};
        auto events = [&](const Scene& sc, int frame) { for (auto& e : sc.ev) if (e.frame == frame) play(sc.sounds[e.idx]); };
        memset(dac, 0, sizeof dac); memset(fb, 0, sizeof fb); disp = nullptr;
        if (audio) audio->musicMem("INTRO.KMD", dat.get("INTRO.KMD"));   // 476:109
        bool esc = false;
        // 1. Kalisto-logó: KALISTO.IMM + a két csík-film (MOVIELO: betűk, MOVIELI: csillogás, átlátszó 0-s szín), a képernyő alján (y = 160)
        {
            auto im = dat.get("KALISTO.IMM"); auto pal = pam("KALISTO.PAM");
            if (im.size() >= 9 + 64000) memcpy(fb, &im[9], 64000);
            fadeTo(pal.data(), 500); play("KAL");
            IntroMovie lo, li; lo.load(dat, "MOVIELO"); li.load(dat, "MOVIELI");
            std::vector<uint8_t> sl(320 * 48, 0), si(320 * 48, 0);
            auto blit = [&](const std::vector<uint8_t>& st, bool transp) { for (int y = 0; y < 48 && 160 + y < H; y++) for (int x = 0; x < W; x++) { uint8_t c = st[y * 320 + x]; if (transp && c == 0) continue; fb[(160 + y) * W + x] = c; } };
            setFps(20);
            for (int k = 0; k < lo.n && !esc && !quit; k++) { if (escPressed) { esc = true; break; } lo.decode(k, sl.data()); blit(sl, false); framePace(); }
            setFps(15);
            for (int k = 0; k < li.n && !esc && !quit; k++) { if (escPressed) { esc = true; break; } li.decode(k, si.data()); blit(si, true); if (k == 4) play("KALA"); framePace(); }
            if (!esc) { waitMs(2000, false); if (escPressed) esc = true; }
            if (!esc) { waitMs(2000, true); if (escPressed) esc = true; }
            if (!esc && !quit) fadeTo(nullptr, 1000);
        }
        // 2. MINTRO1 (háromszor 1..n-1) + MINTRO2, majd MINTRO3..MINTRO7 külön-külön
        for (int sc = -1; sc < 6 && !esc && !quit; sc++) {
            if (sc == 0) continue;   // a MINTRO2 az első jelenet része
            std::vector<uint8_t> pal; IntroMovie m, m2; int fps;
            if (sc < 0) { m.load(dat, "MINTRO1"); m2.load(dat, "MINTRO2"); pal = pam("MINTRO1.PAM"); fps = 20; }
            else { m.load(dat, scenes[sc].mv); pal = pam(std::string(scenes[sc].mv) + ".PAM"); fps = scenes[sc].fps; }
            const Scene* S = sc < 0 ? &scenes[0] : &scenes[sc];
            setFps(fps); m.decode(0, fb);
            fadeTo(pal.data(), 500);
            if (sc < 0) {
                for (int rep = 0; rep < 3 && !esc && !quit; rep++)
                    for (int k = 1; k < m.n && !esc && !quit; k++) { if (escPressed) { esc = true; break; } m.decode(k, fb); framePace(); }
                for (int k = 1; k < m2.n && !esc && !quit; k++) { if (escPressed) { esc = true; break; } events(*S, k); m2.decode(k, fb); framePace(); }
            } else {
                for (int k = 1; k < m.n && !esc && !quit; k++) { if (escPressed) { esc = true; break; } events(*S, k); m.decode(k, fb); framePace(); }
                if (sc == 5 && !esc && !quit) { waitMs(3000, true); if (escPressed) esc = true; }
            }
            if (esc || quit) break;
            if (sc < 5) fadeTo(nullptr, 500);
        }
        if (esc) fadeTo(nullptr, 300); else if (!quit) fadeTo(nullptr, 2000, true);
        if (audio) { audio->stopMusic(); audio->musicGain = 1.0f; }
        memset(fb, 0, sizeof fb); memset(dac, 0, sizeof dac); escQuits = oldEsc; escPressed = false; anyKey = false;
        return true;
    }
    int levelSelect() {
        clearPage(); loadBuf("FONT.LBM"); loadMessages();
        int idx = std::max(0, std::min(0x50, save.prog[save.slot < 4 ? save.slot : 0])), hold = 0; bool first = true;
        auto draw = [&]() {
            clearPage(); bigText(0x14, T("level select"));
            std::string nm = msg.item("txxt***l***", idx); while (textLength(nm) > 30) { nm.pop_back(); while (!nm.empty() && ((unsigned char)nm.back() & 0xC0) == 0x80) nm.pop_back(); }
            bigText(0x50, nm); char b[64]; snprintf(b, sizeof b, "%s %d", T("level"), idx + 1); bigText(0x6e, b);
            bigText(0xa4, T("left right 1  up down 5|enter start  backspace back"));
        };
        draw(); fadeIn();
        while (!quit) {
            vsync();
            int d = 0; bool any = kLeft || kRight || kUp || kDown;
            if (any) { if (hold == 0 || (hold > 14 && (hold - 14) % 5 == 0)) d = kRight ? 1 : kLeft ? -1 : kDown ? 5 : -5; hold++; } else hold = 0;
            if (d) { idx = std::max(0, std::min(0x50, idx + d)); draw(); }
            if (kBack) { while (kBack && !quit) vsync(); fadeOut(); return -1; }
            if (kFire && !first) { while (kFire && !quit) vsync(); fadeOut(); return idx; }
            if (!kFire) first = false;
        }
        return -1;
    }
    // 0bf6 (hangok) / 0ac1 (zene): kép + két választás, a mutató (FONT.LBM (88,32), 16x20) 8 px-es lépésekkel csúszik a célhoz
    int optionScreen(bool sounds) {
        fadeOut();
        loadBuf(sounds ? "SONS.LBM" : "MUSIQUE.LBM"); bufToPage(fb); bufToPage(bg);
        loadBuf("FONT.LBM");
        int& v = sounds ? save.soundOff : save.musicFun;
        int tx = v ? 0x128 : 0x68, ty = 0x68, x = tx, y = ty;
        loadMessages(); bigText(0x90, msg.line(sounds ? "txxtsonon" : "txxttechno"));
        fadeIn();
        for (int t = 0x1c20; !quit; ) {
            vsync();
            restore(x, y, 0x10, 0x14);   // 0d20
            if (x < tx) x += 8; else if (x > tx) x -= 8;
            if (y < ty) y += 4; else if (y > ty) y -= 4;
            blit(0x58, 0x20, x, y, 0x10, 0x14);
            if (kLeft && (sounds || v != 0)) { tx = 0x68; ty = 0x68; v = 0; }
            if (kRight && (sounds || v != 1)) { tx = 0x128; ty = 0x68; v = 1; }
            if (kFire) { fadeOut(); return 0; }
            if (--t <= 0) return -1;
        }
        return -2;
    }

    // ---- pálya előtti képernyők (1000:0580..05d6)
    // 225a: világ eleji bemutató kép (PRESENTn.LBM, n = pálya/10 + 1), 360 visszafutás vagy gomb, majd "Press any button" és gombra vár
    void presentScreen(int idx) {
        if (idx % 10 != 0) return;
        char nm[32]; snprintf(nm, sizeof nm, "PRESENT%d.LBM", idx / 10 + 1);
        loadBuf(nm); bufToPage(fb); vsync(); anyKey = false; fadeIn();
        bool key = waitKey(0x168);
        if (!key && !quit) {
            Image pres = buf; loadBuf("FONT.LBM"); loadMessages();
            bigText(0xb4, msg.line("txxttouche"));   // a betűk színindexei a bemutató kép palettájával látszanak
            buf = pres; waitKey(1 << 30);
        }
        fadeOut();
    }
    // 1e69: INTER.LBM + középre írt szöveg (a FONT.LBM képpontjai, az INTER palettája); gombra vált, a felfényesítés is megszakítható
    void interScreen(const std::string& text) {
        loadBuf("FONT.LBM"); std::vector<uint8_t> fontPx = buf.px;   // 25a3: a betűkép félretéve (PIC\ANI.LBM ideiglenes fájl)
        loadBuf("INTER.LBM"); bufToPage(fb);
        buf.px = fontPx;                                                // 2572: a képpontok vissza, a paletta az INTER-é marad
        bigText(0x5f, text);
        vsync(); anyKey = false;
        int bl = 1;
        for (; bl <= 64 && !quit; bl++) { setBright(bl); vsync(); if (anyKey) break; }
        if (bl > 64) { while (!anyKey && !quit) vsync(); bl = 0x3f; }
        fadeOut(std::min(bl, 0x3f));
    }
    // 1f68: "***v***|***a*** ***l***|level ***x*** !" - minden ***k*** a txxt***k*** lista [558f]. eleme (körbeforogva)
    std::string interText(int idx) {
        loadMessages(); std::string t = msg.line("txxtintertableaux"), out;
        for (size_t i = 0; i < t.size(); ) {
            if (t[i] == '*' && i + 7 <= t.size()) { std::string key = "txxt***" + std::string(1, t[i + 3]) + "***"; out += msg.item(key, idx); i += 7; }
            else out += t[i++];
        }
        return out;
    }
    // ---- világtérkép (89fa:217d -> 230f): csak a világ első pályája előtt (index % 10 == 0, <= 0x50)
    // Két lap váltakozik ([5133] látható, [5135] rajzolt), a 0x9600 lap a tiszta háttér. Egy kocka = 35be + 27fc (3 visszafutás) + 2b2c.
    void planetScreen(int idx) {
        if (idx % 10 != 0 || idx > 0x50 || quit) return;
        Image s2 = loadILBM(dir + "/PIC/SPRITE2.LBM");   // 0x4092 puffer (a PIC\ANI.LBM ideiglenes fájlon át)
        loadBuf("PLANET.LBM");
        static uint8_t page[2][W * H]; uint8_t* bgp = bg;
        bufToPage(page[0]); bufToPage(page[1]); bufToPage(bgp);
        loadBuf("SPRITE3.LBM");                              // 0x5092: a nagy gép-képkockák + a paletta (a halványítás ebből)
        Image s3 = buf;
        const bool ending = idx >= 0x50;
        const int world = idx / 10;                          // [51b9]
        int py = 0, px = 0, my = 0, mx = 0, ty = 0, tx = 0;  // [156]/[15a] előző, [154]/[158] jelölő, [150]/[152] az utolsó pont (y, x)
        if (world == 0) { py = my = ty = 0x6d; px = mx = tx = 0x41; }
        int prog = 0, dir = 0, horiz = 0, c = 0, c7 = 0;     // [13fd], [14e], [0], [51a5], [51a7]
        int a18f = 0, a191 = 7, a193 = 0, a195 = 0, a197 = 0, a199 = 0, a19b = 0, a19d = 0, a19f = 0, a1a1 = 0, a1a3 = 0, a9 = 0, ab = 0, ad = 0;
        int show = 0, draw = 0;
        auto spx = [](const Image& im, int x, int y) -> uint8_t { return (x >= 0 && y >= 0 && x < im.w && y < im.h) ? im.px[y * im.w + x] : 0; };
        auto copy = [&](uint8_t* pg, const Image& im, int sx, int sy, int dx, int dy, int w, int h, bool transp) {   // 33ba (átlátszatlan) / 31eb (0 átlátszó)
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t v = spx(im, sx + x, sy + y); int X = dx + x, Y = dy + y;
                if ((v || !transp) && X >= 0 && Y >= 0 && X < W && Y < H) pg[Y * W + X] = v; }
        };
        auto restoreR = [&](uint8_t* pg, int x, int y, int w, int h) { for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++) if (xx >= 0 && yy >= 0 && xx < W && yy < H) pg[yy * W + xx] = bgp[yy * W + xx]; };   // 315d
        auto anim = [&](int& i, const short (*t)[2], int n, int dx, int dy, int w, int h) { copy(page[draw], s2, t[i][0], t[i][1], dx, dy, w, h, false); if (++i >= n) i = 0; };
        auto flip = [&]() { if (show == 0) { show = 1; draw = 0; } else { show = 0; draw = 1; } disp = page[show]; };
        auto vs1 = [&]() { disp = page[show]; vsync(); };
        auto f27fc = [&]() {
            if (c < 2) restoreR(page[draw], MAP_C3[12 + c][0], MAP_C3[12 + c][1], 12, 8);
            else if (c >= 0x65 && c - 0x65 < 14) restoreR(page[draw], MAP_C3[c - 0x65][0], MAP_C3[c - 0x65][1], 12, 8);
            restoreR(page[draw], px, py, 8, 8); py = my; px = mx;
            anim(a18f, MAP_18F, 12, 0x108, 0, 0x20, 8); anim(a191, MAP_191, 11, 0x108, 0x20, 0x20, 8);
            vs1();
            anim(a193, MAP_193, 12, 0x68, 0x68, 8, 8); anim(a199, MAP_199, 16, 0x28, 0x90, 0x40, 0x20); anim(a19b, MAP_19B, 12, 0x40, 0xb0, 0x30, 0x10); anim(a19d, MAP_19D, 12, 0xa0, 0xa0, 0x20, 0x10);
            vs1();
            if (ending) anim(a19f, MAP_19F, 12, 0xc8, 0xa8, 0x20, 0x18);   // [1401]: csak az utolsó (gép) térképen
            anim(a1a1, MAP_1A1, 12, 8, 0x90, 0x20, 0x18); anim(a1a3, MAP_1A3, 12, 0x120, 0x78, 0x18, 8);
            vs1();
            anim(a195, MAP_195, 12, 0xc8, 0x48, 0x10, 8); anim(a197, MAP_197, 32, 0x18, 0x60, 0x18, 0x18);
            c++;
        };
        auto f266d = [&]() {   // a gép felnagyítása (csak 0x50-nél): a rajzolt lapra és a háttérre is
            uint8_t* pgs[2] = {page[draw], bgp};
            if (c7 <= 20) { for (uint8_t* pg : pgs) copy(pg, s3, MAP_A9[a9][0], MAP_A9[a9][1], 0xd8, 0x98, 0x38, 0x28, false); if (++a9 == 16) a9 = 15; }
            else if (c7 <= 50) { for (uint8_t* pg : pgs) copy(pg, s3, MAP_AB[ab][0], MAP_AB[ab][1], 0xb8, 0x78, 0x78, 0x50, false); if (++ab == 16) ab = 15; }
            else { for (uint8_t* pg : pgs) copy(pg, s3, MAP_AD[ad][0], MAP_AD[ad][1], 0xb8, 0x78, 0x40, 0x30, false); if (++ad == 16) ad = 15; }
            c7++;
        };
        auto f2b2c = [&]() {
            uint8_t* pg = page[draw];
            if (c >= 0x64) { int k = c - 0x64; if (k >= 13 || MAP_C3[k][0] == -1) c = 0; else copy(pg, s2, 0xd0, 0x98, MAP_C3[k][0], MAP_C3[k][1], 8, 8, true); }   // hullócsillag
            copy(pg, s2, 0xc0, 0x98, 0xc0, 0x20, 0x10, 0x18, true);
            // a megtett út pontjai (szín 0xef): a korábbi világok szakaszai teljesen, az utolsó 4 kockánként egy ponttal bővül
            int bp = 0, si = 0; size_t i = 0;
            while (true) {
                if (bp == world) { dir = 0; break; }
                int dx = bp + 1;
                if (dx == world && si == prog / 4) break;
                if (i >= sizeof(MAP_PATH) / sizeof(MAP_PATH[0])) break;
                int x = MAP_PATH[i][0], y = MAP_PATH[i][1]; i++;
                if (y == -1) { bp++; continue; }
                if (dx == world) si++;
                if (y == 0) continue;
                ty = y - 3; tx = x - 3; if (x >= 0 && x < W && y >= 0 && y < H) pg[y * W + x] = 0xef;
            }
            if (++prog > 1000) prog = 1000;
            if (my == 0) { my = ty; mx = tx; }
            if (ty != my) { if (ty > my) { my++; dir = 0; } else { my--; dir = 0x20; } horiz = 1; }
            if (tx != mx) { if (tx > mx) { mx++; dir = 0x60; } else { mx--; dir = 0x40; } horiz = 0; }
            int f = c >> 1;
            if (horiz) { f %= 6; if (f >= 4) f = 6 - f; } else f &= 3;
            copy(pg, s2, f * 8 + dir, 0x88, mx, my, 8, 8, true);   // a jelölő szőrmók
            copy(pg, s2, 0xa0, 0x88, 0x94, 0x70, 0x10, 8, true);
            copy(pg, s2, 0x80, 0x88, 0x68, 0x34, 0x20, 0x10, true);
            copy(pg, s2, 0xf0, 0x88, 0x34, 0x2c, 0x24, 0x18, true);
        };
        if (ending) {   // 25d4: felfényesítés közben és utána 100 kockán át a gép-animáció
            disp = page[0]; vsync();
            for (int bri = 1; bri < 0x40 && !quit; bri += 4) { flip(); setBright(bri); vs1(); f27fc(); f266d(); f2b2c(); }
            while (c7 != 100 && !quit) { flip(); f27fc(); f266d(); f2b2c(); }
        }
        disp = page[0]; vsync(); anyKey = false;
        if (!ending) for (int bri = 1; bri < 0x40 && !quit; bri += 4) { flip(); vs1(); setBright(bri); vs1(); f27fc(); f2b2c(); }   // 2e38: a paletta-írás is egy visszafutás
        do { flip(); vs1(); f27fc(); f2b2c(); } while (!anyKey && !quit);
        for (int bri = 0x40; bri >= 0 && !quit; bri -= 4) { flip(); vs1(); setBright(bri); vs1(); f27fc(); f2b2c(); }
        memcpy(fb, page[show], sizeof fb); disp = nullptr;
    }

    // ---- átvezető animációk (89fa:0 TIME, e7 VIE, 142 EXP, 23b ACIDE; közös lejátszó: 0296)
    // A három kép 6-6 kockát ad (104x100, (0|0x68|0xd0, 0|0x64)), a (108,20) ablakban, kockánként 6 visszafutás; az X1, X2 egyszer,
    // utána az X3 első 4 kockája ismétlődik, közben kockánként 1-gyel sötétül (2e7f, 64-ről); gombra azonnal fekete és vége.
    // kind: 1 = TIME (+ txxttimeout szöveg), 2 = VIE, 3 = EXP (+ "GAME OVER", ha nincs élet), 4 = ACIDE
    void cinematic(int kind, int furry, unsigned seed, bool noLives) {
        static const char* N[5][3] = {{}, {"TIME1", "TIME2", "TIME3"}, {"VIE1", "VIE2", "VIE3"}, {"EXP1", "EXP2", "EXP3"}, {"ACIDE1", "ACIDE2", "ACIDE3"}};
        if (kind < 1 || kind > 4 || quit) return;
        auto ld = [&](int i) { return loadILBM(dir + "/PIC/" + N[kind][i] + ".LBM"); };
        Image x3 = ld(2);                                          // -> 0x6092
        static uint8_t page[2][W * H];
        clearPage();
        std::string text;
        if (kind == 1) { loadMessages(); text = msg.item("txxttimeout", seed & 0xffff); }
        if (kind == 3 && noLives) { loadMessages(); text = msg.line("txxtgogo"); }
        if (!text.empty()) { loadBuf("FONT.LBM"); bigText(0x8c, text); }
        memcpy(page[0], fb, sizeof fb); memcpy(page[1], fb, sizeof fb);
        Image x1 = ld(0);                                          // -> 0x4092 (PIC\ANI.LBM-en át)
        loadBuf((std::string(N[kind][1]) + ".LBM").c_str());       // 0x5092: X2 + a paletta
        Image x2 = buf;
        if (kind == 1 || kind == 3) {   // 007f / 01d1: a szőrmók színsávja a típus színével (1 sárga, 2 piros, 3 zöld, 4 kék)
            int first = kind == 1 ? 96 : 32, n = kind == 1 ? 16 : 32, step = (kind == 1 && furry == 3) ? 3 : 2;
            int c[3] = {furry == 2 || furry == 1 ? 62 : 0, furry == 3 || furry == 1 ? 62 : 0, furry == 4 ? 62 : 0};
            for (int i = 0; i < n; i++) { for (int k = 0; k < 3; k++) { buf.pal[first + i][k] = (uint8_t)(c[k] << 2); if (c[k]) c[k] = std::max(0, c[k] - step); } }
        }
        static const int FR[6][2] = {{0, 0}, {0x68, 0}, {0xd0, 0}, {0, 0x64}, {0x68, 0x64}, {0xd0, 0x64}};
        auto put = [&](uint8_t* pg, const Image& im, int f) {
            for (int y = 0; y < 0x64; y++) for (int x = 0; x < 0x68; x++) { int sx = FR[f][0] + x, sy = FR[f][1] + y;
                pg[(0x14 + y) * W + 0x6c + x] = (sx < im.w && sy < im.h) ? im.px[sy * im.w + sx] : 0; }
        };
        anyKey = false;
        int cur = 0;
        put(page[0], x1, 0); disp = page[0]; vsync(); setBright(64); vsync();   // 2db4: teljes fényerő
        auto frame = [&](const Image& im, int f) { int h = cur ^ 1; put(page[h], im, f); for (int i = 0; i < 5; i++) vsync(); cur = h; disp = page[cur]; vsync(); };
        for (int f = 1; f < 6 && !quit; f++) frame(x1, f);
        for (int f = 0; f < 6 && !quit; f++) frame(x2, f);
        int bri = 0x40;
        auto fade = [&]() { if (anyKey) bri = 0; setBright(bri); return --bri >= 0; };   // 2e7f
        if (fade()) for (int f = 0; !quit; f = (f + 1) & 3) { frame(x3, f); if (!fade()) break; }
        memcpy(fb, page[cur], sizeof fb); disp = nullptr;
    }
    void timeoutScreen(unsigned seed) { loadMessages(); interScreen(msg.item("txxttimeout", seed & 0xffff)); }   // 215f: lejárt idő bónuszpályán
    void gameOverScreen(unsigned seed) { loadMessages(); interScreen(msg.item("txxtgameover", seed & 0xffff)); }   // 2170 / 1fef: [558f] + [2070] + [2072]
};

} // namespace fury
