// Fury of the Furries - natív (SDL2) újraimplementáció, első váz
// Használat: fury.exe [játékmappa] [pályaszám]
#include <SDL.h>
#include "game.hpp"
#include "audio.hpp"
// idle_anim.hpp: a régi, véletlenszerű üresjárati tábla - helyette idle8710.inc (gépi átírás)
#include "explode_tab.hpp"
#include "frontend.hpp"
#include <map>
#include <algorithm>
#include <set>
#include <array>
#include <memory>
#ifdef __ANDROID__
#include <sys/stat.h>
#endif

using namespace fury;

static const int VH = 200;   // DOS: a játéktér teljes 320x200, az állapotjelző ráfestve alul (átlátszó háttér)
static const int SW = 320, SH = 200, FPS = 35, MAXW = 560;   // MAXW: a széles (21:9) játéktér rajzszélessége   // az eredeti képkocka-sync: számláló >= 200 és mod 114 == 109 -> ~2 VGA-visszafutás (70 Hz) = ~35 kocka/mp

struct Assets {
    std::string dir;
    std::map<int, Image> decor, spr;         // decor[1..10], spr[0] = SPR00, spr[1..10] = SPRnnB
    const Image* getDecor(int world) {
        int k = world + 1; auto it = decor.find(k);
        if (it == decor.end()) { char n[64]; snprintf(n, sizeof n, "/DEC/DECOR%02d.LBM", k); it = decor.emplace(k, loadILBM(dir + n)).first; }
        return &it->second;
    }
    const Image* getSpr(int idx) {
        auto it = spr.find(idx);
        if (it == spr.end()) { char n[64]; if (idx == 0) snprintf(n, sizeof n, "/SPR/SPR00.LBM"); else if (idx >= 100) snprintf(n, sizeof n, "/SPR/SPR%02dA.LBM", idx - 100); else snprintf(n, sizeof n, "/SPR/SPR%02dB.LBM", idx); it = spr.emplace(idx, loadILBM(dir + n)).first; }
        return &it->second;
    }
};

static uint32_t rgb(const uint8_t* c) { return 0xFF000000u | (c[0] << 16) | (c[1] << 8) | c[2]; }

struct Canvas {
    uint32_t px[MAXW * SH]; int w = SW;   // w: a rajzszélesség (320, széles képaránynál 426 / 560); a sorhossz is w
    void put(int x, int y, uint32_t c) { if ((unsigned)x < (unsigned)w && (unsigned)y < SH) px[y * w + x] = c; }
    // maszkolt sprite: forrás (sx,sy,w,h) a lapon, maszk a (sx, sy+maskDy) helyen (fehér = átlátszatlan)
    // pal: ha meg van adva, a színek innen jönnek (a maszk továbbra is a lap saját palettája szerint)
    void blit(const Image& sh, int sx, int sy, int w, int h, int maskDy, int dx, int dy, const uint8_t (*pal)[3] = nullptr) {
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int X = sx + x, Y = sy + y, MY = sy + y + maskDy;
            if (X < 0 || Y < 0 || X >= sh.w || Y >= sh.h || MY < 0 || MY >= sh.h) continue;
            if (!sh.whiteish(sh.at(X, MY))) continue;
            put(dx + x, dy + y, rgb(pal ? pal[sh.at(X, Y)] : sh.pal[sh.at(X, Y)]));
        }
    }
};



#ifdef _WIN32
extern "C" int launcher_main(void);   // launcher.c
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
    // One program: started plainly it is the launcher, whose Play starts it again with --play (a process of its own).
    if (argc < 2 || !strcmp(argv[1], "--launcher") || strstr(argv[1], "-template") || !strcmp(argv[1], "--import-texts") || !strcmp(argv[1], "--import")) return launcher_main();
#endif
    // options (the rest is the old positional form used by the tests: [game folder] [level] [frames] [picture.ppm])
    bool benchMode = false, touchEdit = false; int tuneFps = 0;
    std::vector<char*> av{argv[0]};
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--play")) continue;
        if (!strcmp(argv[i], "--benchmark")) { benchMode = true; continue; }
        if (!strcmp(argv[i], "--touch-edit")) { touchEdit = true; continue; }   // the launcher: only moving the touch buttons, then back
        if (!strcmp(argv[i], "--tune") && i + 1 < argc) { benchMode = true; tuneFps = std::max(1, atoi(argv[++i])); continue; }
        av.push_back(argv[i]);
    }
    argc = (int)av.size(); argv = av.data();
    Settings cfg; cfg.load(userDir() + "fury.ini");   // the launcher's settings
    lang_load((userDir() + "lang").c_str(), cfg.language.c_str());
    // the game folder: 1st argument (if not empty) > fury.ini gamedir= > the exe's folder (with DAT in it)
    Assets A;
#ifdef __ANDROID__
    // Androidon: ha az Android/data/<csomag>/files mappában van DAT\DATA01.BIN, azt használja; különben az APK-ba csomagolt
    // fájlokat (assets/fury, lista: assets/fury/files.txt) első induláskor a belső tárba másolja
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    {
        auto hasData = [](const std::string& d) { FILE* f = fopen((d + "/DAT/DATA01.BIN").c_str(), "rb"); if (f) fclose(f); return f != nullptr; };
        const char* ext = SDL_AndroidGetExternalStoragePath();
        if (ext && hasData(ext)) A.dir = ext;
        else {
            A.dir = userDir() + "game";
            std::vector<uint8_t> list; { SDL_RWops* rw = SDL_RWFromFile("fury/files.txt", "rb"); if (rw) { Sint64 n = SDL_RWsize(rw); if (n > 0) { list.resize((size_t)n); SDL_RWread(rw, list.data(), 1, (size_t)n); } SDL_RWclose(rw); } }
            std::string want(list.begin(), list.end()), have; { auto v = readFile(A.dir + "/.files"); have.assign(v.begin(), v.end()); }
            if (!want.empty() && (want != have || !hasData(A.dir))) {   // új vagy frissített APK: a fájlok (újra)másolása
                mkdir(A.dir.c_str(), 0755);
                size_t p = 0;
                while (p < want.size()) {
                    size_t e = want.find('\n', p); if (e == std::string::npos) e = want.size();
                    std::string rel = want.substr(p, e - p); p = e + 1;
                    while (!rel.empty() && (rel.back() == '\r' || rel.back() == ' ')) rel.pop_back();
                    if (rel.empty()) continue;
                    size_t sl = rel.find('/'); if (sl != std::string::npos) mkdir((A.dir + "/" + rel.substr(0, sl)).c_str(), 0755);
                    SDL_RWops* in = SDL_RWFromFile(("fury/" + rel).c_str(), "rb"); if (!in) continue;
                    FILE* out = fopen((A.dir + "/" + rel).c_str(), "wb");
                    if (out) { char buf[65536]; size_t n; while ((n = SDL_RWread(in, buf, 1, sizeof buf)) > 0) fwrite(buf, 1, n, out); fclose(out); }
                    SDL_RWclose(in);
                }
                FILE* m = fopen((A.dir + "/.files").c_str(), "wb"); if (m) { fwrite(want.data(), 1, want.size(), m); fclose(m); }
            }
        }
    }
    if (false)
#endif
    {
        std::string base = userDir();
        auto hasData = [](const std::string& d) { FILE* f = fopen((d + "/DAT/DATA01.BIN").c_str(), "rb"); if (f) fclose(f); return f != nullptr; };
        if (argc > 1 && argv[1][0]) A.dir = argv[1];
        else if (!cfg.gamedir.empty() && hasData(cfg.gamedir)) A.dir = cfg.gamedir;
        else { A.dir = base; while (A.dir.size() > 1 && (A.dir.back() == '/' || A.dir.back() == '\\')) A.dir.pop_back(); }   // no game data found: error message below
        if (getenv("FURY_PRINTDIR")) fprintf(stderr, "gamedir: %s\n", A.dir.c_str());
    }
    int want = argc > 2 ? atoi(argv[2]) : 1;
    std::vector<int> levels;
    for (int n = 1; n < 400; n++) { Level L = loadLevel(A.dir, n); if (L.ok) levels.push_back(n); }
    if (levels.empty()) {   // the original game files are not distributed with the port
        std::string m = std::string(T("The original game files were not found in:")) + "\n" + A.dir + "\n\n" + T("Import them in the launcher (Game files), or copy the DAT, DEC, KMD, PIC, SND and SPR folders and INTRO.DAT of the original DOS game next to fury.exe.");
        fprintf(stderr, "%s\n", m.c_str()); if (argc <= 4) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Fury of the Furries", m.c_str(), nullptr); return 1; }
    int li = 0; for (size_t i = 0; i < levels.size(); i++) if (levels[i] == want) li = (int)i;

    if (argc > 4) { SDL_setenv("SDL_VIDEODRIVER", "dummy", 1); SDL_setenv("SDL_AUDIODRIVER", "dummy", 1); }   // picture / test mode: no window, no sound
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef __ANDROID__
    setting_event = SDL_RegisterEvents(1);   // the drop-down menu's settings (android.c)
#else
    setting_event = 0;
#endif
    Video video; if (!video.init(cfg, argc > 4, benchMode)) { fprintf(stderr, "Video: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = video.win;
    Pad pad; pad.cfg = &cfg; pad.touch = &video.touch; pad.open();
    if (touchEdit) {   // --touch-edit: the buttons over a plain background; DONE (or Back) saves and leaves
        video.last.assign(Video::W * Video::H, 0xFF2A1A4A); video.lastW = Video::W; video.touch.shown = true;
        applySetting(video, "edit", 1); menuLoop(video);
        video.destroy(); SDL_Quit(); return 0;
    }

    Audio audio; audio.init(A.dir); audio.enabled = (argc <= 4) && cfg.sound && !benchMode;   // fury.ini sound= (M toggles); silent in tests and the benchmark
    audio.volume = cfg.volume; audio.musicVolume = cfg.music;
    video.onVolume = [&](int v, int m) { audio.volume = v; audio.musicVolume = m; };
    Game g; auto canvas = std::make_unique<Canvas>();
    static int liqC = 1;
    struct Part { int x, y; uint32_t c; bool alive; int vx = 0, vy = 0; int ci = 0; };
    uint32_t partCol3 = 0, partCol5 = 0; int tpCX = 0, tpCY = 0;   // süllyedéskor a felszínen átszínezés a 3/5 palettaszínre; teleport-középpont
    std::vector<Part> parts; int partT = 0; bool partOn = false;   // szétrobbanás (1000:50ca spawn, 4a27 mozgás, 5060 rajz)
    std::vector<Game> parents;   // bónuszpálya-verem ([5225])
    auto loadIdx = [&](int idx) { li = (idx % (int)levels.size() + (int)levels.size()) % (int)levels.size(); Level L = loadLevel(A.dir, levels[li]); parents.clear(); g.start(L, A.getDecor(L.world)); g.bonusDepth = 0; };
    loadIdx(li);
    bool debug = false, running = true, devKeys = getenv("FURY_DEBUG") != nullptr; Uint32 doneAt = 0; Input last_in;
    const SDL_Keycode quit = SDLK_ESCAPE;
    int shotFrames = argc > 4 ? atoi(argv[3]) : -1; const char* shotPath = argc > 4 ? argv[4] : nullptr; int frame = 0; std::map<int, std::array<int, 4>> trace; (void)0;
    // ---- az eredeti menü és átvezető képernyők (frontend.hpp): bevezető -> főmenü -> (világ eleji kép) -> pálya-bevezető -> pálya
    Front F; F.dir = A.dir; F.audio = &audio; F.video = &video; F.pad = &pad; F.cfg = &cfg;
    F.savePath = userDir() + "GAMEDAT.BIN";   // az eredeti DAT\GAMEDAT.BIN formátuma, az exe mellett (Androidon a belső tárban)
    bool frontTest = shotPath && getenv("FURY_FRONT");
    if (!shotPath) F.save.load(F.savePath); else F.savePath.clear();   // teszt módban nincs mentés
    if (frontTest) {   // ablak nélküli menüteszt: kép a shotFrames. visszafutásnál; FURY_KEYS="vsync:kulcs,..." (u d l r f)
        F.shotPath = shotPath; F.shotAt = shotFrames;
        if (const char* pg = getenv("FURY_PROG")) for (int& v : F.save.prog) v = atoi(pg);   // teszt: minden hely haladása
        if (const char* ck = getenv("FURY_CINE")) { const char* fu = getenv("FURY_FURRY"); while (!F.quit) F.cinematic(atoi(ck), fu ? atoi(fu) : 1, 7, getenv("FURY_NOLIVES") != nullptr); return 0; }   // teszt: átvezető animáció
        if (const char* ks = getenv("FURY_KEYS")) { const char* p = ks; long t; char c; int n; while (sscanf(p, "%ld:%c%n", &t, &c, &n) == 2) { F.script.push_back({t, c}); p += n; if (*p == ',') p++; } }
    }
    if (frontTest && getenv("FURY_ORIGINTRO")) { F.originalIntro(A.dir + "/INTRO.DAT"); return 0; }   // tests: the original intro at shotFrames
    if (!shotPath && !benchMode && argc <= 2 && cfg.intro) { F.originalIntro(A.dir + "/INTRO.DAT"); if (F.quit) { video.destroy(); SDL_Quit(); return 0; } }   // the original intro (GO.BAT: intro -> game)
    enum Scene { FRONT, PLAY };
    Scene scene = shotPath && !frontTest ? PLAY : FRONT;
    bool menuOnly = false;   // játék közbeni Esc: vissza a főmenübe a bevezető nélkül
    int curIdx = 0;          // [558f]: a pálya indexe (fájl = DATA(index + 1))
    auto songFor = [&](int w) {   // 1000:08be: DS:b9cf (Classic = "2" változatok) vagy [20ee]==1 esetén DS:b9e3 (Fun)
        static const char* SONG[10] = {"DESERT2", "PYRAMID2", "LAGON2", "FORET2", "FIN2", "SOUSTER2", "VILLAGE2", "MONTAGN2", "CHATEAU2", "MACHINE2"};
        static const char* FUN[10] = {"DESERT", "PYRAMIDE", "LAGON", "FORET", "FIN", "SOUSTER", "VILLAGE", "MONTAGNE", "CHATEAU", "MACHINE"};
        w = std::max(0, std::min(9, w)); return A.dir + "/KMD/" + (F.save.musicFun ? FUN[w] : SONG[w]) + ".KMD";
    };
    // 1000:0580..05d6: a pálya előtti képernyők, majd a betöltés (fresh = új menet: 494c, 5 élet)
    auto beginLevel = [&](int idx, bool fresh) {
        Level L = loadLevel(A.dir, idx + 1);
        if (!L.ok) { scene = FRONT; menuOnly = true; return; }
        curIdx = idx;
        if (idx <= 0x50) F.planetScreen(idx);                  // 217d: világtérkép (az előző zene szól tovább)
        audio.music(songFor(L.world));                         // 08be
        if (idx <= 0x50 && !F.quit) F.presentScreen(idx);      // 225a
        if (idx < 0x50 && !F.quit) F.interScreen(F.interText(idx));   // 1e54
        if (F.quit) { running = false; return; }
        int lv = g.lives, co = g.coins;
        if (fresh) { g.furry = 1; lv = 5; co = 0; }
        parents.clear(); g.start(L, A.getDecor(L.world)); g.bonusDepth = 0; g.lives = lv; g.coins = co;
        for (size_t i = 0; i < levels.size(); i++) if (levels[i] == idx + 1) li = (int)i;
        scene = PLAY;
    };

    // ---- demó (1000:052e, 0842, 0802): DAT\DEMOn.BIN kockánként 1 bájt (bit0 bal, bit1 fel, bit2 jobb, bit3 le, bit4 tűz), max 0xfa0;
    // [433] = 0,1,2 körbe: 0x34 (DATA53), 0x23 (DATA36), 0x18 (DATA25). Gombra (4210) a szőrmók szétrobban, utána menü.
    bool demo = false, demoKey = false; int demoNo = 0; size_t demoPos = 0; std::vector<uint8_t> demoBuf;
    auto startDemo = [&](int n) {
        static const int DIDX[3] = {0x34, 0x23, 0x18};
        char nm[32]; snprintf(nm, sizeof nm, "/DAT/DEMO%d.BIN", n + 1);
        demoBuf = readFile(A.dir + nm); if (demoBuf.size() > 0xfa0) demoBuf.resize(0xfa0);
        Level L = loadLevel(A.dir, DIDX[n] + 1); if (!L.ok) return false;
        demo = true; demoKey = false; demoPos = 0; curIdx = DIDX[n];
        g.furry = 1; parents.clear(); g.start(L, A.getDecor(L.world)); g.bonusDepth = 0; g.lives = 5; g.coins = 0; g.demoMode = true;   // 494c
        audio.music(songFor(L.world));   // 08be; a világtérkép, bemutató és pálya-bevezető demóban kimarad (0594, 05af)
        scene = PLAY; return true;
    };
    auto endDemo = [&]() {   // 6ceb -> 6d79 -> 049a: gomb volt -> menü ([3]), különben újra a bevezető és a következő demó
        if (benchMode) { startDemo(0); return; }   // the benchmark goes on with the same demo
        demo = false; g.demoMode = false; scene = FRONT; menuOnly = demoKey;
    };
    if (shotPath && getenv("FURY_DEMO")) { startDemo(atoi(getenv("FURY_DEMO"))); }
    // --benchmark: the first demo (always the same input) as fast as it goes with the chosen display settings; frames 60..1560 are
    // measured, the result is added to benchmark.txt. --tune <fps>: the same, but the filters and effects take turns from the finest to
    // the fastest; the first that holds the target (its slowest 5% too) is kept in fury.ini, the result goes to tune.txt.
    std::vector<double> bms; Uint64 bLast = 0; int bFrame = 0, bStep = -1, bEff0 = cfg.effect, bBf = cfg.filter, bBe = cfg.effect; double bBest = 0;
    auto benchStep = [&]() -> bool {
        Uint64 now = SDL_GetPerformanceCounter(); double ms = bLast ? (double)(now - bLast) * 1000.0 / (double)SDL_GetPerformanceFrequency() : 0; bLast = now;
        if (++bFrame <= 60) return true;
        bms.push_back(ms);
        auto slowFps = [&](size_t part) { std::vector<double> v = bms; std::sort(v.rbegin(), v.rend()); size_t n = std::max<size_t>(1, v.size() / part); double w = 0; for (size_t i = 0; i < n; i++) w += v[i]; return n * 1000.0 / w; };
        if (!tuneFps) {
            if (bms.size() < 1500) return true;
            double sum = 0; for (double v : bms) sum += v;
            int w = 0, h = 0; SDL_GetRendererOutputSize(video.ren, &w, &h);
            FILE* f = fopen((userDir() + "benchmark.txt").c_str(), "a");
            if (f) { fprintf(f, "%s: %.0f FPS, %s: %.0f FPS  (%dx%d, %s: %s, %s: %s)\n", T("average"), bms.size() * 1000.0 / sum, T("slowest 1%"), slowFps(100), w, h,
                             T("Filter"), T(FILTER_NAME[cfg.filter]), T("Effect"), T(EFFECT_NAME[cfg.effect])); fclose(f); }
            return false;
        }
        static const int order[4] = {3, 2, 1, 0};   // bicubic, sharp bilinear, bilinear, nearest
        if (bStep >= 0 && bms.size() < 225) return true;
        bool done = false;
        if (bStep >= 0) {
            bms.erase(bms.begin(), bms.begin() + 25);   // the frames right after a change do not count
            double fps = slowFps(20);
            if (fps > bBest) { bBest = fps; bBf = cfg.filter; bBe = cfg.effect; }
            if (fps >= tuneFps) { bBest = fps; bBf = cfg.filter; bBe = cfg.effect; done = true; }
        }
        bms.clear();
        if (!done && ++bStep < 4 * (bEff0 + 1)) {
            cfg.filter = order[bStep % 4]; cfg.effect = bEff0 - bStep / 4;
            char t[160]; snprintf(t, sizeof t, "%s, %s", T(FILTER_NAME[cfg.filter]), T(EFFECT_NAME[cfg.effect])); osd_show(t);
            return true;
        }
        cfg.set("filter", bBf); cfg.set("effect", bBe);
        FILE* f = fopen((userDir() + "tune.txt").c_str(), "w"); if (f) { fprintf(f, "%d %d %d %d %.0f\n", done, tuneFps, bBf, bBe, bBest); fclose(f); }
        return false;
    };
    if (benchMode) { startDemo(0); cfg.fps = 1; }

    while (running) {
        Uint32 t0 = SDL_GetTicks();
        if (scene == FRONT) {   // 1000:049a: bevezető (gombnyomásig), főmenü; időtúllépés -> újra a bevezető
            int r = -1; F.escQuits = true;
            while (!F.quit) {
                if (!menuOnly) { audio.music(A.dir + "/KMD/INTRO2.KMD"); if (!F.intro()) { if (F.quit) break; if (startDemo(demoNo)) { demoNo = (demoNo + 1) % 3; break; } continue; } }   // gomb nélkül: demó
                menuOnly = false;
                r = F.menu(); if (r >= 0 || r == -2) break;
            }
            F.escQuits = false;
            if (demo && !F.quit) continue;
            if (F.quit || r < 0) { running = false; continue; }
            F.save.store(F.savePath);   // 0506: 1dfe
            if (F.pickLevel >= 0) { int pl = F.pickLevel; F.pickLevel = -1; beginLevel(pl, true); continue; }   // natív pályaválasztó
            beginLevel((F.save.prog[r] / 5) * 5, true);   // 0510: a hely haladása 5-ös blokk elejére kerekítve
            continue;
        }
        audio.sfxOff = F.save.soundOff != 0;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            normKey(ev);
            if (settingEvent(video, ev)) continue;   // the drop-down settings menu (Android)
            pad.handle(ev);
            if (video.key(ev)) continue;
            if (demo && ev.type == SDL_FINGERDOWN) { if (!demoKey) { demoKey = true; if (!g.explode && !g.deathWait && !g.levelDone) g.die("demo vege"); } continue; }   // érintés a demóban = gomb
            if (ev.type == SDL_CONTROLLERBUTTONDOWN && pad.is(P_MENU, ev.cbutton.button) && !shotPath) { scene = FRONT; menuOnly = true; continue; }   // Start = Esc (the menu)
            if (demo && ((ev.type == SDL_KEYDOWN && !ev.key.repeat && ev.key.keysym.sym != SDLK_m) || ev.type == SDL_CONTROLLERBUTTONDOWN)) {   // 4210: gomb a demóban -> szétrobbanás ([1fbf]=1), majd menü
                if (!demoKey) { demoKey = true; if (!g.explode && !g.deathWait && !g.levelDone) g.die("demo vege"); } continue; }
            if (ev.type == SDL_KEYDOWN && !ev.key.repeat && ev.key.keysym.sym == SDLK_ESCAPE && !shotPath) { scene = FRONT; menuOnly = true; continue; }
            if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
                if (ev.key.keysym.sym == quit) running = false;
                if (ev.key.keysym.sym == SDLK_m) { audio.enabled = !audio.enabled; cfg.set("sound", audio.enabled); osd_show(T(audio.enabled ? "Sound on" : "Sound off")); }
                if (devKeys) {   // FURY_DEBUG=1: F1 solid area, [ / ] level, R restart
                    if (ev.key.keysym.sym == SDLK_F1) debug = !debug;
                    if (ev.key.keysym.sym == SDLK_RIGHTBRACKET) loadIdx(li + 1);
                    if (ev.key.keysym.sym == SDLK_LEFTBRACKET) loadIdx(li - 1);
                    if (ev.key.keysym.sym == SDLK_r) loadIdx(li);
                }
            }
        }
        if (scene != PLAY) continue;
        audio.music(songFor(g.level.world));   // 1000:08be: pályán a világ dala
        const Uint8* k = SDL_GetKeyboardState(nullptr);
        Input in;
        bool ctrlArrows = (SDL_GetModState() & KMOD_CTRL) && (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_DOWN]);   // Ctrl+Up / Down is the volume
        in.left = cfg.held(K_LEFT, k);
        in.right = cfg.held(K_RIGHT, k);
        in.jump = cfg.held(K_JUMP, k) && !ctrlArrows;
        in.down = cfg.held(K_DOWN, k) && !ctrlArrows;
        in.fire = cfg.held(K_FIRE, k);
        pad.poll(); in.left |= pad.left; in.right |= pad.right; in.jump |= pad.up || pad.jump; in.down |= pad.down; in.fire |= pad.fire;
        { // a pályaindító ENTER még lenyomva: a TŰZ csak felengedés után számít (különben induláskor kilő egyet)
            static bool fireBlock = false;
            if (g.frames == 0) fireBlock = true;
            if (!in.fire) fireBlock = false;
            if (fireBlock) in.fire = false;
        }
        if (shotPath) { in.right = frame > 40; }
        if (shotPath && getenv("FURY_HOOK")) {      // tesztforgatókönyv: 3-as típus, TŰZ a 20. és 140. képkocka között
            g.furry = 3; g.level.avail[3] = true; in.right = frame >= 20 && frame < 40; in.fire = frame >= 20 && frame < atoi(getenv("FURY_HOOK"));
            if (frame % 10 == 0 || (frame > 38 && frame < 70)) printf("f%d mode=%d anchor=%d,%d r=%d th=%d om=%d player=%d,%d v=%d,%d\n", frame, g.hook.mode, g.hook.ax, g.hook.ay, g.hook.r, g.hook.theta, g.hook.omega, g.p.cx(), g.p.cy(), g.p.vx, g.p.vy);
        }
        if (shotPath && getenv("FURY_UNAVAIL")) { in.right = false; g.level.avail[g.furry] = false; }   // teszt: a buborék (df2d)
        if (shotPath && getenv("FURY_IDLE")) { in.right = false; g.furry = atoi(getenv("FURY_IDLE")); g.level.avail[g.furry] = true;
            if (getenv("FURY_WALK")) { int d = atoi(getenv("FURY_WALK")), n = abs(d); bool on = frame >= 80 && frame < 80 + n; in.left = on && d < 0; in.right = on && d > 0; } }   // teszt: FURY_WALK=+-N kockányi séta a 80. kockától
        if (shotPath && getenv("FURY_JUMP")) { in.right = false; in.jump = frame == 140; if (frame >= 138 && frame < 170) printf("J f%d yf=%d vy=%d gr=%d\n", frame, g.p.yf, g.p.vy, (int)g.p.ground); }
        if (shotPath && getenv("FURY_TP")) { int tx = 0, ty = 0; sscanf(getenv("FURY_TP"), "%d,%d", &tx, &ty); in.right = false; if (frame == 30) { g.p.xf = (tx << 5) + 16; g.p.yf = (ty << 5) + 16; g.p.vx = g.p.vy = 0; } if (frame == 160 && getenv("FURY_TP2") && sscanf(getenv("FURY_TP2"), "%d,%d", &tx, &ty) == 2) { g.p.xf = (tx << 5) + 16; g.p.yf = (ty << 5) + 16; g.p.vx = g.p.vy = 0; }
            if (frame % 10 == 0 || getenv("FURY_TALL")) printf("T f%d level=%d depth=%d pend=%d/%d time=%d player=%d,%d\n", frame, g.level.number, g.bonusDepth, g.pendKind, g.pendWait, g.timeLeft, g.p.cx(), g.p.cy()); }
        if (shotPath && getenv("FURY_ROPE")) {   // teszt: 3-as típus, a megadott képpontra tétel a 30. kockán, utána JOBB + TŰZ (kötél) a 40..FURY_ROPE_END kockáig
            int tx = 0, ty = 0, end = getenv("FURY_ROPE_END") ? atoi(getenv("FURY_ROPE_END")) : 400; sscanf(getenv("FURY_ROPE"), "%d,%d", &tx, &ty);
            g.furry = 3; g.level.avail[3] = true; if (frame == 30) { g.p.xf = (tx << 5) + 16; g.p.yf = (ty << 5) + 16; g.p.vx = g.p.vy = 0; }
            in.right = frame >= 40 && frame < end; in.fire = frame >= 40 && frame < end; in.left = in.jump = in.down = false;
            if (frame % 5 == 0) printf("R f%d x=%d y=%d xf=%d hook=%d,%d\n", frame, g.p.cx(), g.p.cy(), g.p.xf, g.hook.ax, g.hook.ay); }
        if (shotPath && getenv("FURY_DIE") && frame == atoi(getenv("FURY_DIE"))) g.die("teszt");
        if (shotPath && getenv("FURY_SHOT")) { g.furry = 1; g.level.avail[1] = true; in.right = false; in.fire = frame >= 20 && frame < atoi(getenv("FURY_SHOT")); if (frame % 4 == 0) printf("f%d charge=%d chg=%d shots=%d dmg=%d\n", frame, g.charge, (int)g.charging, (int)g.shots.size(), g.shots.empty() ? -1 : g.shots[0].damage); }
        if (shotPath && getenv("FURY_FLAME")) {
            g.furry = 4; g.level.avail[4] = true; in.fire = frame >= 20; in.right = false;
            if (frame % 20 == 0) { int alive = 0; for (int k = 0; k < 10; k++) if (g.W(Game::rec(k) + 0xc) == 1) alive++; printf("f%d flames=%d ents=%d player=%d,%d\n", frame, (int)std::count_if(std::begin(g.flames), std::end(g.flames), [](const Game::Flame& f) { return f.on; }), alive, g.p.cx(), g.p.cy()); for (auto& f : g.flames) if (f.on) printf("  b %d,%d v%d,%d pose=%x\n", f.x, f.y, f.vx, f.vy, g.pose2094); }
        }
        if (shotPath && getenv("FURY_REPLAY")) {      // az emulátorból kimentett bemenet visszajátszása: "left right up down fire" soronként
            static std::vector<std::array<int, 5>> rp; static bool loaded = false;
            if (!loaded) { loaded = true; FILE* f = fopen(getenv("FURY_REPLAY"), "r"); int a, b, c, d, e2; while (f && fscanf(f, "%d %d %d %d %d", &a, &b, &c, &d, &e2) == 5) rp.push_back({a, b, c, d, e2}); if (f) fclose(f);
                const char* st = getenv("FURY_REPLAY_START"); int sx = 0, sy = 0; if (st && sscanf(st, "%d,%d", &sx, &sy) == 2) { g.p.xf = sx; g.p.yf = sy; g.p.vx = g.p.vy = 0; } }
            if (frame < (int)rp.size()) { auto& r = rp[frame]; in.left = r[0]; in.right = r[1]; in.jump = r[2]; in.down = r[3]; in.fire = r[4]; }
            else { in = Input(); }
            printf("R%d %d %d %d %d sw=%d/%d/%d ex=%d fu=%d\n", frame, g.p.xf, g.p.yf, g.p.vx, g.p.vy, g.swState, g.swPhase, g.swBase, g.explode, g.furry);
        }
        if (demo) {   // 0802: a demó bájtja a billentyűzet helyett (a fájl vége után 0)
            int b = demoPos < demoBuf.size() ? demoBuf[demoPos] : 0; demoPos++;
            in = Input(); in.left = b & 1; in.jump = (b >> 1) & 1; in.right = (b >> 2) & 1; in.down = (b >> 3) & 1; in.fire = (b >> 4) & 1;
            if (shotPath && getenv("FURY_DEMO")) { printf("D%zu %d %d %d %d %d %d\n", demoPos - 1, b, g.p.xf, g.p.yf, g.p.vx, g.p.vy, g.furry);
                printf("E%zu", demoPos - 1); for (int k = 0; k < 10; k++) { int si = Game::rec(k); if (g.W(si + 0xc)) printf(" e%d %d,%d%s", k, g.W(si + 0x48), g.W(si + 0x4a), g.W(si + 0xc) != 1 ? "x" : ""); } printf("\n"); }
        }
        last_in = in;
        g.events.clear(); g.sfx.clear();
        g.sprA = A.getSpr(100 + g.level.world + 1); g.sprB = A.getSpr(g.level.world + 1);
        g.step(in);
        if (shotPath && getenv("FURY_WATERLOG")) {   // a probe40 (emu\water_oracle.txt) formátuma: kocka L lv[10] y0[10], csak változáskor
            static std::string last; int lv[10], ys[10]; for (int k = 0; k < 10; k++) { lv[k] = g.waterLv[k]; ys[k] = -1; }
            for (size_t i = 0; i < g.level.noSwitch.size(); i++) ys[g.level.waterIdx[i]] = g.level.noSwitch[i].y0;
            char buf[256]; int n = snprintf(buf, sizeof buf, "L%d lv", g.level.number);
            for (int k = 0; k < 10; k++) n += snprintf(buf + n, sizeof buf - n, " %d", lv[k]);
            n += snprintf(buf + n, sizeof buf - n, " y0"); for (int k = 0; k < 10; k++) n += snprintf(buf + n, sizeof buf - n, " %d", ys[k]);
            if (last != buf) { printf("W%zu %s\n", demoPos, buf); last = buf; }
        }
        for (int n : g.sfx) audio.play(n);
        for (auto e : g.events) switch (e) {
            case Game::EvPickup: audio.play(2); break;
            case Game::EvDeath: audio.play(g.explode == 2 ? 8 : 1); break;   // 4d61: halál = hang 1; 49f5: titkos bejárat = hang 8
            case Game::EvShoot: audio.play(18); break;
            case Game::EvCharge: audio.play(19); break;
            case Game::EvDig: audio.play(14); break;
            case Game::EvHookHit: audio.play(16); break;
            case Game::EvFlame: audio.play(22); break;
            case Game::EvTimeTick: audio.play(24); break;
            case Game::EvSink: audio.play(12); break;
            case Game::EvSwitchStart: audio.play(3); break;
            case Game::EvSwitchEnd: audio.play(5); break;
            case Game::EvTeleport: audio.play(6); break;
            case Game::EvHookMiss: audio.play(15); break;
            case Game::EvHookGrab: audio.play(17); break;
            case Game::EvSwitch: audio.play(4); break;
            case Game::EvBeam: audio.play(9); break;
            default: break;
        }
        if (g.explode == 3 && partOn) {   // 4e79: a középpont a TP_EASE szerint halad a célba; 65. kockánál vége
            int t = std::min(64, partT + 1), w = TP_EASE[t];
            int nx = (g.tpFromX * (512 - w)) / 512 + (g.tpToX * w) / 512, ny = (g.tpFromY * (512 - w)) / 512 + (g.tpToY * w) / 512;
            for (auto& q : parts) { q.x += nx - tpCX; q.y += ny - tpCY; }
            tpCX = nx; tpCY = ny;
            if (partT + 1 >= 0x41) { partOn = false; parts.clear(); g.explodeFinished(); }
        }
        if (g.explode && partOn) {   // 4a27: a k. részecske a [4t+4k] bájton lévő lökést kapja; y<0 -> kész; ha mind kész -> vége (4d9a)
            bool any = false;
            for (int k = 0; k < (int)parts.size(); k++) { auto& q = parts[k]; if (!q.alive) continue;
                if (g.explode == 5) {   // típusváltás: a k. részecske a [(t+k) mod 24] lökést kapja (összeálláskor duplán)
                    int o = ((g.swUse + k) % 24) * 2, m = g.swDouble ? 2 : 1;
                    q.x += SW_TAB[o] * m; q.y += SW_TAB[o + 1] * m; any = true; continue;
                }
                if (g.explode == 3) {   // 4f32: örvény-lökés + a középpont elmozdulása
                    int idx = (k >> 5) * 256 + ((8 * k + 2 * partT) & 255);
                    if (idx + 1 < (int)sizeof(TP_SWIRL)) { q.x += TP_SWIRL[idx]; q.y += TP_SWIRL[idx + 1]; }
                    any = true; continue;
                }
                if (g.explode == 4) {   // 4cc6: y+1; a felszínen átszíneződik; alatta vízszintes lökés (±1 váltakozva); mélyen vége
                    q.y++; int si = partT + k; int tab = LIQUID_TAB[si & 511];
                    if (q.y < g.liquidY) { any = true; continue; }
                    if (q.y == g.liquidY) q.c = (si & 1) ? partCol5 : partCol3;
                    int ax = tab + liqC; liqC = -liqC; q.x += ax;
                    int lim = ax + g.liquidY + 15;
                    if (q.y == lim || q.y >= lim + 6) q.alive = false; else any = true;
                    continue;
                }
                if (g.explode == 1) {   // halál (4f7d): pos += v, vy += 1 (előjeles bájt), vége ha y >= pályamagasság
                    q.x += q.vx; q.y += q.vy; q.vy = (signed char)(q.vy + 1);
                    if (q.y >= g.level.h * TILE) q.alive = false; else any = true;
                    continue;
                }
                int o = 4 * partT + 4 * k; if (o + 1 < (int)sizeof(EXPLODE_TAB)) { q.x += EXPLODE_TAB[o]; q.y += EXPLODE_TAB[o + 1]; } else q.y = -1;
                if (q.y < 0) q.alive = false; else any = true; }
            partT++;
            if (!any && g.explode != 5) { partOn = false; parts.clear(); g.explodeFinished(); }
        } else if (!g.explode) { partOn = false; parts.clear(); }
        // bónuszpálya: átlépés (e79a: a szülő állapota félre, a célpálya betöltése) és visszatérés (6d43: a szülő visszaállítása; érme/élet/típus megmarad)
        auto seedOf = [&]() { return (unsigned)(g.level.number - 1 + g.p.xf + g.p.yf); };   // [558f] + [2070] + [2072]
        if (g.cine) {   // e7f1 / e828 / e858: átvezető animáció a halál után, majd 6ceb (újrakezdés vagy game over)
            int k = g.cine; g.cine = 0;
            if (demo && k == Game::CINE_EXP) k = 0;   // e819: demóban nincs EXP-animáció
            if (!shotPath && k) { F.cinematic(k, g.furry, seedOf(), g.lives == 0); if (F.quit) { running = false; continue; } }
            g.afterDeath();
        }
        if (g.bonusAction == 1) {
            g.bonusAction = 0; parents.push_back(g); bool lg = g.lifeGained;
            int lv = g.lives, co = g.coins, fu = g.furry, dep = (int)parents.size();
            Level L = loadLevel(A.dir, g.bonusTarget + 1);   // 1000:1e56: fájl = DATA([558f]+1)
            bool quick = g.quickNext;
            if (L.w) { g.start(L, A.getDecor(L.world)); g.lives = lv; g.coins = co; if (L.avail[fu]) g.furry = fu; g.bonusDepth = dep; g.lifeGained = lg; if (quick) { g.intro = 65; g.entryAnim = false; } }   // 6975 / e2a9: gyors belépés
            else parents.pop_back();
        } else if (g.bonusAction == 2 && !parents.empty()) {
            int lv = g.lives, co = g.coins, fu = g.furry; bool lg = g.lifeGained;
            if (!shotPath) {   // 0xd -> 215f: lejárt idő tábla; 0xe -> e8a6: ha életet szerzett ([0xc]), VIE animáció
                if (g.bonusTimeout) F.timeoutScreen(seedOf());
                else if (lg) { F.cinematic(Game::CINE_VIE, g.furry, 0, false); lg = false; }
                if (F.quit) { running = false; continue; }
            }
            g = parents.back(); parents.pop_back(); g.lifeGained = lg;
            g.bonusAction = 0; g.pendKind = 0; g.pendWait = -1; g.lives = lv; g.coins = co; if (g.level.avail[fu]) g.furry = fu;
            g.bonusDepth = (int)parents.size(); g.respawn();
        }
        if (demo && (g.demoOver || g.levelDone || g.gameOver)) { if (shotPath) { printf("demo vege kocka %zu ok: %s\n", demoPos, g.message.c_str()); running = false; } else endDemo(); continue; }
        if (g.levelDone && !doneAt && (!shotPath || getenv("FURY_EXITFX"))) {
            // e539 (6-os állapot): kijárat-effekt, hang 7. Egy 41x25-ös (bájt x 8 sor) eltolás-térkép: a (x bájt, y sor) helyről
            // a tartalom a (x + (v>>3) - ((x-20)>>3), y - (x-20) - (v>>6)) helyre kerül (v = a 8-as sorblokk y-a - 100). 63 kockán át:
            // a lap törlése, az előző kocka képének szétszórása a térkép szerint, a középső oszlop 7-7 bájtjának eltolása; közben elsötétítés.
            audio.play(7);
            static uint32_t prev[SW * SH], cur[SW * SH];
            const int ew = canvas->w, eo = (ew - SW) / 2;   // széles képen a középső 320 oszlop
            for (int y = 0; y < SH; y++) memcpy(prev + y * SW, canvas->px + y * ew + eo, SW * 4);
            int stopAt = shotPath ? atoi(getenv("FURY_EXITFX")) : -1;
            for (int bl = 0x3e; bl >= 0 && running; bl--) {
                Uint32 t1 = SDL_GetTicks();
                std::fill(cur, cur + SW * SH, 0xFF000000u);
                auto copyByte = [&](int sx, int sy, int dx, int dy) {
                    if (sx < 0 || sx >= 41 || sy < 0 || sy >= SH || dx < 0 || dx >= 41 || dy < 0 || dy >= SH) return;
                    for (int i = 0; i < 8; i++) { int X = sx * 8 + i, D = dx * 8 + i; if (X < SW && D < SW) cur[dy * SW + D] = prev[sy * SW + X]; }
                };
                for (int y = 0; y < SH; y++) {
                    int v = (y & ~7) - 100;
                    for (int x = 0; x < 41; x++) { int u = x - 20; copyByte(x, y, x + (v >> 3) - (u >> 3), y - u - (v >> 6)); }
                }
                for (int k = 0; k < 7; k++) { copyByte(20, 0x71 - k, 20, 0x70 - k); copyByte(20, 0x63 + k, 20, 0x64 + k); }
                memcpy(prev, cur, sizeof prev);
                std::fill(canvas->px, canvas->px + ew * SH, 0xFF000000u);
                for (int i = 0; i < SW * SH; i++) { uint32_t c = cur[i]; canvas->px[(i / SW) * ew + eo + i % SW] = 0xFF000000u | ((((c >> 16) & 255) * bl >> 6) << 16) | ((((c >> 8) & 255) * bl >> 6) << 8) | ((c & 255) * bl >> 6); }
                if (stopAt >= 0 && 0x3e - bl >= stopAt) {
                    FILE* f = fopen(shotPath, "wb"); fprintf(f, "P6\n%d %d\n255\n", ew, SH);
                    for (int i = 0; i < ew * SH; i++) { uint32_t c = canvas->px[i]; fputc((c >> 16) & 255, f); fputc((c >> 8) & 255, f); fputc(c & 255, f); }
                    fclose(f); return 0;
                }
                if (!shotPath) {
                    video.present(canvas->px, ew);
                    SDL_Event e2; while (SDL_PollEvent(&e2)) if (e2.type == SDL_QUIT) running = false;
                    Uint32 dt = SDL_GetTicks() - t1; if (dt < 1000 / FPS) SDL_Delay(1000 / FPS - dt);
                }
            }
            doneAt = 1;
        }
        if (g.levelDone) { if (!doneAt) doneAt = SDL_GetTicks(); if (doneAt == 1 || SDL_GetTicks() - doneAt > 1200 || shotPath) {
            doneAt = 0;
            if (!shotPath) {   // e72d: a következő pálya a kijárat célja ([558f]); <= 0x50 esetén a hely haladása mentve (1dfe)
                int idx = g.nextLevel - 1;
                if (g.lifeGained) { F.cinematic(Game::CINE_VIE, g.furry, 0, false); if (F.quit) { running = false; continue; } }   // e70b: [0xc] == 1 -> VIE
                if (idx <= 0x50) { F.save.prog[F.save.slot] = idx; F.save.store(F.savePath); }
                beginLevel(idx, false); continue;
            }
            else loadIdx(li + 1); } }
        if (g.gameOver && !shotPath) {   // 6d79: nincs több élet -> 2170 game over képernyő, majd 0506: újra a hely 5-ös blokkjának elejéről, 5 élettel
            g.gameOver = false;
            audio.music(songFor(g.level.world));
            F.gameOverScreen((unsigned)(curIdx + g.p.xf + g.p.yf));
            if (F.quit) { running = false; continue; }
            F.save.store(F.savePath);
            beginLevel((F.save.prog[F.save.slot] / 5) * 5, true); continue;
        }

        // ---- rajzolás
        const Image& dec = *g.decor;
        int lw = g.level.w * TILE, lh = g.level.h * TILE, px = g.p.cx(), py = g.p.cy();
        // kamera (1000:e9c0): a cél = játékos - (152, 92) bal-felső sarokra; a kamera sebessége a távolságtól függ (holtsáv +-10, max 8 px/kocka), majd a pálya határaira vágva (e96a)
        static int camX = 0, camY = 0, camLevel = -1, camPx = 0, camPy = 0, walkLevel = -1;
        int tx0 = px - SW / 2, ty0 = py - 100;
        if (camLevel != g.level.number || std::abs(px - camPx) > 100 || std::abs(py - camPy) > 100) { camX = tx0; camY = ty0; camLevel = g.level.number; }
        camPx = px; camPy = py;
        auto follow = [](int cam, int target) {
            static const int th[8] = {10, 25, 50, 75, 80, 85, 90, 95}; int d = target - cam, a = std::abs(d), st = 0;
            if (d > 0) { for (int t : th) if (a > t) st++; return cam + st; }
            for (int t : th) if (a > t) st++; return cam - st;
        };
        camX = follow(camX, tx0); camY = follow(camY, ty0);
        int camx = lw <= SW ? 0 : std::max(0, std::min(lw - SW, camX)), camy = lh <= VH ? 0 : std::max(0, std::min(lh - VH, camY));
        // széles képarány: a játéklogika a 320-as kamerát látja (camxL: lövedékek határa, szikrák), a rajz körülötte szélesebb; keskeny pályán középre
        const int camxL = camx; canvas->w = cfg.canvasW();
        if (canvas->w > SW) { int ext = (canvas->w - SW) / 2; camx = lw >= canvas->w ? std::max(0, std::min(lw - canvas->w, camx - ext)) : (lw - canvas->w) / 2; }
        std::fill(canvas->px, canvas->px + canvas->w * SH, 0xFF000000u);
        for (int ty = std::max(0, camy >> 4); ty <= (camy + SH) >> 4 && ty < g.level.h; ty++)
            for (int tx = std::max(0, camx >> 4); tx <= (camx + canvas->w) >> 4 && tx < g.level.w; tx++) {
                int i = (ty * STRIDE + tx) * 2, a = g.cells[i], b = g.cells[i + 1];
                for (int y = 0; y < TILE; y++) for (int x = 0; x < TILE; x++)
                    canvas->put(tx * TILE + x - camx, ty * TILE + y - camy, rgb(dec.pal[dec.at(a * TILE + x, b * TILE + y)]));
            }
        for (auto& o : g.ovDisp) {   // vízszint-változás (12fe / 139d): a képernyő módosított képpontjai
            int x = (o.first & 8191) - camx, y = (o.first >> 13) - camy;
            if (x >= 0 && y >= 0 && x < canvas->w && y < SH) canvas->put(x, y, rgb(dec.pal[o.second]));
        }
        // az eredeti egyetlen palettával rajzol (a pálya DECOR palettája, 5-ös = a szőrmók világos testszíne, f393): az entitás-lapok is ezt kapják
        static uint8_t scrPal[256][3];
        for (int i = 0; i < 16; i++) memcpy(scrPal[i], g.decor->pal[i], 3);
        { int t = g.furry; for (int i = 0; i < 3; i++) { int v = g.decor->pal[t][i]; scrPal[5][i] = (uint8_t)(g.level.dark ? v / 2 : std::min(255, v * 2)); } }
        { // átváltoztató sugarak szikrái (0cce): a típus színével (1..4 paletta-index), a pálya alja alatt nem
            g.sparkStep(camxL, camy);
            for (size_t b = 0; b < g.level.beams.size() && b < g.sparks.size(); b++) { uint32_t c = rgb(scrPal[Game::beamType(g.level.beams[b].idx)]);
                for (auto& s : g.sparks[b]) if (s.y < g.level.h * TILE) canvas->put(s.x - camx, s.y - camy, c); }
        }
        const Image& esB = *A.getSpr(g.level.world + 1); const Image& esA = *A.getSpr(100 + g.level.world + 1);
        (void)esB; (void)esA;
        {   // entitások az eredeti rajzolási sorrendben: d546 (0-s típus), d5a9 (1-es: ártalmatlan, majd veszélyes), d67a (2-es típus).
            // [34] = a látható képkocka-téglalap (x1 kizáró, bájtra kerekítve); [+4] == 0: teli téglalap; 0xa villanás: a maszk fehéren (d79f)
            if (shotPath && getenv("FURY_SOLIDROW") && frame == atoi(getenv("FURY_ENTDBG") ? getenv("FURY_ENTDBG") : "0")) {
                int yy = atoi(getenv("FURY_SOLIDROW")); int sv = g.entLayer; g.entLayer = 0; printf("solid y=%d: ", yy);
                for (int xx = 600; xx < 940; xx += 4) putchar(g.solid(xx, yy) ? '#' : '.'); printf("\n"); g.entLayer = sv; }
            if (shotPath && getenv("FURY_ENTDBG") && frame == atoi(getenv("FURY_ENTDBG")))
                for (int k = 0; k < 10; k++) { int si = Game::rec(k); int f = (int)g.UW(si + 0x34); printf("ent%d st%d t%d b%d pos %d,%d f34=%d rect %d,%d,%d,%d sheet=%s cam %d,%d\n", k, g.W(si + 0xc), g.B(si), g.B(si + 1), g.W(si + 0x48), g.W(si + 0x4a), f,
                    f ? g.W(f) : 0, f ? g.W(f + 2) : 0, f ? g.W(f + 4) : 0, f ? g.W(f + 6) : 0, f ? (g.sheetFor(si, f) == g.sprA ? "A" : "B") : "-", camx, camy); }
            for (int pass = 0; pass <= 3; pass++)
                for (int k = 0; k < 10; k++) {
                    int si = Game::rec(k); int f = (int)g.UW(si + 0x34);
                    // széles kép: az eredeti a 320-as látótéren kívül nem ad képkockát ([34] = 0, d6d7); a szélső sávokban a megjelenítés a saját
                    // aktuális képkockájával rajzolja (a [34], az ütközés és a játéklogika változatlan)
                    if (!f && canvas->w > SW && g.drawSel(si, pass)) { int fr = g.frameRect(si); if (g.W(fr) != -1) f = fr; }
                    if (!f || !g.drawSel(si, pass)) continue;
                    const Image* im = g.sheetFor(si, f); if (!im) continue;
                    int x0 = g.W(f), y0 = g.W(f + 2), w = (g.W(f + 4) - x0) & ~7, h = g.W(f + 6) - y0 + 1;
                    int ex = g.W(si + 0x48) - camx, ey = g.W(si + 0x4a) - camy; bool masked = g.W(si + 4) != 0, fl = g.flashDraw[k];
                    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                        int X = x0 + x, Y = y0 + y; if (X < 0 || Y < 0 || X >= im->w || Y + h >= im->h) continue;
                        if (masked && !im->whiteish(im->at(X, Y + h))) continue;
                        canvas->put(ex + x, ey + y, fl ? 0xFFFFFFFFu : rgb(scrPal[im->at(X, Y) & 15]));
                    }
                }
            if (g.tpCnt >= 1 && g.tpCnt < 0x20) {   // 3555/52b1: a teleportáló tömb képpontjai perspektívával a pálya mentén (z = d34f)
                int si = g.tpEnt; int f = g.subOf(si) + 0x46; const Image* im = g.sheetFor(si, f);
                if (im && g.W(f) != -1) {
                    int x0 = g.W(f), y0 = g.W(f + 2), w = (g.W(f + 4) - x0) & ~7, h = g.W(f + 6) - y0 + 1, sc = 40000 / (g.teleZ() + 400);
                    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                        int X = x0 + x, Y = y0 + y; if (X >= im->w || Y + h >= im->h || !im->whiteish(im->at(X, Y + h))) continue;
                        int c = im->at(X, Y) & 15; if (!c) continue;
                        canvas->put(g.tpCX + ((x - w / 2) * sc >> 7) - camx, g.tpCY + ((y - h / 2) * sc >> 7) - camy, rgb(scrPal[c]));
                    }
                }
            }
            static Image s99 = loadILBM(A.dir + "/SPR/SPR99.LBM");
            for (auto& b : g.eb) if (b.kind > 0)   // 185e: 8x4 (SPR99 256,0; maszk 4 sorral lejjebb)
                for (int y = 0; y < 4; y++) for (int x = 0; x < 8; x++) if (s99.whiteish(s99.at(256 + x, 4 + y))) canvas->put(((unsigned)b.x >> 2) + x - camx, ((unsigned)b.y >> 2) + y - camy, rgb(scrPal[s99.at(256 + x, y) & 15]));
            for (auto& d : g.drops) if (d.on)   // dd8d: csepp 8x2 (SPR99 256,14; maszk 2 sorral lejjebb)
                for (int y = 0; y < 2; y++) for (int x = 0; x < 8; x++) if (s99.whiteish(s99.at(256 + x, 16 + y))) canvas->put(d.x + x - camx, d.y + y - camy, rgb(scrPal[s99.at(256 + x, 14 + y) & 15]));
            for (auto& q : g.puffs) if (q.kind && q.frame != 4)   // 1a4c: 16x16, a kocka*16 oszlop (SPR99), maszk 16 sorral lejjebb
                for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int X = q.frame * 16 + x; if (s99.whiteish(s99.at(X, 16 + y))) canvas->put(q.x + x - camx, q.y + y - camy, rgb(scrPal[s99.at(X, y) & 15])); }
        }
        if (debug) {
            for (int y = 0; y < SH; y++) for (int x = 0; x < canvas->w; x++) if (g.solid(x + camx, y + camy)) canvas->put(x, y, 0xFFFF0000u);
        }
        { // lövedék (1000:26de/2746): SPR99, a méret a sebzés/4 (0..3): jobbra (8, 32+8k), balra (256, 19+8k), 24x8 px, a maszk 24 px-szel jobbra
            g.camX2 = camxL; g.camY2 = camy;
            static Image hud2 = loadILBM(A.dir + "/SPR/SPR99.LBM");
            for (auto& b : g.shots) {
                int k = std::max(0, std::min(3, b.damage / 4)), sx0 = b.vx > 0 ? 8 : 256, sy0 = (b.vx > 0 ? 32 : 19) + 8 * k;
                for (int y = 0; y < 8; y++) for (int x = 0; x < 24; x++) {
                    int X = sx0 + x, Y = sy0 + y, MX = X + 24; if (MX >= hud2.w || Y >= hud2.h) continue;
                    if (!hud2.whiteish(hud2.at(MX, Y))) continue;
                    canvas->put(b.x - camx + x, b.y - camy + y, rgb(hud2.pal[hud2.at(X, Y)]));
                }
            }
        }
        { static Image s99f = loadILBM(A.dir + "/SPR/SPR99.LBM");
          for (auto& f : g.flames) if (f.on)   // buborék (dd8d): SPR99 (256,8) 8x3, maszk 3 sorral lejjebb
            for (int y = 0; y < 3; y++) for (int x = 0; x < 8; x++) if (s99f.whiteish(s99f.at(256 + x, 11 + y))) canvas->put(f.x + x - camx, f.y + y - camy, rgb(scrPal[s99f.at(256 + x, 8 + y) & 15])); }
        if ((g.hook.c || g.hook.e) && g.hook.c != 3) {   // kötél (d1fe / d33a): a pontlánc szakaszai Bresenham-vonallal, képpontonként váltakozó 13 / 14 szín
            int col = 0x0d0e;                                  // ([26e6]; szakaszonként még egy csere), a pálya alja alatt nem
            auto plot = [&](int x, int y) { col = ((col & 255) << 8) | (col >> 8); if (y >= g.level.h * TILE) return; canvas->put(x - camx, y - camy, rgb(scrPal[col & 255])); };
            for (int k = 0; k <= g.hook.n; k++) {
                int x1 = g.hook.pts[k].x, y1 = g.hook.pts[k].y, x2 = g.hook.pts[k + 1].x, y2 = g.hook.pts[k + 1].y;
                int dxa = std::abs(x2 - x1), dya = std::abs(y2 - y1), sx = x1 <= x2 ? 1 : -1, sy = y1 <= y2 ? 1 : -1;
                if (dxa >= dya) { int e = 2 * dya - dxa, y = y1; for (int x = x1;; x += sx) { plot(x, y); if (x == x2) break; if (e >= 0) { y += sy; e += 2 * (dya - dxa); } else e += 2 * dya; } }
                else { int e = 2 * dxa - dya, x = x1; for (int y = y1;; y += sy) { plot(x, y); if (y == y2) break; if (e >= 0) { x += sx; e += 2 * (dxa - dya); } else e += 2 * dxa; } }
                col = ((col & 255) << 8) | (col >> 8);
            }
        }
        { // játékos: SPR00, 14. sáv (y=224) = talajon, 16. sáv (y=256) = levegőben; a maszk 16 sorral FÖLÖTT
            int sx = 144, sy = 160;
            // a szőrmók animációs állapotgépe (1000:9c0f..b56b, 28f0:0 táblázat). Lap-koordináta a [2190]+3*[2096] kódból: x=((v%0x500)/3)*16, y=(v/0x500)*32; maszk 16 sorral alatta.
            // Állapotok: 0 állva (144,160); 0xd/0xa/0xb jobbra indulás, majd gurulás (0,0)+16*k; 0x17/0x14/0x15 balra (0,32)+16*k; 0x26 esés (192,0);
            // 0x1f/0x20 levegő jobbra/balra (0,64)/(0,96)+16*k; 0x23 nagy esés (128,128); 0x1e lengés (0,192)/(0,256)+16*k
            enum { S_IDLE, S_A, S_B, S_D, S_L14, S_L15, S_L17, S_FALL, S_AIRR, S_AIRL, S_LAND, S_SWING, S_CHG, S_REL, S_SLEEP };
            static int st = S_IDLE, fr = 0, acc = 0, rStart = 1, rIdx = 0, rCnt = 0; static bool rRight = true; static int stillCnt = 0;
            if (camLevel != walkLevel) { walkLevel = camLevel; st = S_IDLE; fr = 0; acc = 0; }
            {
                bool R = last_in.right, L = last_in.left; int vx = g.p.vx, vy = g.p.vy; bool gr = g.p.ground;
                auto go = [&](int n) { st = n; fr = 0; acc = 0; };
                bool chg = g.furry == 1 && g.charging && g.hook.mode == 0;
                if (chg) { rStart = g.charge >= 4 ? 0 : 1; rRight = g.faceRight; }
                if (g.hook.c && g.hook.c != 3) { if (st != S_SWING) go(S_SWING); }
                else if (chg && st != S_CHG && st != S_FALL && st != S_LAND) go(S_CHG);   // 1000:9c94 stb.: TŰZ nyomva -> 0x58/0x59 töltő póz
                else if (st == S_CHG) { if (!chg) { st = S_REL; rIdx = rStart + 1; rCnt = rIdx == 3 ? 1 : 0; } }
                else if (st == S_REL) { if (rIdx < 3) { rIdx++; if (rIdx == 3) rCnt = 1; } else if (rCnt < 8) rCnt++; else go(rRight ? S_A : S_L14); }
                else switch (st) {
                    case S_SWING: go(gr ? S_IDLE : S_FALL); break;
                    case S_IDLE: if (!gr && vy >= 0x40) go(S_FALL); else if (R || vx > 0) go(S_D); else if (L || vx < 0) go(S_L17);
                        // 1000:9c4c: álló, talajon, TŰZ nélkül 60 kockán át -> 1-es állapot (üresjárati animációk)
                        else if (vx == 0 && vy == 0 && gr && !last_in.fire) { if (++stillCnt >= 60) { go(S_SLEEP); stillCnt = 0; g.i2094 = 1; g.i2098 = 0; g.i2096 = 0; } }   // 9c81
                        else stillCnt = 0;
                        break;
                    case S_SLEEP:   // 1000:8710 (gépi átírás, idle8710.inc): a [2190]/[2096] pózt és a [2098] számlálót a Game kezeli; kilépéskor [2094] = 0
                        g.idle8710(); if (g.i2094 != 1 || R || L) { go(S_IDLE); stillCnt = 0; g.i2094 = 0; }
                        if (getenv("FURY_IDLEDBG")) printf("I %d %04x %d %d x%d\n", g.i2098, g.i2190, g.i2096, g.i18a3, g.p.xf >> 5);
                        break;
                    case S_D: if (!gr && vy >= 0x40) go(S_FALL); else if (L) go(S_IDLE); else if (R || vx > 0) go(S_A); else go(S_IDLE); break;
                    case S_A: if (!gr && vy >= 0x40) go(S_FALL); else if (L) go(S_D); else if (R || vx > 0) go(S_B); else go(S_D); break;
                    case S_B: if (!gr && vy >= 0x40) go(S_AIRR);
                        else { acc += vx + (R ? 0x20 : 0); while (acc >= 0x80) { acc -= 0x80; fr = (fr + 1) & 7; } if (!(R || vx > 6)) go(S_A); } break;
                    case S_L17: if (!gr && vy >= 0x40) go(S_FALL); else if (R) go(S_IDLE); else if (L || vx < 0) go(S_L14); else go(S_IDLE); break;
                    case S_L14: if (!gr && vy >= 0x40) go(S_FALL); else if (R) go(S_L17); else if (L || vx < 0) go(S_L15); else go(S_L17); break;
                    case S_L15: if (!gr && vy >= 0x40) go(S_AIRL);
                        else { acc += -vx + (L ? 0x20 : 0); while (acc >= 0x80) { acc -= 0x80; fr = (fr + 1) & 7; } if (!(L || vx < -6)) go(S_L14); } break;
                    case S_FALL: if (vy >= 0x80) go(S_LAND); else if (gr) go(S_IDLE); else if (vx >= 0x10) go(S_AIRR); else if (vx <= -0x10) go(S_AIRL); break;
                    case S_AIRR: if (gr) go(vx > 6 ? S_B : S_IDLE); else if (vx < 0x10) go(S_FALL); else if (vy >= 0x80) go(S_LAND);
                        else { acc += vx; while (acc >= 0x80) { acc -= 0x80; fr = (fr + 1) & 7; } } break;
                    case S_AIRL: if (gr) go(vx < -6 ? S_L15 : S_IDLE); else if (vx > -0x10) go(S_FALL); else if (vy >= 0x80) go(S_LAND);
                        else { acc += -vx; while (acc >= 0x80) { acc -= 0x80; fr = (fr + 1) & 7; } } break;
                    case S_LAND: if (gr) go(S_IDLE); break;
                }
            }
            switch (st) {
                case S_B: sx = fr * 16; sy = 0; break;
                case S_L15: sx = fr * 16; sy = 32; break;
                case S_D: sx = 176; sy = 160; break;
                case S_A: sx = 128; sy = 160; break;
                case S_L17: sx = 192; sy = 160; break;
                case S_L14: sx = 160; sy = 160; break;
                case S_FALL: sx = 192; sy = 0; break;
                case S_AIRR: sx = fr * 16; sy = 64; break;
                case S_AIRL: sx = fr * 16; sy = 96; break;
                case S_LAND: sx = 128; sy = 128; break;
                case S_CHG: case S_REL: {   // töltés/kilövés pózok (1000:8656/85c5): jobbra y=448 x=112..160; balra (176,448),(192,448),(176,512),(192,512)
                    int i = st == S_CHG ? rStart : rIdx;
                    static const int R[4][2] = {{112, 448}, {128, 448}, {144, 448}, {160, 448}}, Lf[4][2] = {{176, 448}, {192, 448}, {176, 536}, {192, 536}};
                    sx = rRight ? R[i][0] : Lf[i][0]; sy = rRight ? R[i][1] : Lf[i][1]; } break;
                case S_SWING: { int a = (g.hook.theta >> 6) + 360; int k = std::max(0, std::min(11, a * 12 / 720)); sx = k * 16; sy = g.p.vx >= 0 ? 192 : 256; } break;
                case S_SLEEP: { int v = g.i2190 + 3 * g.i2096; if (v >= 0x4ec0) { v -= 0x4ec0; sx = ((v % 0x500) / 3) * 16; sy = (v / 0x500) * 32 + 472; } else { sx = ((v % 0x500) / 3) * 16; sy = (v / 0x500) * 32; } } break;   // 8318
                default: sx = 144; sy = 160; break;
            }
            {   // úszás (1000:ad72..b88f, a 28f0:0 tábla 0x28 / 0x32..0x52 állapotai): [2190] alap + 3*[2096] képkocka, [2098] számláló
                static int sws = 0, swf = 0, swt = 0;
                if (camLevel != walkLevel || g.climbPose) sws = 0;
                if (!sws && g.swim209a && !g.climbPose && !g.explode) { sws = 0x28; swf = 0; swt = 0; }   // 9cdb: állva vízben -> 0x28
                if (sws) {
                    bool U = last_in.jump, D = last_in.down, L = last_in.left, R = last_in.right; int vx = g.p.vx, vy = g.p.vy;
                    auto to = [&](int n, int f) { sws = n; swf = f; swt = 0; };
                    auto cnt = [&](int dir, int lim, int next) {   // 3 kockánként egy képkocka előre (lim-ig) vagy vissza (-1-ig)
                        if (swt != 2) { swt++; return; } swt = 0; swf += dir;
                        if (dir > 0 ? swf == lim : swf == -1) to(next, 0);
                    };
                    auto anim = [&](int add, int lim) { swt += add; while (swt >= 0x80) { swt -= 0x80; if (++swf >= lim) swf = 0; } };
                    int base = 0, st0 = sws, f0 = swf;
                    bool out = g.swim209a == 0 && (g.hook.c != 0 || !g.inWater(px, py));   // a vízből kikerült -> 0x26 (esés)
                    switch (st0) {
                        case 0x28: base = 0x24; f0 = 0; if (out) to(0x26, 0);
                            if (D) to(0x50, 0); else if (U && g.swim209a >= 3) to(0x32, 0); else if (L) to(0x4a, 0); else if (R) to(0x40, 0); break;
                        case 0x33: base = 0x18; if (out) to(0x26, 0);
                            if (R) to(0x3e, 0); else if (L) to(0x48, 0); else if (!U) to(0x34, 2); else anim(-vy, 4); break;
                        case 0x3c: base = 0x1400; if (out) to(0x26, 0);
                            if (R) { int a2 = vx; if (a2 < 0x20) a2 = 0x20; anim(a2, 8); }
                            else if (D) to(0x42, 2); else if (U && g.swim209a >= 3) to(0x41, 2); else to(0x43, 2); break;
                        case 0x46: base = 0x1900; if (out) to(0x26, 0);
                            if (L) { int a2 = vx; if (a2 > -0x20) a2 = -0x20; anim(-a2, 8); }
                            else if (D) to(0x4c, 2); else if (U && g.swim209a >= 3) to(0x4b, 2); else to(0x4d, 2); break;
                        case 0x51: base = 0x518; if (out) to(0x26, 0);
                            if (R) to(0x3f, 0); else if (L) to(0x49, 0); else if (D) anim(vy, 4); else to(0x52, 4); break;
                        case 0x3e: base = 0x2d00; if (out) to(0x26, 0); if (sws == 0x3e) cnt(1, 3, 0x3c); break;
                        case 0x41: base = 0x2d00; if (out) to(0x26, 0); if (sws == 0x41) cnt(-1, 0, 0x33); break;
                        case 0x3f: base = 0x2d12; if (out) to(0x26, 0); if (sws == 0x3f) cnt(1, 3, 0x3c); break;
                        case 0x42: base = 0x2d12; if (out) to(0x26, 0); if (sws == 0x42) cnt(-1, 0, 0x51); break;
                        case 0x48: base = 0x2d09; if (out) to(0x26, 0); if (sws == 0x48) cnt(1, 3, 0x46); break;
                        case 0x4b: base = 0x2d09; if (out) to(0x26, 0); if (sws == 0x4b) cnt(-1, 0, 0x33); break;
                        case 0x49: base = 0x2d1b; if (out) to(0x26, 0); if (sws == 0x49) cnt(1, 3, 0x46); break;
                        case 0x4c: base = 0x2d1b; if (out) to(0x26, 0); if (sws == 0x4c) cnt(-1, 0, 0x51); break;
                        case 0x32: base = 0x3200; if (out) to(0x26, 0); if (sws == 0x32) cnt(1, 3, 0x33); break;
                        case 0x34: base = 0x3200; if (out) to(0x26, 0); if (sws == 0x34) cnt(-1, 0, 0x28); break;
                        case 0x40: base = 0x3209; if (out) to(0x26, 0); if (sws == 0x40) cnt(1, 3, 0x3c); break;
                        case 0x43: base = 0x3209; if (out) to(0x26, 0); if (sws == 0x43) cnt(-1, 0, 0x28); break;
                        case 0x4a: base = 0x3212; if (out) to(0x26, 0); if (sws == 0x4a) cnt(1, 3, 0x46); break;
                        case 0x4d: base = 0x3212; if (out) to(0x26, 0); if (sws == 0x4d) cnt(-1, 0, 0x28); break;
                        case 0x50: base = 0x1418; if (out) to(0x26, 0); if (sws == 0x50) cnt(1, 5, 0x51); break;
                        case 0x52: base = 0x1418; if (out) to(0x26, 0); if (sws == 0x52) cnt(-1, 0, 0x28); break;
                        default: sws = 0x26; break;
                    }
                    int v = base + 3 * f0; sx = ((v % 0x500) / 3) * 16; sy = (v / 0x500) * 32;
                    if (sws == 0x26) { sws = 0; st = S_FALL; fr = 0; acc = 0; }   // acaa: esés
                }
                g.pose2094 = sws;   // [2094]: a következő kocka 45c8-a ezt látja (úszópóz)
            }
            int plX = px - 8, plY = py - 8;   // a sprite bal felső sarka ([204f])
            if (g.climbPose) { g.climbFrame(sx, sy); plX = g.climbSX; plY = g.climbSY; }   // 83ee / 846a: kimászás a vízből
            if (g.digPose) { int ox, oy; g.digFrame(sx, sy, ox, oy); plX += ox; plY += oy; st = S_IDLE; fr = 0; }   // ásó póz
            int col = sx / 16, row = sy;
            // típus-színek (1000:f393 + 62fb): a képernyő-paletta a pálya DECOR palettája; a test-árnyék (sprite 1-es index) = paletta[típus] (62fb a lapon átírja),
            // a test világos színe (DAC 5) = paletta[típus] * 2 (6 bites, max 63), sötét pályán ([b920]==1) / 2
            auto bodyCol = [&](int t, int bright) { uint8_t c[3]; for (int i = 0; i < 3; i++) { int v = g.decor->pal[t][i]; c[i] = (uint8_t)(!bright ? v : g.level.dark ? v / 2 : std::min(255, v * 2)); } return 0xFF000000u | (c[0] << 16) | (c[1] << 8) | c[2]; };
            const Image& tinted = *A.getSpr(0);   // a maszk a lap saját palettája szerint; a színek a képernyő-palettából (pp)
            static uint8_t pp[256][3]; memcpy(pp, scrPal, sizeof pp);
            static std::vector<int> recolOrd; static std::vector<uint8_t> recolT; static int recolPos = 0, recolPrevPhase = -1;
            if (recolOrd.empty()) {   // fa77 -> 6229: a lista egyszer, a lap betöltésekor
                recolOrd.assign(208 * 336, -1); int n = 0;
                for (int y = 0; y < 336 && y < tinted.h; y++) for (int x = 0; x < 208 && x < tinted.w; x++) if (tinted.at(x, y) == 1) recolOrd[y * 208 + x] = n++;
                recolT.assign(n, (uint8_t)g.furry);
            }
            if (g.intro > 0) { std::fill(recolT.begin(), recolT.end(), (uint8_t)g.furry); recolPos = 0; }   // ee36/ee98: teljes átfestés
            if (g.swPhase == 3) {   // 4ae9 -> 62fb
                if (recolPrevPhase != 3) recolPos = 0;
                for (int i = 0; i < 3000 && recolPos < (int)recolT.size(); i++) recolT[recolPos++] = (uint8_t)g.furry;
            }
            recolPrevPhase = g.swPhase;
            { uint32_t sh = bodyCol(g.furry, 0); pp[1][0] = sh >> 16; pp[1][1] = sh >> 8; pp[1][2] = sh; }
            if (g.deathWait) {}
            else if (!g.explode && g.hidePlayer) {}   // a spirál után (49e8 -> 54ff) a szőrmók nem látszik az átlépésig
            else if (!g.explode && g.playerVisible()) {
                // a testszín fokozatos átfestése (6229 / 62fb): a lap 208x336-os részének 1-es indexű képpontjai sorfolytonos listában;
                // típusváltáskor csak az összeálló fázis (swPhase 3) kockáiban 3000 képpont/kocka kapja az új típust, utána megáll
                // (a szőrmók "pöttyös" marad); pályakezdéskor / újraéledéskor mind az aktuális típusé (ee36)
                for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                    int X = col * 16 + x, Y = row + y; if (X >= tinted.w || Y + 16 >= tinted.h || !tinted.whiteish(tinted.at(X, Y + 16))) continue;
                    int ci = tinted.at(X, Y); uint32_t c = rgb(pp[ci]);
                    if (ci == 1 && X < 208 && Y < 336) { int o = recolOrd[Y * 208 + X]; if (o >= 0) c = bodyCol(recolT[o], 0); }
                    canvas->put(plX - camx + x, plY - camy + y, c);
                }
                if (!g.level.avail[g.furry]) {   // df2d: az aktuális típus már nem elérhető (pl. a sugár elvette) -> SPR99 (272/296, 96) 0-s színű képe
                    // a (…,112) sakktábla-maszkon át: a szőrmók minden második képpontja elsötétül; a két maszk az óra ([b8eb]) paritásával váltakozik
                    static Image s99b = loadILBM(A.dir + "/SPR/SPR99.LBM"); int mx = (g.timeLeft & 1) ? 272 : 296;
                    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) if (s99b.whiteish(s99b.at(mx + x, 112 + y))) canvas->put(plX - camx + x, plY - camy + y, rgb(scrPal[s99b.at(mx + x, 96 + y) & 15]));
                }
            }
            else if (!g.explode && g.entryFrame() >= 0) {   // e354: belépő animáció (SPR99, 32x32, maszk 32 sorral lejjebb) a kezdőhely bal felső sarkában
                static Image s99e = loadILBM(A.dir + "/SPR/SPR99.LBM"); int sx0 = g.entryFrame();
                for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) if (s99e.whiteish(s99e.at(sx0 + x, 32 + y))) canvas->put(g.entryX() + x - camx, g.entryY() + y - camy, rgb(pp[s99e.at(sx0 + x, y) & 15]));
            }
            else if (g.explode) {   // (a pályakezdés belépő animációja előtt a szőrmók nem látszik)
                if (!partOn) {   // 50ca: a kirajzolt 16x16 póz minden nem 0 színű képpontja egy részecske (sorfolytonosan, max 177), helye a doboz bal felső sarka + (x,y)
                    partOn = true; partT = 0; parts.clear(); liqC = 1; tpCX = g.tpFromX; tpCY = g.tpFromY; partCol3 = rgb(pp[3]); partCol5 = rgb(pp[5]);
                    for (int y = 0; y < 16 && parts.size() < 177; y++) for (int x = 0; x < 16 && parts.size() < 177; x++) {
                        int X = col * 16 + x, Y = row + y; if (!tinted.whiteish(tinted.at(X, Y + 16))) continue;
                        int ci = tinted.at(X, Y); if (ci == 0) continue;
                        { int k = (int)parts.size(); parts.push_back({px - 8 + x, py - 8 + y, rgb(pp[ci]), true, DEATH_TAB[2 * k], DEATH_TAB[2 * k + 1], ci}); }
                    }
                }
                for (auto& q : parts) if (q.alive && q.y >= 0 && q.x >= 0 && q.x < g.level.w * TILE && q.y < g.level.h * TILE) canvas->put(q.x - camx, q.y - camy, (g.explode == 5 && (q.ci == 5 || q.ci == 1)) ? bodyCol(g.furry, q.ci == 5) : q.c);   // 620d: váltáskor a test-színű részecskék az új típus színét kapják
            }
        }
        { // állapotsor (alul, 24 sor): szőrmók-típusok, érme, élet
            // SPR99.LBM: 4 szőrmók-ikon (8,24,40,56; y=64), kijelölt keretes változat (16*k, y=96), maszk 16 sorral alatta; óra (80,64), érme (140,64), szív (168,64)
            static Image hud = loadILBM(A.dir + "/SPR/SPR99.LBM");
            static int hudLevel = -1, hudFrames = 0; if (hudLevel != g.level.number) { hudLevel = g.level.number; hudFrames = 0; } else hudFrames++;
            static const int ix[4] = {8, 25, 42, 58}; const int hx = (canvas->w - SW) / 2;   // széles képen középen
            for (int t = 1; t <= 4; t++) {
                int dx = ix[t - 1] + hx, dy = SH - 16;
                if (t == g.furry) canvas->blit(hud, 16 * (t - 1), 96, 16, 16, 16, dx, dy, scrPal);
                else if (g.level.avail[t]) canvas->blit(hud, 8 + 16 * (t - 1), 64, 16, 16, 16, dx, dy, scrPal);
                else for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int X = 8 + 16 * (t - 1) + x, Y = 80 + y; if (X < hud.w && Y < hud.h && hud.whiteish(hud.at(X, Y))) canvas->put(dx + x, dy + y, 0xFF000000u); }
            }
            // számjegyek: SPR99 (192+8d, 96), 8x16, maszk 16 sorral alatta (1000:2934 hívások, [512d] = 0xc0 + 8*d)
            auto digit = [&](int d, int x) { canvas->blit(hud, 192 + 8 * d, 96, 8, 16, 16, x + hx, SH - 16, scrPal); };
            int t = g.timeLeft;
            // óra: az utolsó 0x134 kockában forgó óra (1000:284d: SPR99 (208 + 16*((t%28)/4), 64)), különben álló
            if (t < 0x134) canvas->blit(hud, 208 + 16 * ((t % 28) / 4), 64, 16, 16, 16, 144 + hx, SH - 16, scrPal);
            else canvas->blit(hud, 80, 64, 16, 16, 16, 144 + hx, SH - 16, scrPal);
            // idő: mp = t/30 (1000:28bd); 300 alatt villog (2dd5: (t/15) páros kockákban rejtve)
            if (t >= 300 || ((t / 15) & 1)) {
                int sec = t / 30, m = (sec / 60) & 15, ss = sec % 60;
                digit(m, 160);
                for (int yy : {4, 9}) for (int a = -1; a <= 2; a++) for (int c = -1; c <= 2; c++) canvas->put(170 + hx + c, SH - 16 + yy + a, (a >= 0 && a <= 1 && c >= 0 && c <= 1) ? 0xFFFFFFFFu : 0xFF000000u);
                digit(ss / 10, 175); digit(ss % 10, 183);
            }
            canvas->blit(hud, 138, 64, 14, 16, 16, 247 + hx, SH - 16, scrPal);
            { int c = std::min(99, g.coins); digit(c / 10, 263); digit(c % 10, 271); }
            canvas->blit(hud, 168, 64, 16, 16, 16, 280 + hx, SH - 16, scrPal);
            { int l = std::min(99, g.lives); digit(l / 10, 299); digit(l % 10, 307); }
        }
        if (g.pendWait >= 0) {   // e79a / e888 / e8a6 (bónusz be, lejárt idő bónuszban, bónusz kijárata): 63 kockán át 10970 -> DAC = szín * [21ed] >> 6 (a teljes kép, az állapotsor is)
            int v = std::max(0, g.pendWait);
            for (int i = 0; i < canvas->w * SH; i++) { uint32_t c = canvas->px[i]; uint32_t o = 0xFF000000u; for (int sh = 0; sh <= 16; sh += 8) { int c6 = ((c >> sh) & 255) >> 2; o |= (uint32_t)(((c6 * v) >> 6) * 255 / 63) << sh; } canvas->px[i] = o; }
        }
        if (shotPath) for (int k = 0; k < 10; k++) { int si = Game::rec(k); if (g.W(si + 0xc) != 1) continue; int ex = g.W(si + 0x48), ey = g.W(si + 0x4a); auto it2 = trace.find(k); if (it2 == trace.end()) it2 = trace.emplace(k, std::array<int, 4>{ex, ex, ey, ey}).first; auto& r = it2->second; r[0] = std::min(r[0], ex); r[1] = std::max(r[1], ex); r[2] = std::min(r[2], ey); r[3] = std::max(r[3], ey); }
        if (shotPath && ++frame >= shotFrames) {
            for (auto& kv : trace) printf("ent %d x %d..%d y %d..%d\n", kv.first, kv.second[0], kv.second[1], kv.second[2], kv.second[3]);
            FILE* f = fopen(shotPath, "wb"); fprintf(f, "P6\n%d %d\n255\n", canvas->w, SH);
            for (int i = 0; i < canvas->w * SH; i++) { uint32_t c = canvas->px[i]; fputc((c >> 16) & 255, f); fputc((c >> 8) & 255, f); fputc(c & 255, f); }
            fclose(f); printf("player %d %d lives %d coins %d ents %zu\n", px, py, g.lives, g.coins, (size_t)0); running = false;
        }
        video.present(canvas->px, canvas->w);
        if (benchMode && !benchStep()) running = false;

        char title[200];
        snprintf(title, sizeof title, "Fury v" FURY_VERSION " - palya %d | tipus %d | erme %d elet %d | x %d y %d %s%s", g.level.number, g.furry, g.coins, g.lives, px, py, g.messageTimer > 0 ? "| " : "", g.messageTimer > 0 ? g.message.c_str() : "");
        if (g.messageTimer > 0) g.messageTimer--;
        SDL_SetWindowTitle(win, title);
        Uint32 dt = SDL_GetTicks() - t0; if (!shotPath && !benchMode && dt < 1000 / FPS) SDL_Delay(1000 / FPS - dt);
    }
    video.destroy(); SDL_Quit();
    return 0;
}
