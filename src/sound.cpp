#include "sound.h"
#include <SDL.h>
#include <cmath>
#include "sammy_sounds.inc"
#include "intro_art.inc"

// Sammy's sounds are 8-bit, 11 or 22 kHz. Stepping through them sample by sample at the output rate (44.1 or 48 kHz)
// repeats each one 2-4 times, which adds a gritty buzz above the sound (the Mac's own speaker filtered that out). So
// each voice is read with smooth (cubic) interpolation and then gently filtered at just under half its own rate, the
// way the Mac's output stage did. The Switch also gets a longer buffer, so the sound never runs dry between frames.
namespace {
const SammySound kIntro = {425, kIntroRate, 3, kIntroPcm, (unsigned)sizeof kIntroPcm};   // the first Quagmire's fanfare
struct Voice { const SammySound* s = nullptr; double pos = 0; float lp1 = 0, lp2 = 0, k = 1; };
Voice voice[3];                                     // Sammy's two channels, and one for the fanfare
SDL_AudioDeviceID dev = 0;
int devRate = 44100, devChannels = 1;
bool isMuted = false;

const SammySound* find(int id) {
    for (int i = 0; i < kSammySoundCount; i++) if (kSammySounds[i].id == id) return &kSammySounds[i];
    return nullptr;
}
inline float smp(const SammySound* s, long k) {
    if (k < 0) k = 0;
    if (k >= (long)s->len) return 0.0f;
    return ((int)s->data[k] - 128) / 128.0f;
}
void start(Voice& v, const SammySound* s) {
    v.s = s; v.pos = 0; v.lp1 = v.lp2 = 0;
    double fc = 0.45 * s->rate; if (fc > 0.45 * devRate) fc = 0.45 * devRate;      // just under half the sound's own rate
    v.k = (float)(1.0 - std::exp(-2.0 * 3.14159265358979 * fc / devRate));
}
void mix(void*, Uint8* out8, int bytes) {
    Sint16* out = (Sint16*)out8; int frames = bytes / 2 / devChannels;
    for (int i = 0; i < frames; i++) {
        float acc = 0;
        for (auto& v : voice) {
            if (!v.s) continue;
            long k = (long)v.pos; float t = (float)(v.pos - k);
            if (k >= (long)v.s->len) { v.s = nullptr; continue; }
            float p0 = smp(v.s, k - 1), p1 = smp(v.s, k), p2 = smp(v.s, k + 1), p3 = smp(v.s, k + 2);   // Catmull-Rom
            float x = p1 + 0.5f * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
            v.lp1 += v.k * (x - v.lp1); v.lp2 += v.k * (v.lp1 - v.lp2);              // two gentle poles
            acc += v.lp2;
            v.pos += (double)v.s->rate / devRate;
        }
        if (isMuted) acc = 0;
        float y = acc * 0.4f;                                    // (as loud as before: 96 a step, each voice)
        if (y > 1) y = 1; else if (y < -1) y = -1;
        Sint16 o = (Sint16)std::lround(y * 32000.0f);
        for (int c = 0; c < devChannels; c++) out[i * devChannels + c] = o;
    }
}
}

namespace Sound {
bool init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    SDL_AudioSpec want{}, have{};
#ifdef __SWITCH__
    want.freq = 48000; want.channels = 2; want.samples = 2048;          // the Switch's own rate and layout, and room to spare
#else
    want.freq = 44100; want.channels = 1; want.samples = 512;
#endif
    want.format = AUDIO_S16SYS; want.callback = mix;
    dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE | SDL_AUDIO_ALLOW_CHANNELS_CHANGE);
    if (!dev) return false;
    devRate = have.freq > 0 ? have.freq : want.freq;
    devChannels = have.channels > 0 ? have.channels : 1;
    SDL_PauseAudioDevice(dev, 0);
    return true;
}
void play(int id) {
    const bool ifFree = (id & (1 << 16)) != 0, ifQuiet = (id & (1 << 17)) != 0; id &= 0xFFFF;
    const SammySound* s = find(id); if (!s || !dev) return;
    SDL_LockAudioDevice(dev);
    if (ifQuiet && (voice[0].s || voice[1].s)) { SDL_UnlockAudioDevice(dev); return; }
    if (ifFree) for (int i = 0; i < 2; i++) if (voice[i].s && voice[i].s->pri == 3) { SDL_UnlockAudioDevice(dev); return; }   // (CODE 1 $534E)
    int slot = -1;
    for (int i = 0; i < 2 && slot < 0; i++) if (!voice[i].s) slot = i;
    if (slot < 0) {                                                       // both busy: the lower priority one gives way
        int lo = voice[0].s->pri <= voice[1].s->pri ? 0 : 1;
        if (s->pri >= voice[lo].s->pri) slot = lo;
    }
    if (slot >= 0) start(voice[slot], s);
    SDL_UnlockAudioDevice(dev);
}
void playIntro() { if (!dev) return; SDL_LockAudioDevice(dev); start(voice[2], &kIntro); SDL_UnlockAudioDevice(dev); }
void stopIntro() { if (!dev) return; SDL_LockAudioDevice(dev); voice[2].s = nullptr; SDL_UnlockAudioDevice(dev); }
void stopAll() { if (!dev) return; SDL_LockAudioDevice(dev); for (auto& v : voice) v.s = nullptr; SDL_UnlockAudioDevice(dev); }
void setMuted(bool m) { isMuted = m; }
bool muted() { return isMuted; }
}
