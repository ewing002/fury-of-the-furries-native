// KMD -> WAV (ellenőrzéshez): a natív lejátszó + Nuked-OPL3, 44100 Hz mono. kmdwav <kmd> <mp> <out.wav>
#include "../src/kmd.hpp"
#include "../../third_party/nuked-opl3/opl3.h"
#include <cstdlib>
int main(int argc, char** argv) {
    if (argc < 4) return 1;
    static opl3_chip opl; const int R = 44100; OPL3_Reset(&opl, R);
    fury::KmdPlayer p; p.out = [&](int r, int v) { OPL3_WriteRegBuffered(&opl, (uint16_t)r, (uint8_t)v); };
    p.initOpl(); if (!p.load(argv[1])) return 2; p.start();
    int n = atoi(argv[2]) * R; std::vector<int16_t> pcm(n); double acc = 0; long sum = 0; int peak = 0;
    for (int i = 0; i < n; i++) { acc += 50.0 / R; while (acc >= 1) { acc -= 1; p.tick(); } int16_t o[2]; OPL3_GenerateResampled(&opl, o); pcm[i] = o[0]; sum += std::abs(o[0]); peak = std::max(peak, std::abs((int)o[0])); }
    FILE* f = fopen(argv[3], "wb"); uint32_t ds = n * 2, rs = 36 + ds; uint16_t fmt[] = {1, 1}; uint32_t sr = R, br = R * 2; uint16_t ba[] = {2, 16};
    fwrite("RIFF", 1, 4, f); fwrite(&rs, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); uint32_t c16 = 16; fwrite(&c16, 4, 1, f); fwrite(fmt, 2, 2, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(ba, 2, 2, f);
    fwrite("data", 1, 4, f); fwrite(&ds, 4, 1, f); fwrite(pcm.data(), 2, n, f); fclose(f);
    printf("avg %ld peak %d\n", sum / n, peak); return 0;
}
