#include "sound.h"
#include <SDL.h>
#include "sammy_sounds.inc"

namespace {
struct Voice { const SammySound* s = nullptr; double pos = 0; };
Voice voice[2];
SDL_AudioDeviceID dev = 0;
int devRate = 44100;
bool isMuted = false;

const SammySound* find(int id) {
    for (int i = 0; i < kSammySoundCount; i++) if (kSammySounds[i].id == id) return &kSammySounds[i];
    return nullptr;
}
void mix(void*, Uint8* out8, int bytes) {
    Sint16* out = (Sint16*)out8; int n = bytes / 2;
    for (int i = 0; i < n; i++) {
        int acc = 0;
        for (auto& v : voice) {
            if (!v.s) continue;
            unsigned k = (unsigned)v.pos;
            if (k >= v.s->len) { v.s = nullptr; continue; }
            acc += ((int)v.s->data[k] - 128) * 96;                       // 8-bit unsigned samples, as on the Mac
            v.pos += (double)v.s->rate / devRate;
        }
        if (isMuted) acc = 0;
        out[i] = (Sint16)(acc > 32767 ? 32767 : acc < -32768 ? -32768 : acc);
    }
}
}

namespace Sound {
bool init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    SDL_AudioSpec want{}, have{};
    want.freq = 44100; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 512; want.callback = mix;
    dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if (!dev) return false;
    devRate = have.freq > 0 ? have.freq : 44100;
    SDL_PauseAudioDevice(dev, 0);
    return true;
}
void play(int id) {
    const bool ifFree = (id & (1 << 16)) != 0, ifQuiet = (id & (1 << 17)) != 0; id &= 0xFFFF;
    const SammySound* s = find(id); if (!s || !dev) return;
    SDL_LockAudioDevice(dev);
    if (ifQuiet && (voice[0].s || voice[1].s)) { SDL_UnlockAudioDevice(dev); return; }
    if (ifFree) for (auto& v : voice) if (v.s && v.s->pri == 3) { SDL_UnlockAudioDevice(dev); return; }   // (CODE 1 $534E)
    int slot = -1;
    for (int i = 0; i < 2 && slot < 0; i++) if (!voice[i].s) slot = i;
    if (slot < 0) {                                                       // both busy: the lower priority one gives way
        int lo = voice[0].s->pri <= voice[1].s->pri ? 0 : 1;
        if (s->pri >= voice[lo].s->pri) slot = lo;
    }
    if (slot >= 0) { voice[slot].s = s; voice[slot].pos = 0; }
    SDL_UnlockAudioDevice(dev);
}
void stopAll() { if (!dev) return; SDL_LockAudioDevice(dev); for (auto& v : voice) v.s = nullptr; SDL_UnlockAudioDevice(dev); }
void setMuted(bool m) { isMuted = m; }
bool muted() { return isMuted; }
}
