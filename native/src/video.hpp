// Display (window / fullscreen / aspect / scaling filter / screen effect), the settings file, the controller and the touch buttons:
// what the game and the menus share. The settings are fury.ini next to the exe (Android: the app's storage), written by the launcher
// (launcher.c / LauncherActivity) and by the picture keys during the game. Filters, effects, messages and the touch buttons' look are
// the shared port code in port/ (the same as in the other ports).
#pragma once
#include <SDL.h>
#include "version.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <string>
#include <vector>
extern "C" {
#include "port/crt.h"
#include "port/osd.h"
#include "port/bicubic.h"
#include "port/touchart.h"
#include "port/lang.h"
}
#ifdef _WIN32
#include <direct.h>
#define FURY_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define FURY_MKDIR(p) mkdir(p, 0755)
#endif

#ifdef __ANDROID__
extern "C" void android_open_menu(void);
#endif

namespace fury {

// the user's folder (settings, save, screenshots): next to the exe; on Android the app's internal storage
inline std::string userDir() {
#ifdef __ANDROID__
    const char* p = SDL_AndroidGetInternalStoragePath(); return p ? std::string(p) + "/" : std::string();
#else
    char* bp = SDL_GetBasePath(); std::string s = bp ? bp : ""; if (bp) SDL_free(bp); return s;
#endif
}
// Android's back button is the same as Esc
inline void normKey(SDL_Event& e) { if ((e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) && e.key.keysym.sym == SDLK_AC_BACK) { e.key.keysym.sym = SDLK_ESCAPE; e.key.keysym.scancode = SDL_SCANCODE_ESCAPE; } }

// ---- fury.ini: key=value lines under [fury] (the launcher reads it with GetPrivateProfileString); lines not known here are kept
enum { K_LEFT, K_RIGHT, K_JUMP, K_DOWN, K_FIRE, K_N };
static const char* const KEY_NAME[K_N] = {"key_left", "key_right", "key_jump", "key_down", "key_fire"};
static const char* const KEY_DEF[K_N] = {"Left", "Right", "Up", "Down", "Left Ctrl"};
enum { P_JUMP, P_FIRE, P_MENU, P_BACK, P_SETTINGS, P_N };
static const char* const PAD_NAME[P_N] = {"pad_jump", "pad_fire", "pad_start", "pad_back", "pad_menu"};
static const char* const PAD_DEF[P_N] = {"a", "x,righttrigger", "start", "b", "rightstick"};
struct Settings {
    int fullscreen = 0;      // 0 window, 1 fullscreen
    int scale = 0;           // window: 0 = the largest that fits, n = 320*n x 240*n
    int fsW = 0, fsH = 0;    // fullscreen: 0 = the desktop resolution (borderless), else that display mode
    int aspect = 0;          // 0 4:3 (the original monitor), 1 8:5 (square pixels), 2 whole-number scale, 3 fill, 4 16:9 / 5 21:9 wide playfield
    int filter = 0;          // 0 nearest, 1 bilinear, 2 sharp bilinear, 3 bicubic
    int effect = 0;          // 0 none, 1 scanlines, 2 CRT, 3 CRT curved
    int scan = 60, curve = 50, vsync = 1, fps = 0;
    int sound = 1, volume = 100, music = 100, intro = 1, levelSelect = 1, deadzone = 25;
    int touchShow = 1, touchAlpha = 100;
    std::string language, gamedir, keys[K_N], pads[P_N];
    std::vector<std::pair<std::string, std::string>> touchPlace;   // touch_<button>=x,y,size
    std::string path;
    static const int N_FILTER = 4, N_EFFECT = 4, N_ASPECT = 6;
    // the playfield's drawing width: with the 4:3 pixel aspect 240 * aspect ratio (16:9 -> 426, 21:9 -> 560); the menus stay 320
    int canvasW() const { return aspect == 4 ? 426 : aspect == 5 ? 560 : 320; }
    static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
    void apply(const std::string& k, const std::string& s) {
        int v = atoi(s.c_str());
        if (k == "fullscreen") fullscreen = v != 0; else if (k == "scale") scale = clampi(v, 0, 8);
        else if (k == "fs_width") fsW = v; else if (k == "fs_height") fsH = v;
        else if (k == "aspect") aspect = clampi(v, 0, N_ASPECT - 1); else if (k == "filter") filter = clampi(v, 0, 3); else if (k == "effect") effect = clampi(v, 0, 3);
        else if (k == "scanlines") scan = clampi(v, 0, 100); else if (k == "curve") curve = clampi(v, 0, 100);
        else if (k == "vsync") vsync = v != 0; else if (k == "fps") fps = v != 0;
        else if (k == "sound") sound = v != 0; else if (k == "volume") volume = clampi(v, 0, 100); else if (k == "music") music = clampi(v, 0, 100);
        else if (k == "intro") intro = v != 0; else if (k == "levelselect") levelSelect = v != 0; else if (k == "deadzone") deadzone = clampi(v, 0, 90);
        else if (k == "touchshow") touchShow = clampi(v, 0, 2); else if (k == "touchalpha") touchAlpha = clampi(v, 10, 100);
        else if (k == "language") language = s; else if (k == "gamedir") gamedir = s;
        else if (!k.compare(0, 6, "touch_")) { for (auto& p : touchPlace) if (p.first == k) { p.second = s; return; } touchPlace.push_back({k, s}); }
        else { for (int i = 0; i < K_N; i++) if (k == KEY_NAME[i]) keys[i] = s; for (int i = 0; i < P_N; i++) if (k == PAD_NAME[i]) pads[i] = s; }
    }
    void load(const std::string& p) {
        path = p;
        for (int i = 0; i < K_N; i++) keys[i] = KEY_DEF[i];
        for (int i = 0; i < P_N; i++) pads[i] = PAD_DEF[i];
        FILE* f = fopen(p.c_str(), "r");
        if (!f) { migrate(); return; }
        char line[512];
        while (fgets(line, sizeof line, f)) {
            char* eq = strchr(line, '='); if (!eq || line[0] == '[' || line[0] == '#') continue;
            *eq = 0; std::string v = eq + 1; while (!v.empty() && (v.back() == '\n' || v.back() == '\r')) v.pop_back();
            apply(line, v);
        }
        fclose(f);
    }
    // the settings of version 1.0.0 (fury_settings.ini, the old in-game launcher) carried over once
    void migrate() {
        std::string old = path.substr(0, path.find_last_of("/\\") + 1) + "fury_settings.ini";
        FILE* f = fopen(old.c_str(), "r"); if (!f) return;
        char line[512]; int of = -1, mode = -1;
        while (fgets(line, sizeof line, f)) {
            char* eq = strchr(line, '='); if (!eq) continue; *eq = 0; std::string v = eq + 1; while (!v.empty() && (v.back() == '\n' || v.back() == '\r')) v.pop_back();
            std::string k = line; int n = atoi(v.c_str());
            if (k == "mode") mode = n; else if (k == "filter") of = n; else if (k == "scanlines") set("scanlines", n); else if (k == "curve") set("curve", n);
            else if (k == "aspect" || k == "vsync" || k == "intro") set(k, n); else if (k == "gamedir") setStr("gamedir", v);
        }
        fclose(f);
        if (mode >= 0) set("fullscreen", mode != 0);
        if (of >= 0) { static const int F[6] = {0, 1, 2, 0, 1, 2}, E[6] = {0, 0, 0, 1, 2, 3}; set("filter", F[clampi(of, 0, 5)]); set("effect", E[clampi(of, 0, 5)]); }
    }
    void setStr(const std::string& key, const std::string& val) {
        apply(key, val);
        if (path.empty()) return;
        std::vector<std::string> lines; char b[600];
        FILE* f = fopen(path.c_str(), "r"); if (f) { while (fgets(b, sizeof b, f)) { std::string l = b; while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back(); lines.push_back(l); } fclose(f); }
        bool found = false;
        for (auto& l : lines) if (!l.compare(0, key.size() + 1, key + "=")) { l = key + "=" + val; found = true; }
        if (!found) { if (lines.empty()) lines.push_back("[fury]"); lines.push_back(key + "=" + val); }
        f = fopen(path.c_str(), "w"); if (!f) return;
        for (auto& l : lines) fprintf(f, "%s\n", l.c_str());
        fclose(f);
    }
    void set(const std::string& key, int v) { setStr(key, std::to_string(v)); }
    bool bound(int action, const Uint8* k) const { SDL_Scancode sc = SDL_GetScancodeFromName(keys[action].c_str()); return sc != SDL_SCANCODE_UNKNOWN && k[sc]; }
    // is this key held, by the name the launcher stored (SDL key names) or by the built-in alternative keys?
    bool held(int action, const Uint8* k) const {
        SDL_Scancode sc = SDL_GetScancodeFromName(keys[action].c_str());
        if (sc != SDL_SCANCODE_UNKNOWN && k[sc]) return true;
        switch (action) {
            case K_LEFT: return k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A];
            case K_RIGHT: return k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D];
            case K_JUMP: return k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W] || k[SDL_SCANCODE_SPACE];
            case K_DOWN: return k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S];
            default: return k[SDL_SCANCODE_F] || k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RETURN];
        }
    }
};

static const char* const FILTER_NAME[4] = {"Nearest", "Bilinear", "Sharp bilinear", "Bicubic"};
static const char* const EFFECT_NAME[4] = {"None", "Scanlines", "CRT", "CRT curved"};

// ---- the touch buttons (Android; on the desktop from the first touch): the pad bottom left, jump and fire on the right, Esc (the game's
// own menu) top left and the settings menu (Android) top right. Every one can be moved and resized (edit mode), kept in fury.ini.
enum { TB_PAD, TB_JUMP, TB_FIRE, TB_ESC, TB_MENU, TB_N };
static const char* const TB_KEY[TB_N] = {"touch_pad", "touch_jump", "touch_fire", "touch_esc", "touch_menu"};
struct Touch {
    Settings* cfg = nullptr;
    bool shown = false, padInUse = false, hasMenu = false;
    int ow = 1, oh = 1;
    struct F { SDL_FingerID id; float x, y; int role; };
    std::vector<F> fingers;
    bool up = false, down = false, left = false, right = false, jump = false, fire = false;
    struct Place { float x = 0, y = 0; int size = 0; } place[TB_N];
    Uint32 revealUntil = 0;
    // edit mode: drag a button, - / + resize the one touched last, DEFAULT, DONE
    bool editOn = false; int editSel = -1; bool editHeld = false; SDL_FingerID editFinger = 0; float editDx = 0, editDy = 0;
    enum { E_LESS, E_MORE, E_RESET, E_DONE, E_N };

    void loadPlaces() {
        for (int k = 0; k < TB_N; k++) place[k].size = 0;
        if (!cfg) return;
        for (auto& p : cfg->touchPlace) for (int k = 0; k < TB_N; k++) {
            if (p.first != TB_KEY[k]) continue;
            int x, y, z; if (sscanf(p.second.c_str(), "%d,%d,%d", &x, &y, &z) != 3 || x < 0 || x > 1000 || y < 0 || y > 1000 || z < 50 || z > 200) continue;
            place[k].x = x / 1000.0f; place[k].y = y / 1000.0f; place[k].size = z;
        }
    }
    float unit() const {   // the screen height, at most 2.9 inches (tablets: thumb-sized buttons)
        float s = (float)std::min(ow, oh), dpi = 0;
#ifdef __ANDROID__
        float d, h, v; if (SDL_GetDisplayDPI(0, &d, &h, &v) == 0 && v > 100) dpi = v;
#endif
        return dpi > 0 && s > 2.9f * dpi ? 2.9f * dpi : s;
    }
    SDL_FRect rect(int k) const {
        float s = unit(); SDL_FRect a{0, 0, 0, 0};
        switch (k) {
            case TB_PAD: a = {0.06f * s, oh - 0.62f * s, 0.56f * s, 0.56f * s}; break;
            case TB_JUMP: a = {ow - 0.40f * s, oh - 0.38f * s, 0.32f * s, 0.32f * s}; break;
            case TB_FIRE: a = {ow - 0.40f * s, oh - 0.76f * s, 0.32f * s, 0.32f * s}; break;
            case TB_ESC: a = {0.03f * s, 0.03f * s, 0.13f * s, 0.13f * s}; break;
            case TB_MENU: a = {ow - 0.16f * s, 0.03f * s, 0.13f * s, 0.13f * s}; break;
        }
        if (place[k].size) {
            a.w *= place[k].size / 100.0f; a.h *= place[k].size / 100.0f;
            a.x = place[k].x * ow - a.w / 2; a.y = place[k].y * oh - a.h / 2;
            a.x = std::max(0.0f, std::min(a.x, ow - a.w)); a.y = std::max(0.0f, std::min(a.y, oh - a.h));
        }
        return a;
    }
    bool visible() const { int sh = cfg ? cfg->touchShow : 1; return sh == 2 || (sh == 1 && !padInUse); }
    static bool inRect(float x, float y, SDL_FRect r) { return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h; }
    bool nearBtn(float x, float y, int k, float more) const {
        SDL_FRect r = rect(k); float dx = r.w * (more - 1) / 2, dy = r.h * (more - 1) / 2;
        return x >= r.x - dx && x <= r.x + r.w + dx && y >= r.y - dy && y <= r.y + r.h + dy;
    }
    int roleAt(float x, float y) {
        if (!visible()) { bool was = (Sint32)(revealUntil - SDL_GetTicks()) > 0; revealUntil = SDL_GetTicks() + 4000; return was && hasMenu && nearBtn(x, y, TB_MENU, 1.2f) ? TB_MENU : -1; }
        if (nearBtn(x, y, TB_ESC, 1.1f)) return TB_ESC;
        if (hasMenu && nearBtn(x, y, TB_MENU, 1.1f)) return TB_MENU;
        if (nearBtn(x, y, TB_JUMP, 1.2f)) return TB_JUMP;
        if (nearBtn(x, y, TB_FIRE, 1.2f)) return TB_FIRE;
        if (nearBtn(x, y, TB_PAD, 1.35f)) return TB_PAD;
        return -1;
    }
    // returns: 1 = the Esc button was let go (the caller sends Esc), 2 = the settings menu was asked for
    int event(const SDL_Event& e) {
        if (e.type == SDL_CONTROLLERBUTTONDOWN || (e.type == SDL_CONTROLLERAXISMOTION && std::abs(e.caxis.value) > 16000)) padInUse = true;
        if (e.type != SDL_FINGERDOWN && e.type != SDL_FINGERMOTION && e.type != SDL_FINGERUP) return 0;
        shown = true;
        float x = e.tfinger.x * ow, y = e.tfinger.y * oh;
        auto it = std::find_if(fingers.begin(), fingers.end(), [&](const F& f) { return f.id == e.tfinger.fingerId; });
        if (e.type == SDL_FINGERDOWN) { padInUse = false; if (it == fingers.end()) fingers.push_back({e.tfinger.fingerId, x, y, roleAt(x, y)}); return 0; }
        if (it == fingers.end()) return 0;
        it->x = x; it->y = y;
        if (e.type == SDL_FINGERUP) {
            int r = it->role; fingers.erase(it);
            if (r == TB_ESC && nearBtn(x, y, TB_ESC, 1.3f)) return 1;
            if (r == TB_MENU && nearBtn(x, y, TB_MENU, 1.3f)) return 2;
        }
        return 0;
    }
    void reset() { fingers.clear(); update(); }
    void update() {
        up = down = left = right = jump = fire = false;
        SDL_FRect p = rect(TB_PAD); float cx = p.x + p.w / 2, cy = p.y + p.h / 2, r = p.w / 2;
        for (auto& f : fingers) {
            if (f.role == TB_PAD) {   // 8 directions (diagonal on the borders of the 22.5 degree sectors)
                float dx = f.x - cx, dy = f.y - cy, d = std::sqrt(dx * dx + dy * dy);
                if (d > r * 0.18f) { if (dx < -0.38f * d) left = true; if (dx > 0.38f * d) right = true; if (dy < -0.38f * d) up = true; if (dy > 0.38f * d) down = true; }
            }
            if (f.role == TB_JUMP) jump = true;
            if (f.role == TB_FIRE) fire = true;
        }
    }
    SDL_FRect editRect(int k) const {
        float s = unit(), h = 0.13f * s, small = 0.16f * s, wide = 0.44f * s, gap = 0.03f * s, x = (ow - 2 * small - 2 * wide - 3 * gap) / 2;
        return {x + (k == E_LESS ? 0 : k == E_MORE ? small + gap : k == E_RESET ? 2 * (small + gap) : 2 * (small + gap) + wide + gap), 0.45f * oh, k <= E_MORE ? small : wide, h};
    }
    void editTake(int k) { if (place[k].size) return; SDL_FRect b = rect(k); place[k].x = (b.x + b.w / 2) / ow; place[k].y = (b.y + b.h / 2) / oh; place[k].size = 100; }
    // returns true when the player is done (the places are saved)
    bool editEvent(const SDL_Event& e) {
        if (e.type == SDL_KEYDOWN && (e.key.keysym.scancode == SDL_SCANCODE_AC_BACK || e.key.keysym.scancode == SDL_SCANCODE_ESCAPE)) return editDone();
        if (e.type != SDL_FINGERDOWN && e.type != SDL_FINGERMOTION && e.type != SDL_FINGERUP) return false;
        float x = e.tfinger.x * ow, y = e.tfinger.y * oh;
        if (e.type == SDL_FINGERDOWN && !editHeld) {
            for (int k = 0; k < E_N; k++) {
                if (!inRect(x, y, editRect(k))) continue;
                if (k == E_DONE) return editDone();
                if (k == E_RESET) { for (auto& p : place) p.size = 0; editSel = -1; return false; }
                if (editSel < 0) return false;
                editTake(editSel); place[editSel].size = std::max(50, std::min(200, place[editSel].size + (k == E_MORE ? 10 : -10)));
                return false;
            }
            for (int k = TB_N - 1; k >= 0; k--) {
                if (k == TB_MENU && !hasMenu) continue;
                if (!nearBtn(x, y, k, 1.1f)) continue;
                SDL_FRect b = rect(k); editSel = k; editHeld = true; editFinger = e.tfinger.fingerId; editDx = b.x + b.w / 2 - x; editDy = b.y + b.h / 2 - y;
                return false;
            }
        } else if (editHeld && e.tfinger.fingerId == editFinger) {
            SDL_FRect b = rect(editSel);
            float cx = std::max(b.w / 2, std::min(x + editDx, ow - b.w / 2)), cy = std::max(b.h / 2, std::min(y + editDy, oh - b.h / 2));
            if (place[editSel].size || std::hypot(cx - b.x - b.w / 2, cy - b.y - b.h / 2) > 0.02f * unit()) { editTake(editSel); place[editSel].x = cx / ow; place[editSel].y = cy / oh; }
            if (e.type == SDL_FINGERUP) editHeld = false;
        }
        return false;
    }
    bool editDone() {
        editOn = false; editHeld = false;
        for (int k = 0; k < TB_N; k++) {
            char t[40] = "";
            if (place[k].size) snprintf(t, sizeof t, "%d,%d,%d", (int)(place[k].x * 1000 + 0.5f), (int)(place[k].y * 1000 + 0.5f), place[k].size);
            if (cfg) cfg->setStr(TB_KEY[k], t);
        }
        return true;
    }
    static void label(SDL_Renderer* r, const char* s, float cx, float cy, float px) { SDL_SetRenderDrawColor(r, 255, 255, 255, 230); osd_text(r, T(s), cx, cy, px); }
    void draw(SDL_Renderer* r) {
        osd_right = 0;
        if (!shown && !editOn) return;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        bool on[TB_N] = {};
        for (auto& f : fingers) if (f.role >= 0) on[f.role] = true;
        touchart_alpha = editOn ? 255 : (cfg ? cfg->touchAlpha : 100) * 255 / 100;
        const Uint32 GLASS = 0xB8C4E8;
        for (int k = 0; k < TB_N; k++) {
            if (k == TB_MENU && !hasMenu) continue;
            if (!editOn && !visible() && !(k == TB_MENU && (Sint32)(revealUntil - SDL_GetTicks()) > 0)) continue;
            SDL_FRect b = rect(k); bool sel = editOn && k == editSel;
            if (k == TB_PAD) {   // four arrows in a cross
                float c = b.w / 3;
                SDL_FRect u = {b.x + c, b.y, c, c}, d = {b.x + c, b.y + 2 * c, c, c}, l = {b.x, b.y + c, c, c}, rr = {b.x + 2 * c, b.y + c, c, c};
                touchart_button(r, u, 0.45f, TA_UP, up || sel, GLASS); touchart_button(r, d, 0.45f, TA_DOWN, down || sel, GLASS);
                touchart_button(r, l, 0.45f, TA_LEFT, left || sel, GLASS); touchart_button(r, rr, 0.45f, TA_RIGHT, right || sel, GLASS);
            } else if (k == TB_JUMP) touchart_button(r, b, 1, TA_UP, on[k] || sel, 0x58A8FF);
            else if (k == TB_FIRE) touchart_button(r, b, 1, TA_FIRE, on[k] || sel, 0xFF8A30);
            else if (k == TB_ESC) touchart_button(r, b, 1, TA_CLOSE, on[k] || sel, GLASS);
            else { touchart_button(r, b, 1, TA_SLIDERS, on[k] || sel, GLASS); if (b.x > ow / 2 && b.y < 0.1f * oh) osd_right = ow - b.x; }
        }
        touchart_alpha = 255;
        if (editOn) {
            static const char* const lab[E_N] = {"-", "+", "DEFAULT", "DONE"};
            float px = unit() / 190;
            for (int k = 0; k < E_N; k++) { SDL_FRect b = editRect(k); touchart_button(r, b, 1, TA_NONE, k == E_DONE, k == E_DONE ? 0xFF8A30 : GLASS); label(r, lab[k], b.x + b.w / 2, b.y + b.h / 2, k <= E_MORE ? px * 1.6f : px); }
            label(r, "DRAG THE BUTTONS WHERE YOU WANT THEM", ow / 2.0f, 0.45f * oh - 0.10f * unit(), px);
            label(r, "- AND +: THE SIZE OF THE ONE TOUCHED LAST", ow / 2.0f, 0.45f * oh + 0.21f * unit(), px * 0.8f);
        }
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }
};

// ---- the window
struct Video {
    static const int W = 320, H = 200;
    SDL_Window* win = nullptr; SDL_Renderer* ren = nullptr; SDL_Texture* tex = nullptr; SDL_Texture* up = nullptr;
    Settings* cfg = nullptr; bool headless = false, bench = false; int texW = W, upW = 0, upMode = -1;
    Touch touch;
    std::vector<uint32_t> last; int lastW = W;   // the last picture: redrawn while the settings menu holds the game, F12 saves it
    std::function<void(int, int)> onVolume;       // Ctrl+Up / Ctrl+Down: (master, music)

    bool init(Settings& s, bool hl, bool benchmark = false) {
        cfg = &s; headless = hl; bench = benchmark; touch.cfg = &s; touch.loadPlaces();
#ifdef __ANDROID__
        touch.shown = true; touch.hasMenu = true;
        win = SDL_CreateWindow("Fury of the Furries " FURY_VERSION, 0, 0, 0, 0, SDL_WINDOW_FULLSCREEN);   // no status or navigation bar
#else
        int ww = 960, wh = 720; windowSize(ww, wh);
        win = SDL_CreateWindow("Fury of the Furries " FURY_VERSION, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ww, wh, SDL_WINDOW_RESIZABLE | (hl ? SDL_WINDOW_HIDDEN : 0));
#endif
        if (getenv("FURY_TOUCH")) touch.shown = true;      // tests: the touch buttons on the desktop too
        if (getenv("FURY_TOUCHMENU")) touch.hasMenu = true;
        if (!win) return false;
        bool vs = s.vsync && !bench;
        ren = SDL_CreateRenderer(win, -1, hl ? SDL_RENDERER_SOFTWARE : (SDL_RENDERER_ACCELERATED | (vs ? SDL_RENDERER_PRESENTVSYNC : 0)));
        if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!ren) return false;
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
        osd_fps = s.fps;
        if (!hl) apply();
        return tex != nullptr;
    }
    void windowSize(int& w, int& h) const {   // 4:3: 320*k x 240*k; scale 0 = the largest whole multiple that fits in 90% of the desktop
        SDL_DisplayMode dm; int dw = 1920, dh = 1080; if (SDL_GetDesktopDisplayMode(0, &dm) == 0) { dw = dm.w; dh = dm.h; }
        int k = cfg->scale; if (k <= 0) { k = std::max(1, std::min(dw * 9 / 10 / 320, dh * 9 / 10 / 240)); }
        w = 320 * k; h = 240 * k;
    }
    void apply() {
        if (!win || headless) return;
#ifdef __ANDROID__
        SDL_RenderSetVSync(ren, cfg->vsync && !bench ? 1 : 0); return;
#else
        if (!cfg->fullscreen) { SDL_SetWindowFullscreen(win, 0); int w, h; windowSize(w, h); SDL_SetWindowSize(win, w, h); SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); SDL_ShowCursor(1); }
        else if (cfg->fsW <= 0 || cfg->fsH <= 0) { SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN_DESKTOP); SDL_ShowCursor(0); }
        else {
            SDL_DisplayMode want{}, got{}; want.w = cfg->fsW; want.h = cfg->fsH;
            if (SDL_GetClosestDisplayMode(SDL_GetWindowDisplayIndex(win), &want, &got)) SDL_SetWindowDisplayMode(win, &got);
            SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN); SDL_ShowCursor(0);
        }
        SDL_RenderSetVSync(ren, cfg->vsync && !bench ? 1 : 0);
#endif
    }
    void toggleFullscreen() { cfg->set("fullscreen", !cfg->fullscreen); apply(); }
    void show(const char* fmt, const char* a, const char* b = nullptr) { char t[160]; snprintf(t, sizeof t, fmt, T(a), b ? T(b) : ""); osd_show(t); }
    void setFilter(int f) { cfg->set("filter", f); show("%s: %s", "Filter", FILTER_NAME[f]); }
    void setEffect(int e) { cfg->set("effect", e); show("%s: %s", "Effect", EFFECT_NAME[e]); }
    // The keys of the picture, the same in every port: Insert / Delete = next / previous scaling filter, Home / End = next / previous effect,
    // Page Up / Page Down = effect strength (with Shift: the curvature of the curved CRT); F11 / Alt+Enter fullscreen, Ctrl+F11 FPS,
    // F12 screenshot, Ctrl+Up / Ctrl+Down volume. Returns true when the key was used.
    bool key(const SDL_Event& e) {
        if (e.type != SDL_KEYDOWN) return false;
        const SDL_Keysym& k = e.key.keysym; bool rep = e.key.repeat != 0, ctrl = (k.mod & KMOD_CTRL) != 0;
        static const int order[4] = {0, 2, 1, 3};   // from hard to soft
        switch (k.scancode) {
            case SDL_SCANCODE_F11:
                if (rep) return true;
                if (ctrl) { cfg->set("fps", !cfg->fps); osd_fps = cfg->fps; } else toggleFullscreen();
                return true;
            case SDL_SCANCODE_RETURN: if (k.mod & KMOD_ALT) { if (!rep) toggleFullscreen(); return true; } return false;
            case SDL_SCANCODE_F12: if (!rep) screenshot(); return true;
            case SDL_SCANCODE_INSERT: case SDL_SCANCODE_DELETE: {
                if (rep) return true;
                int i = 0; while (i < 3 && order[i] != cfg->filter) i++;
                setFilter(order[(i + (k.scancode == SDL_SCANCODE_INSERT ? 1 : 3)) % 4]); return true;
            }
            case SDL_SCANCODE_HOME: case SDL_SCANCODE_END:
                if (!rep) setEffect((cfg->effect + (k.scancode == SDL_SCANCODE_HOME ? 1 : 3)) % 4);
                return true;
            case SDL_SCANCODE_PAGEUP: case SDL_SCANCODE_PAGEDOWN: {
                bool bend = (k.mod & KMOD_SHIFT) != 0; int v = (bend ? cfg->curve : cfg->scan) + (k.scancode == SDL_SCANCODE_PAGEUP ? 5 : -5);
                v = std::max(0, std::min(100, v)); cfg->set(bend ? "curve" : "scanlines", v);
                char t[120];
                if (!cfg->effect) snprintf(t, sizeof t, "%s", T("No effect is on (Home)")); else snprintf(t, sizeof t, "%s: %d%%", T(bend ? "Curvature" : "Effect strength"), v);
                osd_show(t); return true;
            }
            case SDL_SCANCODE_UP: case SDL_SCANCODE_DOWN: {
                if (!ctrl) return false;
                int v = std::max(0, std::min(100, cfg->volume + (k.scancode == SDL_SCANCODE_UP ? 10 : -10)));
                cfg->set("volume", v); if (onVolume) onVolume(cfg->volume, cfg->music);
                char t[96]; snprintf(t, sizeof t, "%s: %d%%", T("Volume"), v); osd_show(t); return true;
            }
            default: return false;
        }
    }
    void screenshot() {
        if (last.empty()) return;
        std::string d = userDir() + "screenshots"; FURY_MKDIR(d.c_str());
        char name[64]; time_t t = time(nullptr); strftime(name, sizeof name, "/fury_%Y%m%d_%H%M%S.bmp", localtime(&t));
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom(last.data(), lastW, H, 32, lastW * 4, SDL_PIXELFORMAT_ARGB8888);
        if (s) { int ok = SDL_SaveBMP(s, (d + name).c_str()); SDL_FreeSurface(s); osd_show(T(ok == 0 ? "Screenshot saved" : "The screenshot could not be saved")); }
    }

    SDL_Rect destRect(int ow, int oh, int w) const {   // w: the picture's width (320 or the wide playfield)
        SDL_Rect d{0, 0, ow, oh};
        if (cfg->aspect == 3) return d;
        if (cfg->aspect == 2 && ow >= w && oh >= H) { int k = std::max(1, std::min(ow / w, oh / H)); d.w = w * k; d.h = H * k; }
        else {
            double ar = cfg->aspect == 1 ? 1.6 * w / W : 4.0 / 3.0 * w / W;   // 4:3 pixel aspect (the wide picture too); 8:5 square pixels
            d.w = ow; d.h = (int)(ow / ar + 0.5);
            if (d.h > oh) { d.h = oh; d.w = (int)(oh * ar + 0.5); }
        }
        d.x = (ow - d.w) / 2; d.y = (oh - d.h) / 2; return d;
    }
    void present(const uint32_t* px, int w = W) {
        if (px != last.data()) { last.assign(px, px + w * H); lastW = w; }
        if (w != texW || !tex) { if (tex) SDL_DestroyTexture(tex); tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, H); texW = w; }
        SDL_UpdateTexture(tex, nullptr, px, w * 4);
        int ow = 0, oh = 0; SDL_GetRendererOutputSize(ren, &ow, &oh);
        touch.ow = ow; touch.oh = oh;
        SDL_Rect d = destRect(ow, oh, w);
        SDL_SetRenderTarget(ren, nullptr); SDL_RenderSetScale(ren, 1, 1); SDL_RenderSetViewport(ren, nullptr);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren);
        int f = cfg->filter;
        SDL_Texture* src = tex; SDL_Rect sr{0, 0, w, H};
        SDL_SetTextureScaleMode(tex, f == 1 ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        if (f == 2 || f == 3) {   // sharp bilinear: 4x with nearest, then smoothed the rest of the way; bicubic: 4x bicubic on the CPU
            if (!up || upW != w || upMode != f) {
                if (up) SDL_DestroyTexture(up);
                up = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, f == 2 ? SDL_TEXTUREACCESS_TARGET : SDL_TEXTUREACCESS_STREAMING, w * 4, H * 4);
                if (up) SDL_SetTextureScaleMode(up, SDL_ScaleModeLinear); upW = w; upMode = f;
            }
            if (up && f == 2 && SDL_SetRenderTarget(ren, up) == 0) { SDL_RenderCopy(ren, tex, nullptr, nullptr); SDL_SetRenderTarget(ren, nullptr); src = up; sr = {0, 0, w * 4, H * 4}; }
            else if (up && f == 3) { void* p; int pitch; if (SDL_LockTexture(up, nullptr, &p, &pitch) == 0) { bicubic4(px, w, w, H, p, pitch); SDL_UnlockTexture(up); src = up; sr = {0, 0, w * 4, H * 4}; } }
        }
        crt_effect = cfg->effect; crt_strength = cfg->scan; crt_curve = cfg->curve;
        if (cfg->effect) {   // crt.c works in game pixels scaled to the window: the scale and the viewport put it in the picture's rectangle
            float sx = d.w / (float)w, sy = d.h / (float)H;
            SDL_RenderSetScale(ren, sx, sy);
            SDL_Rect vp{(int)std::lround(d.x / sx), (int)std::lround(d.y / sy), w, H};
            SDL_RenderSetViewport(ren, &vp);
            crt_present(ren, src, &sr, w, H);
            SDL_RenderSetViewport(ren, nullptr); SDL_RenderSetScale(ren, 1, 1);
        } else SDL_RenderCopy(ren, src, &sr, &d);
        touch.draw(ren);
        osd_fps = cfg->fps;
        osd_draw(ren);
        if (const char* vs = getenv("FURY_VIDEOSHOT")) {   // tests: the final picture (filtered, scaled) as PPM
            std::vector<uint32_t> rb((size_t)ow * oh);
            if (SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, rb.data(), ow * 4) == 0) {
                FILE* fo = fopen(vs, "wb"); if (fo) { fprintf(fo, "P6\n%d %d\n255\n", ow, oh); for (uint32_t c : rb) { fputc((c >> 16) & 255, fo); fputc((c >> 8) & 255, fo); fputc(c & 255, fo); } fclose(fo); }
            }
        }
        SDL_RenderPresent(ren);
    }
    void redraw() { if (!last.empty()) { std::vector<uint32_t> c = last; present(c.data(), lastW); } }
    void destroy() {
        crt_reset();
        if (up) SDL_DestroyTexture(up); if (tex) SDL_DestroyTexture(tex);
        if (ren) SDL_DestroyRenderer(ren); if (win) SDL_DestroyWindow(win);
        up = tex = nullptr; ren = nullptr; win = nullptr;
    }
};

// ---- the controller (SDL_GameController): directions = d-pad or left stick; the buttons as fury.ini pad_*= lists them
// (SDL names, comma separated: a, b, x, y, back, guide, start, leftstick, rightstick, leftshoulder, rightshoulder, dp*, lefttrigger, righttrigger)
struct Pad {
    SDL_GameController* gc = nullptr; Settings* cfg = nullptr; Touch* touch = nullptr;
    bool up = false, down = false, left = false, right = false, jump = false, fire = false, a = false, b = false, y = false, start = false, back = false;
    void open() {
        if (gc) return;
        for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) { gc = SDL_GameControllerOpen(i); if (gc) return; }
    }
    static void pushKey(SDL_Keycode sym, SDL_Scancode sc) {
        SDL_Event k{}; k.type = SDL_KEYDOWN; k.key.state = SDL_PRESSED; k.key.keysym.sym = sym; k.key.keysym.scancode = sc; SDL_PushEvent(&k);
        k.type = SDL_KEYUP; k.key.state = SDL_RELEASED; SDL_PushEvent(&k);
    }
    // is this controller button one of the action's buttons?
    bool is(int action, int button) const {
        const char* n = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)button);
        if (!n || !cfg) return false;
        const std::string& l = cfg->pads[action]; size_t p = 0, ln = strlen(n);
        while (p <= l.size()) { size_t e = l.find(',', p); if (e == std::string::npos) e = l.size(); if (e - p == ln && !l.compare(p, ln, n)) return true; p = e + 1; }
        return false;
    }
    bool held(int action) const {
        if (!gc || !cfg) return false;
        for (int bt = 0; bt < SDL_CONTROLLER_BUTTON_MAX; bt++) if (SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)bt) && is(action, bt)) return true;
        const std::string& l = cfg->pads[action];
        if (l.find("righttrigger") != std::string::npos && SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000) return true;
        if (l.find("lefttrigger") != std::string::npos && SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000) return true;
        return false;
    }
    void handle(const SDL_Event& e) {
        if (touch) {
            int r = touch->event(e);
            if (r == 1) pushKey(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE);            // the Esc button: the game's own menu
            if (r == 2) openMenu();
        }
        if (e.type == SDL_CONTROLLERBUTTONDOWN && is(P_SETTINGS, e.cbutton.button)) openMenu();
        if (e.type == SDL_CONTROLLERDEVICEADDED) open();
        else if (e.type == SDL_CONTROLLERDEVICEREMOVED && gc && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gc)) == e.cdevice.which) { SDL_GameControllerClose(gc); gc = nullptr; open(); }
    }
    static void openMenu() {
#ifdef __ANDROID__
        android_open_menu();
#endif
    }
    std::string name() const { const char* n = gc ? SDL_GameControllerName(gc) : nullptr; return n ? n : ""; }
    void poll() {
        up = down = left = right = jump = fire = a = b = y = start = back = false;
        if (touch) { touch->update(); up = touch->up; down = touch->down; left = touch->left; right = touch->right; jump = touch->jump; a = touch->jump; fire = touch->fire; }
        if (!gc) return;
        double dz = cfg ? std::max(10, cfg->deadzone) / 100.0 : 0.25;
        double ax = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0, ay = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0;
        auto bt = [&](SDL_GameControllerButton x) { return SDL_GameControllerGetButton(gc, x) != 0; };
        left |= bt(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || ax < -dz; right |= bt(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || ax > dz;
        up |= bt(SDL_CONTROLLER_BUTTON_DPAD_UP) || ay < -dz; down |= bt(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ay > dz;
        jump |= held(P_JUMP); fire |= held(P_FIRE);
        a |= jump || bt(SDL_CONTROLLER_BUTTON_A); b |= held(P_BACK); y |= bt(SDL_CONTROLLER_BUTTON_Y);
        start |= held(P_MENU); back |= bt(SDL_CONTROLLER_BUTTON_BACK);
    }
};

// ---- the drop-down settings menu of the Android version (PlayMenu.java; the small button at the top right, or the controller's menu
// button): the game stands still while it is open and every choice shows on the picture at once. Java sends "key = value" through
// android.c as an event of its own; "menu" = 1 / 0: opened / closed, "edit" = 1: move the touch buttons.
#ifdef __ANDROID__
}  // namespace fury
extern "C" Uint32 setting_event;       // android.c
namespace fury {
#else
inline Uint32 setting_event = 0;
#endif
inline int menuState = 0;              // 1: the menu is open, 2: the touch buttons are being moved
inline std::function<void(int, int)> volumeHook;
inline void applySetting(Video& v, const char* k, int val) {
    std::string key = k;
    if (key == "menu") { if (menuState != 2 || val) menuState = val; return; }
    if (key == "edit") { menuState = 2; v.touch.editOn = true; v.touch.editSel = -1; return; }
    if (key == "filter" || key == "effect" || key == "scanlines" || key == "curve" || key == "fps" || key == "touchshow" || key == "touchalpha" || key == "volume" || key == "music" || key == "aspect") {
        v.cfg->set(key, val);
        if ((key == "volume" || key == "music") && v.onVolume) v.onVolume(v.cfg->volume, v.cfg->music);
    }
}
inline void menuLoop(Video& v) {
    v.touch.reset();
    while (menuState) {
        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 30)) do {
            if (e.type == SDL_QUIT) { menuState = 0; SDL_PushEvent(&e); break; }
            if (setting_event && e.type == setting_event) { applySetting(v, (const char*)e.user.data1, e.user.code); SDL_free(e.user.data1); }
            else if (menuState == 2) { normKey(e); if (v.touch.editEvent(e)) menuState = 0; }
        } while (menuState && SDL_PollEvent(&e));
        v.redraw();
    }
    v.touch.reset();
}
// one event: is it a setting from the menu? (then it is handled, and while the menu is open the game waits here)
inline bool settingEvent(Video& v, const SDL_Event& e) {
    if (!setting_event || e.type != setting_event) return false;
    applySetting(v, (const char*)e.user.data1, e.user.code); SDL_free(e.user.data1);
    if (menuState) menuLoop(v);
    return true;
}

}  // namespace fury
