// Hangeffektek: SND\SAMPLEnn.IFF (AIFF, 8 bites előjeles) -> SDL hang, egyszerű többszólamú keverő
// A játék hangazonosítója n -> SAMPLE{n+1} (NOTES.md 27. fejezet)
#pragma once
#include <SDL.h>
#include "data.hpp"
#include <mutex>
#include <deque>
#include <atomic>
#include <cmath>
#include "kmd.hpp"
#include "../../third_party/nuked-opl3/opl3.h"

namespace fury {

struct Sample { std::vector<int16_t> pcm; double rate = 11127; };

inline double ext80(const uint8_t* b) {          // 80 bites IEEE extended -> double
    int e = ((b[0] & 0x7f) << 8) | b[1];
    uint64_t m = 0; for (int i = 0; i < 8; i++) m = (m << 8) | b[2 + i];
    return std::ldexp((double)m, e - 16383 - 63);
}

inline bool loadAiffMem(const std::vector<uint8_t>& d, Sample& s);
inline bool loadAiff(const std::string& path, Sample& s) { return loadAiffMem(readFile(path), s); }
inline bool loadAiffMem(const std::vector<uint8_t>& d, Sample& s) {
    if (d.size() < 12 || memcmp(d.data(), "FORM", 4) || memcmp(d.data() + 8, "AIFF", 4)) return false;
    int bits = 8, ch = 1; const uint8_t* snd = nullptr; size_t n = 0;
    for (size_t pos = 12; pos + 8 <= d.size();) {
        uint32_t sz = be32(&d[pos + 4]); const uint8_t* c = &d[pos + 8];
        if (!memcmp(&d[pos], "COMM", 4)) { ch = be16(c); bits = be16(c + 6); s.rate = ext80(c + 8); }
        else if (!memcmp(&d[pos], "SSND", 4)) { snd = c + 8; n = sz > 8 ? sz - 8 : 0; n = std::min(n, d.size() - (pos + 16)); }
        pos += 8 + sz + (sz & 1);
    }
    if (!snd || bits != 8 || ch != 1) return false;
    s.pcm.resize(n);
    for (size_t i = 0; i < n; i++) s.pcm[i] = (int16_t)((int8_t)snd[i]) * 128;
    return true;
}

class Audio {
public:
    bool enabled = false;
    bool sfxOff = false;   // menü: "Sounds off" ([20ec])
    // zene: KMD (OPL2) a 8dd3-as lejátszó C++ változatával, 50 Hz-es tick (INT 1Ch, PIT 0x5d37), Nuked-OPL3 hangkeltéssel
    void music(const std::string& path) {
        std::lock_guard<std::mutex> lk(mu);
        if (path == curSong) return;                 // 08d4: ugyanaz a dal -> nem indul újra
        curSong = path;
        if (kmd.load(path)) kmd.start(); else kmd.stop();
    }
    // az eredeti bevezető (INTRO.DAT) hangjai és zenéje memóriából
    void musicMem(const std::string& tag, const std::vector<uint8_t>& d) {
        std::lock_guard<std::mutex> lk(mu);
        curSong = tag; musicGain = 1.0f;
        if (kmd.loadMem(d)) kmd.start(); else kmd.stop();
    }
    void stopMusic() { std::lock_guard<std::mutex> lk(mu); kmd.stop(); curSong.clear(); }
    std::atomic<float> musicGain{1.0f};
    std::atomic<int> volume{100}, musicVolume{100};   // fury.ini volume= / music= (percent; Ctrl+Up / Ctrl+Down)
    const Sample* addSample(const std::vector<uint8_t>& d) {
        Sample s; if (!loadAiffMem(d, s)) return nullptr;
        std::lock_guard<std::mutex> lk(mu); extra.push_back(std::move(s)); return &extra.back();
    }
    // nyers, előjeles 8 bites PCM (az INTRO.DAT .SND bejegyzései: 8 bájtos fejléc u32 méret (BE) + u16 mintavételi frekvencia (BE) + u16, majd a minta)
    const Sample* addRaw(const uint8_t* pcm, size_t n, double rate) {
        Sample s; s.rate = rate; s.pcm.resize(n); for (size_t i = 0; i < n; i++) s.pcm[i] = (int16_t)((int8_t)pcm[i]) * 128;
        std::lock_guard<std::mutex> lk(mu); extra.push_back(std::move(s)); return &extra.back();
    }
    void playSample(const Sample* sm) {
        if (!enabled || sfxOff || !dev || !sm || sm->pcm.empty()) return;
        std::lock_guard<std::mutex> lk(mu);
        for (auto& v : voices) if (!v.s) { v = {sm, 0.0}; return; }
    }
    ~Audio() { if (dev) SDL_CloseAudioDevice(dev); }
    bool init(const std::string& gameDir) {
        for (int i = 1; i <= 32; i++) {
            char n[64]; snprintf(n, sizeof n, "/SND/SAMPLE%02d.IFF", i);
            Sample s; if (loadAiff(gameDir + n, s)) samples[i - 1] = std::move(s);
        }
        SDL_AudioSpec want{}, have{};
        want.freq = 22050; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 1024;
        want.callback = &Audio::cb; want.userdata = this;
        dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
        if (!dev) return false;
        outRate = have.freq;
        OPL3_Reset(&opl, outRate);
        kmd.out = [this](int r, int v) { OPL3_WriteRegBuffered(&opl, (uint16_t)r, (uint8_t)v); };
        kmd.initOpl();
        SDL_PauseAudioDevice(dev, 0);
        return true;
    }
    void play(int id) {                           // id = a játék hangazonosítója (0..24)
        if (!enabled || sfxOff || !dev || id < 0 || id >= 32 || samples[id].pcm.empty()) return;
        std::lock_guard<std::mutex> lk(mu);
        for (auto& v : voices) if (!v.s) { v = {&samples[id], 0.0}; return; }
    }
private:
    struct Voice { const Sample* s = nullptr; double pos = 0; };
    Sample samples[32]; std::deque<Sample> extra; Voice voices[8]; SDL_AudioDeviceID dev = 0; int outRate = 22050; std::mutex mu;
    opl3_chip opl; KmdPlayer kmd; std::string curSong; double tickAcc = 0;
    static void cb(void* u, Uint8* stream, int len) {
        Audio* a = (Audio*)u; int16_t* out = (int16_t*)stream; int n = len / 2;
        std::lock_guard<std::mutex> lk(a->mu);
        for (int i = 0; i < n; i++) {
            int mix = 0;
            a->tickAcc += 50.0 / a->outRate;          // 50 Hz zene-tick
            while (a->tickAcc >= 1.0) { a->tickAcc -= 1.0; a->kmd.tick(); }
            int16_t o2[2]; OPL3_GenerateResampled(&a->opl, o2);
            if (a->enabled) mix += (int)(o2[0] * 2 * a->musicGain.load() * a->musicVolume.load() / 100);
            for (auto& v : a->voices) if (v.s) {
                size_t idx = (size_t)v.pos;
                if (idx >= v.s->pcm.size()) { v.s = nullptr; continue; }
                mix += v.s->pcm[idx]; v.pos += v.s->rate / a->outRate;
            }
            mix = mix * a->volume.load() / 100;
            out[i] = (int16_t)std::max(-32767, std::min(32767, mix / 2));
            if (!a->enabled) out[i] = 0;
        }
    }
};

}  // namespace fury
