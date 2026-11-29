// KMD-lejátszó teszt: ugyanazt a naplót írja, mint az emu/probe32.py (tick reg val), hogy össze lehessen vetni.
// kmdlog <kmd-mappa> <dal1,dal2,...> <tickek> <kimenet> [kezdő sebesség]
#include "../src/kmd.hpp"
#include <sstream>
int main(int argc, char** argv) {
    if (argc < 5) { printf("kmdlog <dir> <names> <ticks> <out> [speed]\n"); return 1; }
    fury::KmdPlayer p; long tick = -1; FILE* f = fopen(argv[4], "w");
    p.out = [&](int r, int v) { fprintf(f, "%ld %02x %02x\n", tick, r, v); };
    if (argc > 5) p.speed8b = atoi(argv[5]);
    p.initOpl();
    std::stringstream ss(argv[2]); std::string nm; int si = 0, n = atoi(argv[3]);
    while (std::getline(ss, nm, ',')) {
        for (auto& ch : nm) ch = toupper(ch);
        tick = si * 100000L;
        if (!p.load(std::string(argv[1]) + "/" + nm + ".KMD")) { printf("load fail %s\n", nm.c_str()); return 1; }
        p.start();
        for (int t = 1; t <= n; t++) { tick = si * 100000L + t; p.tick(); }
        si++;
    }
    fclose(f); return 0;
}
