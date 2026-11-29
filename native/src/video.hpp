// Megjelenítés (ablak / teljes képernyő / felbontás / képarány / szűrők), beállítások fájlja és kontroller - a launcher és a játék közös részei
#pragma once
#include <SDL.h>
#include "version.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace fury {

// a felhasználói mappa (beállítások, mentés): asztalon az exe mappája, Androidon az alkalmazás belső tárhelye
inline std::string userDir() {
#ifdef __ANDROID__
    const char* p = SDL_AndroidGetInternalStoragePath(); return p ? std::string(p) + "/" : std::string();
#else
    char* bp = SDL_GetBasePath(); std::string s = bp ? bp : ""; if (bp) SDL_free(bp); return s;
#endif
}
// az Android vissza gombja ugyanaz, mint az Esc
inline void normKey(SDL_Event& e) { if ((e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) && e.key.keysym.sym == SDLK_AC_BACK) { e.key.keysym.sym = SDLK_ESCAPE; e.key.keysym.scancode = SDL_SCANCODE_ESCAPE; } }

// ---- érintőgombok (Android; asztalon az első érintéstől): bal lent irányok, jobb lent ugrás + tűz, bal fent menü (= Esc)
struct Touch {
    bool shown = false;
    int ow = 1, oh = 1;
    struct F { SDL_FingerID id; float x, y; };
    std::vector<F> fingers;                       // az aktív ujjak (a kimenet képpontjaiban)
    bool up = false, down = false, left = false, right = false, jump = false, fire = false;
    float dpx = 0, dpy = 0, dpr = 1, fx = 0, fy = 0, jx = 0, jy = 0, br = 1, mx = 0, my = 0, mr = 1;
    void layout(int w, int h) {
        ow = std::max(1, w); oh = std::max(1, h); float s = (float)std::min(ow, oh);
        dpr = s * 0.19f; dpx = dpr * 1.18f; dpy = oh - dpr * 1.30f;
        br = s * 0.12f; fx = jx = ow - br * 1.6f; jy = oh - br * 1.35f; fy = jy - br * 2.6f;   // jobb oldalt egymás alatt: tűz fölül, ugrás alul
        mr = s * 0.065f; mx = mr * 1.5f; my = mr * 1.5f;
    }
    static bool in(float x, float y, float cx, float cy, float r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r; }
    // igaz, ha az esemény a menügombot nyomta meg (ezt a hívó Esc-ként kezeli)
    bool event(const SDL_Event& e) {
        if (e.type != SDL_FINGERDOWN && e.type != SDL_FINGERMOTION && e.type != SDL_FINGERUP) return false;
        shown = true;
        float x = e.tfinger.x * ow, y = e.tfinger.y * oh;
        auto it = std::find_if(fingers.begin(), fingers.end(), [&](const F& f) { return f.id == e.tfinger.fingerId; });
        if (e.type == SDL_FINGERUP) { if (it != fingers.end()) fingers.erase(it); return false; }
        if (it == fingers.end()) fingers.push_back({e.tfinger.fingerId, x, y}); else { it->x = x; it->y = y; }
        return e.type == SDL_FINGERDOWN && in(x, y, mx, my, mr * 1.6f);
    }
    void update() {
        up = down = left = right = jump = fire = false;
        for (auto& f : fingers) {
            float dx = f.x - dpx, dy = f.y - dpy, d = std::sqrt(dx * dx + dy * dy);
            if (d < dpr * 1.6f && d > dpr * 0.18f) {   // 8 irány (a 22,5°-os sávok határán átlós)
                if (dx < -0.38f * d) left = true; if (dx > 0.38f * d) right = true;
                if (dy < -0.38f * d) up = true; if (dy > 0.38f * d) down = true;
            }
            if (in(f.x, f.y, fx, fy, br * 1.35f)) fire = true;
            if (in(f.x, f.y, jx, jy, br * 1.35f)) jump = true;
        }
    }
    // rajz: áttetsző körök, nyilak és jelek a kép fölé
    static void disc(SDL_Renderer* r, float cx, float cy, float rad, SDL_Color c) {
        const int N = 40; SDL_Vertex v[N + 1]; int idx[N * 3];
        v[0].position = {cx, cy}; v[0].color = c; v[0].tex_coord = {0, 0};
        for (int i = 0; i < N; i++) { float a = 6.2831853f * i / N; v[i + 1].position = {cx + rad * std::cos(a), cy + rad * std::sin(a)}; v[i + 1].color = c; v[i + 1].tex_coord = {0, 0}; idx[i * 3] = 0; idx[i * 3 + 1] = 1 + i; idx[i * 3 + 2] = 1 + (i + 1) % N; }
        SDL_RenderGeometry(r, nullptr, v, N + 1, idx, N * 3);
    }
    static void ring(SDL_Renderer* r, float cx, float cy, float rad, float th, SDL_Color c) {
        const int N = 48; SDL_Vertex v[N * 2]; int idx[N * 6];
        for (int i = 0; i < N; i++) { float a = 6.2831853f * i / N, co = std::cos(a), si = std::sin(a);
            v[i * 2].position = {cx + rad * co, cy + rad * si}; v[i * 2 + 1].position = {cx + (rad - th) * co, cy + (rad - th) * si};
            v[i * 2].color = v[i * 2 + 1].color = c; v[i * 2].tex_coord = v[i * 2 + 1].tex_coord = {0, 0};
            int a0 = i * 2, a1 = i * 2 + 1, b0 = (i + 1) % N * 2, b1 = b0 + 1; int q[6] = {a0, a1, b0, a1, b1, b0}; memcpy(&idx[i * 6], q, sizeof q); }
        SDL_RenderGeometry(r, nullptr, v, N * 2, idx, N * 6);
    }
    static void tri(SDL_Renderer* r, float x0, float y0, float x1, float y1, float x2, float y2, SDL_Color c) {
        SDL_Vertex v[3] = {{{x0, y0}, c, {0, 0}}, {{x1, y1}, c, {0, 0}}, {{x2, y2}, c, {0, 0}}};
        SDL_RenderGeometry(r, nullptr, v, 3, nullptr, 0);
    }
    void draw(SDL_Renderer* r) {
        if (!shown) return;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        auto col = [](bool on, int a) { return SDL_Color{255, 255, 255, (Uint8)(on ? std::min(255, a * 2 + 40) : a)}; };
        // irányok
        disc(r, dpx, dpy, dpr, SDL_Color{0, 0, 0, 60}); ring(r, dpx, dpy, dpr, std::max(2.0f, dpr * 0.04f), col(false, 70));
        float a = dpr * 0.62f, b = dpr * 0.30f, t = dpr * 0.22f;
        tri(r, dpx, dpy - a - t, dpx - b, dpy - a + t, dpx + b, dpy - a + t, col(up, 80));
        tri(r, dpx, dpy + a + t, dpx + b, dpy + a - t, dpx - b, dpy + a - t, col(down, 80));
        tri(r, dpx - a - t, dpy, dpx - a + t, dpy + b, dpx - a + t, dpy - b, col(left, 80));
        tri(r, dpx + a + t, dpy, dpx + a - t, dpy - b, dpx + a - t, dpy + b, col(right, 80));
        // tűz (pont) és ugrás (felfelé mutató nyíl)
        disc(r, fx, fy, br, SDL_Color{200, 40, 40, (Uint8)(fire ? 150 : 70)}); ring(r, fx, fy, br, std::max(2.0f, br * 0.06f), col(fire, 80)); disc(r, fx, fy, br * 0.30f, col(fire, 90));
        disc(r, jx, jy, br, SDL_Color{40, 120, 220, (Uint8)(jump ? 150 : 70)}); ring(r, jx, jy, br, std::max(2.0f, br * 0.06f), col(jump, 80));
        tri(r, jx, jy - br * 0.45f, jx - br * 0.42f, jy + br * 0.30f, jx + br * 0.42f, jy + br * 0.30f, col(jump, 90));
        // menü (két függőleges csík)
        disc(r, mx, my, mr, SDL_Color{0, 0, 0, 70}); ring(r, mx, my, mr, std::max(2.0f, mr * 0.08f), col(false, 80));
        SDL_SetRenderDrawColor(r, 255, 255, 255, 110);
        SDL_FRect bars[2] = {{mx - mr * 0.38f, my - mr * 0.42f, mr * 0.24f, mr * 0.84f}, {mx + mr * 0.14f, my - mr * 0.42f, mr * 0.24f, mr * 0.84f}};
        SDL_RenderFillRectsF(r, bars, 2);
    }
};

// ---- beállítások: fury_settings.ini az exe mellett (kulcs=érték soronként)
struct Settings {
    int mode = 0;            // 0 ablak, 1 szegély nélküli teljes képernyő (asztali felbontás), 2 teljes képernyő (a megadott felbontással)
    int resW = 960, resH = 720;
    int aspect = 0;          // 0 4:3 (az eredeti monitor), 1 8:5 (négyzetes képpont), 2 egész szorzó, 3 kitöltés, 4 16:9 / 5 21:9 széles játéktér (4:3-as képpontaránnyal)
    int filter = 0;          // 0 legközelebbi, 1 bilineáris, 2 éles bilineáris, 3 pásztázó sorok, 4 CRT (bilineáris + sorok), 5 íves CRT (hordó-torzítás + sorok + vignetta)
    int scan = 50;           // a pásztázó sorok erőssége 0..100
    int curve = 40;          // az íves CRT görbülete 0..100 (100 = 16% a sarkokban)
    int vsync = 1;
    int showLauncher = 1;
    int intro = 1;           // az eredeti bevezető (INTRO.DAT) lejátszása indításkor
    int padJump = 0, padFire = 2;   // gombok a PAD_BTN listából
    int deadzone = 40;       // a bal kar holtsávja %-ban
    std::string path, gamedir;
    static const int N_FILTER = 6, N_ASPECT = 6;
    // a játéktér rajzszélessége: 4:3-as képpontaránnyal 240 * képarány (16:9 -> 426, 21:9 -> 560); a menük maradnak 320
    int canvasW() const { return aspect == 4 ? 426 : aspect == 5 ? 560 : 320; }
    void load(const std::string& p) {
        path = p; FILE* f = fopen(p.c_str(), "r"); if (!f) return;
        char line[256];
        while (fgets(line, sizeof line, f)) {
            char k[64]; int v;
            if (!strncmp(line, "gamedir=", 8)) { gamedir = line + 8; while (!gamedir.empty() && (gamedir.back() == '\n' || gamedir.back() == '\r')) gamedir.pop_back(); continue; }   // kept when the file is rewritten
            if (sscanf(line, "%63[^=]=%d", k, &v) != 2) continue;
            std::string s = k;
            if (s == "mode") mode = v; else if (s == "width") resW = v; else if (s == "height") resH = v; else if (s == "aspect") aspect = v;
            else if (s == "filter") filter = v; else if (s == "scanlines") scan = v; else if (s == "curve") curve = v; else if (s == "vsync") vsync = v; else if (s == "launcher") showLauncher = v; else if (s == "intro") intro = v;
            else if (s == "pad_jump") padJump = v; else if (s == "pad_fire") padFire = v; else if (s == "pad_deadzone") deadzone = v;
        }
        fclose(f);
        mode = std::max(0, std::min(2, mode)); aspect = std::max(0, std::min(N_ASPECT - 1, aspect)); filter = std::max(0, std::min(N_FILTER - 1, filter));
        scan = std::max(0, std::min(100, scan)); curve = std::max(0, std::min(100, curve)); resW = std::max(320, std::min(8192, resW)); resH = std::max(200, std::min(8192, resH));
        padJump = std::max(0, std::min(5, padJump)); padFire = std::max(0, std::min(5, padFire)); deadzone = std::max(10, std::min(90, deadzone));
    }
    void save() const {
        if (path.empty()) return; FILE* f = fopen(path.c_str(), "w"); if (!f) return;
        fprintf(f, "mode=%d\nwidth=%d\nheight=%d\naspect=%d\nfilter=%d\nscanlines=%d\ncurve=%d\nvsync=%d\nlauncher=%d\nintro=%d\npad_jump=%d\npad_fire=%d\npad_deadzone=%d\n",
                mode, resW, resH, aspect, filter, scan, curve, vsync, showLauncher, intro, padJump, padFire, deadzone);
        if (!gamedir.empty()) fprintf(f, "gamedir=%s\n", gamedir.c_str());
        fclose(f);
    }
};

// ---- megjelenítő
struct Video {
    static const int W = 320, H = 200;
    SDL_Window* win = nullptr; SDL_Renderer* ren = nullptr; SDL_Texture* tex = nullptr; SDL_Texture* up = nullptr; SDL_Texture* scanTex = nullptr; SDL_Texture* vigTex = nullptr;
    Settings* cfg = nullptr; bool headless = false; int upK = 0, upW = 0, scanBuilt = -1, texW = W;
    Touch touch;
    std::vector<std::pair<int, int>> resList;   // választható felbontások (ablakméret / teljes képernyős mód)

    bool init(Settings& s, bool hl) {
        cfg = &s; headless = hl;
#ifdef __ANDROID__
        win = SDL_CreateWindow("Fury of the Furries " FURY_VERSION, 0, 0, 0, 0, SDL_WINDOW_FULLSCREEN);   // teljes képernyő (állapot- és navigációs sáv nélkül)
        touch.shown = true;
#else
        win = SDL_CreateWindow("Fury of the Furries " FURY_VERSION, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, s.resW, s.resH, SDL_WINDOW_RESIZABLE);
#endif
        if (getenv("FURY_TOUCH")) touch.shown = true;   // teszt: az érintőgombok asztalon is
        if (!win) return false;
        ren = SDL_CreateRenderer(win, -1, hl ? SDL_RENDERER_SOFTWARE : (SDL_RENDERER_ACCELERATED | (s.vsync ? SDL_RENDERER_PRESENTVSYNC : 0)));
        if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!ren) return false;
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
        buildResList();
        if (!hl) apply();
        return tex != nullptr;
    }
    void buildResList() {
        static const int P[][2] = {{640, 480}, {800, 600}, {960, 720}, {1024, 768}, {1280, 960}, {1600, 1200}, {1920, 1440}};
        for (auto& p : P) resList.push_back({p[0], p[1]});
        if (!headless) { int n = SDL_GetNumDisplayModes(0); for (int i = 0; i < n; i++) { SDL_DisplayMode m; if (SDL_GetDisplayMode(0, i, &m) == 0 && m.w >= 640 && m.h >= 480) resList.push_back({m.w, m.h}); } }
        std::sort(resList.begin(), resList.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : a.second < b.second; });
        resList.erase(std::unique(resList.begin(), resList.end()), resList.end());
    }
    int resIndex() const { for (size_t i = 0; i < resList.size(); i++) if (resList[i].first == cfg->resW && resList[i].second == cfg->resH) return (int)i; return -1; }
    void stepRes(int d) {
        int i = resIndex(); if (i < 0) { i = 0; d = 0; }
        i = std::max(0, std::min((int)resList.size() - 1, i + d)); cfg->resW = resList[i].first; cfg->resH = resList[i].second;
    }
    // az ablak / teljes képernyő állapotának érvényesítése a beállításokból
    void apply() {
        if (!win || headless) return;
#ifdef __ANDROID__
        SDL_RenderSetVSync(ren, cfg->vsync ? 1 : 0); return;   // Androidon mindig teljes képernyő
#endif
        if (cfg->mode == 0) { SDL_SetWindowFullscreen(win, 0); SDL_SetWindowSize(win, cfg->resW, cfg->resH); SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); SDL_ShowCursor(1); }
        else if (cfg->mode == 1) { SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN_DESKTOP); SDL_ShowCursor(0); }
        else {
            SDL_DisplayMode want{}, got{}; want.w = cfg->resW; want.h = cfg->resH; want.format = 0; want.refresh_rate = 0;
            if (SDL_GetClosestDisplayMode(SDL_GetWindowDisplayIndex(win), &want, &got)) SDL_SetWindowDisplayMode(win, &got);
            SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN); SDL_ShowCursor(0);
        }
        SDL_RenderSetVSync(ren, cfg->vsync ? 1 : 0);
    }
    void toggleFullscreen() { cfg->mode = cfg->mode == 0 ? 1 : 0; apply(); cfg->save(); }
    void cycleFilter() { cfg->filter = (cfg->filter + 1) % Settings::N_FILTER; cfg->save(); }
    // gyorsbillentyűk: F11 / Alt+Enter teljes képernyő, F10 szűrő váltása; igaz, ha elfogyasztotta
    bool key(const SDL_KeyboardEvent& k) {
        if (k.type != SDL_KEYDOWN || k.repeat) return false;
        if (k.keysym.sym == SDLK_F11 || (k.keysym.sym == SDLK_RETURN && (k.keysym.mod & KMOD_ALT))) { toggleFullscreen(); return true; }
        if (k.keysym.sym == SDLK_F10) { cycleFilter(); return true; }
        return false;
    }

    SDL_Rect destRect(int ow, int oh, int w) const {   // w: a kép szélessége (320 vagy a széles játéktér)
        SDL_Rect d{0, 0, ow, oh};
        if (cfg->aspect == 3) return d;
        if (cfg->aspect == 2 && ow >= W && oh >= H) { int k = std::max(1, std::min(ow / W, oh / H)); d.w = W * k; d.h = H * k; }
        else {
            double ar = cfg->aspect == 1 ? 1.6 : 4.0 / 3.0 * w / W;   // 4:3-as képpontarány (a széles kép is), 8:5: négyzetes
            d.w = ow; d.h = (int)(ow / ar + 0.5);
            if (d.h > oh) { d.h = oh; d.w = (int)(oh * ar + 0.5); }
        }
        d.x = (ow - d.w) / 2; d.y = (oh - d.h) / 2; return d;
    }
    void buildScan() {   // 1 x (4*H) képpont: soronként 4 minta, a sor alja sötétebb; a nyújtás (lineáris) simítja
        if (scanBuilt == cfg->scan && scanTex) return;
        if (!scanTex) { scanTex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1, H * 4); if (!scanTex) return; SDL_SetTextureBlendMode(scanTex, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(scanTex, SDL_ScaleModeLinear); }
        static const double prof[4] = {0.0, 0.1, 0.7, 1.0}; uint32_t px[H * 4];
        for (int i = 0; i < H * 4; i++) px[i] = ((uint32_t)std::lround(255.0 * 0.8 * (cfg->scan / 100.0) * prof[i & 3])) << 24;
        SDL_UpdateTexture(scanTex, nullptr, px, 4); scanBuilt = cfg->scan;
    }
    // íves CRT: a kép egy hordó-torzított rácson (SDL_RenderGeometry) jelenik meg; a pásztázó sorok ugyanazon a rácson, a vignetta a téglalapon
    void drawMesh(SDL_Texture* t, const SDL_Rect& d) {
        const int GX = 32, GY = 24; const float K = 0.16f * cfg->curve / 100.0f;
        static std::vector<SDL_Vertex> vtx; static std::vector<int> idx;
        if (vtx.empty()) {
            for (int j = 0; j <= GY; j++) for (int i = 0; i <= GX; i++) { SDL_Vertex v{}; v.color = {255, 255, 255, 255}; v.tex_coord.x = (float)i / GX; v.tex_coord.y = (float)j / GY; vtx.push_back(v); }
            for (int j = 0; j < GY; j++) for (int i = 0; i < GX; i++) { int a = j * (GX + 1) + i, b = a + 1, c = a + GX + 1, e = c + 1; int q[6] = {a, b, c, b, e, c}; idx.insert(idx.end(), q, q + 6); }
        }
        for (auto& v : vtx) {
            float cx = v.tex_coord.x * 2 - 1, cy = v.tex_coord.y * 2 - 1;
            float px = cx * (1 - K * cy * cy), py = cy * (1 - K * cx * cx);
            v.position.x = d.x + (px + 1) * 0.5f * d.w; v.position.y = d.y + (py + 1) * 0.5f * d.h;
        }
        SDL_RenderGeometry(ren, t, vtx.data(), (int)vtx.size(), idx.data(), (int)idx.size());
    }
    void buildVig() {
        if (vigTex) return;
        vigTex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 64, 48); if (!vigTex) return;
        SDL_SetTextureBlendMode(vigTex, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(vigTex, SDL_ScaleModeLinear);
        uint32_t px[64 * 48];
        for (int y = 0; y < 48; y++) for (int x = 0; x < 64; x++) {
            double dx = (x + 0.5 - 32) / 32, dy = (y + 0.5 - 24) / 24, r = (dx * dx + dy * dy) / 2;
            px[y * 64 + x] = ((uint32_t)std::lround(255.0 * 0.7 * std::pow(std::min(1.0, r), 1.6))) << 24;
        }
        SDL_UpdateTexture(vigTex, nullptr, px, 64 * 4);
    }
    void present(const uint32_t* px, int w = W) {
        if (w != texW || !tex) { if (tex) SDL_DestroyTexture(tex); tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, H); texW = w; }
        SDL_UpdateTexture(tex, nullptr, px, w * 4);
        int ow = 0, oh = 0; SDL_GetRendererOutputSize(ren, &ow, &oh);
        SDL_Rect d = destRect(ow, oh, w);
        int f = cfg->filter; bool linear = f == 1 || f == 4, sharp = f == 2 || f == 5, scan = f == 3 || f == 4 || f == 5, curved = f == 5;
        SDL_SetRenderTarget(ren, nullptr); SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren);
        SDL_SetTextureScaleMode(tex, linear ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        bool done = false;
        if (sharp) {   // egész számú nagyítás legközelebbivel, utána lineáris nyújtás a végső méretre
            int k = std::max(1, std::min(8, (int)std::ceil(d.w / (double)w)));
            if (k != upK || w != upW || !up) { if (up) SDL_DestroyTexture(up); up = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w * k, H * k); upK = k; upW = w; if (up) SDL_SetTextureScaleMode(up, SDL_ScaleModeLinear); }
            if (up && SDL_SetRenderTarget(ren, up) == 0) { SDL_RenderCopy(ren, tex, nullptr, nullptr); SDL_SetRenderTarget(ren, nullptr); if (curved) drawMesh(up, d); else SDL_RenderCopy(ren, up, nullptr, &d); done = true; }
        }
        if (!done) { if (curved) drawMesh(tex, d); else SDL_RenderCopy(ren, tex, nullptr, &d); }
        if (scan && cfg->scan > 0) { buildScan(); if (scanTex) { if (curved) drawMesh(scanTex, d); else SDL_RenderCopy(ren, scanTex, nullptr, &d); } }
        if (curved) { buildVig(); if (vigTex) SDL_RenderCopy(ren, vigTex, nullptr, &d); }
        touch.layout(ow, oh); touch.draw(ren);
        if (const char* vs = getenv("FURY_VIDEOSHOT")) {   // teszt: a végső (szűrt, méretezett) kép mentése PPM-be
            std::vector<uint32_t> rb((size_t)ow * oh);
            if (SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, rb.data(), ow * 4) == 0) {
                FILE* f = fopen(vs, "wb"); if (f) { fprintf(f, "P6\n%d %d\n255\n", ow, oh); for (uint32_t c : rb) { fputc((c >> 16) & 255, f); fputc((c >> 8) & 255, f); fputc(c & 255, f); } fclose(f); }
            }
        }
        SDL_RenderPresent(ren);
    }
    void destroy() {
        if (vigTex) SDL_DestroyTexture(vigTex); if (scanTex) SDL_DestroyTexture(scanTex); if (up) SDL_DestroyTexture(up); if (tex) SDL_DestroyTexture(tex);
        if (ren) SDL_DestroyRenderer(ren); if (win) SDL_DestroyWindow(win);
        vigTex = scanTex = up = tex = nullptr; ren = nullptr; win = nullptr;
    }
};

// ---- kontroller (SDL_GameController): irányok = D-pad vagy bal kar, ugrás / tűz = a beállított gombok
static const SDL_GameControllerButton PAD_BTN[6] = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER};
static const char* const PAD_BTN_NAME[6] = {"a", "b", "x", "y", "lb", "rb"};
struct Pad {
    SDL_GameController* gc = nullptr; Settings* cfg = nullptr; Touch* touch = nullptr;
    bool up = false, down = false, left = false, right = false, jump = false, fire = false, a = false, b = false, y = false, start = false, back = false;
    void open() {
        if (gc) return;
        for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) { gc = SDL_GameControllerOpen(i); if (gc) return; }
    }
    void handle(const SDL_Event& e) {
        if (touch && touch->event(e)) {   // a menügomb: egy Esc leütés a sorba
            SDL_Event k{}; k.type = SDL_KEYDOWN; k.key.state = SDL_PRESSED; k.key.keysym.sym = SDLK_ESCAPE; k.key.keysym.scancode = SDL_SCANCODE_ESCAPE; SDL_PushEvent(&k);
            k.type = SDL_KEYUP; k.key.state = SDL_RELEASED; SDL_PushEvent(&k);
        }
        if (e.type == SDL_CONTROLLERDEVICEADDED) open();
        else if (e.type == SDL_CONTROLLERDEVICEREMOVED && gc && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gc)) == e.cdevice.which) { SDL_GameControllerClose(gc); gc = nullptr; open(); }
    }
    std::string name() const {   // csak a játék betűkészletében létező karakterek
        if (!gc) return "none";
        const char* n = SDL_GameControllerName(gc); std::string s;
        for (const char* p = n ? n : ""; *p && s.size() < 14; p++) { char c = (char)tolower((unsigned char)*p); if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) s += c; else if (c == ' ' && !s.empty() && s.back() != ' ') s += ' '; }
        return s.empty() ? "pad" : s;
    }
    bool btn(SDL_GameControllerButton b) const { return gc && SDL_GameControllerGetButton(gc, b); }
    void poll() {
        up = down = left = right = jump = fire = a = b = y = start = back = false;
        if (touch) { touch->update(); up = touch->up; down = touch->down; left = touch->left; right = touch->right; jump = touch->jump; a = touch->jump; fire = touch->fire; }
        if (!gc) return;
        double dz = cfg ? cfg->deadzone / 100.0 : 0.4;
        double ax = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0, ay = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0;
        left |= btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || ax < -dz; right |= btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || ax > dz;
        up |= btn(SDL_CONTROLLER_BUTTON_DPAD_UP) || ay < -dz; down |= btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ay > dz;
        a |= btn(SDL_CONTROLLER_BUTTON_A); b = btn(SDL_CONTROLLER_BUTTON_B); y = btn(SDL_CONTROLLER_BUTTON_Y);
        start = btn(SDL_CONTROLLER_BUTTON_START); back = btn(SDL_CONTROLLER_BUTTON_BACK);
        bool trig = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
        jump |= btn(PAD_BTN[cfg ? cfg->padJump : 0]);
        fire |= btn(PAD_BTN[cfg ? cfg->padFire : 2]) || trig;
    }
};

}  // namespace fury
