#include "sound.h"
#include <SDL.h>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <vector>
#include "sammy_sounds.inc"
#include "intro_art.inc"
#include "start_sound.inc"
#include "ui_click.inc"
#include "gameover_sound.inc"
#include "ninja_sounds.inc"
#include "zombie_sounds.inc"
#include "angel_sounds.inc"
#include "lock_sounds.inc"
#include "acid_sounds.inc"
#include <cstdint>
// (Quagmire 3) the music: see "the music" below
struct MusicTrack { int rate; long frames; long loopAt; const uint32_t* d; };   // (loopAt: where the start comes in again)
#include "music_title.inc"

// Sammy's sounds are 8-bit, 11 or 22 kHz. Stepping through them sample by sample at the output rate (44.1 or 48 kHz)
// repeats each one 2-4 times, which adds a gritty buzz above the sound (the Mac's own speaker filtered that out). So
// each voice is read with smooth (cubic) interpolation and then gently filtered at just under half its own rate, the
// way the Mac's output stage did. The Switch also gets a longer buffer, so the sound never runs dry between frames.
namespace {
const SammySound kIntro = {425, kIntroRate, 3, kIntroPcm, (unsigned)sizeof kIntroPcm};   // the first Quagmire's fanfare
struct Voice { const SammySound* s = nullptr; double pos = 0; float lp1 = 0, lp2 = 0, k = 1, gain = 1; };
Voice voice[5];                                     // Sammy's two channels, one for the fanfare, and (Quagmire 3) the blue hunters' two
constexpr float kSoftGain = 0.8f;                   // (Quagmire 3) the landing clunk when it doesn't hurt: a touch quieter
constexpr float kHunterGain = 0.6f;                 // (Quagmire 3) a blue hunter's sounds: Sammy's own, a little quieter
SDL_AudioDeviceID dev = 0;
int devRate = 44100, devChannels = 1;
bool isMuted = false;
// (Quagmire 3) the Start sound: stereo, mu-law, on a voice of its own
float muLaw[256];
struct Clip { bool on = false; double pos = 0; const unsigned char* d = nullptr; long n = 0; } startClip;   // (the Start sound, or the game-over one)
struct UiClip { const short* d = nullptr; long n = 0; double pos = 0; } uiClip;   // (the menu's click)
// (Quagmire 3) the ninjas' footsteps and calls (470-478): three voices of their own, so they never cut off Sammy's
// sounds; each plays a touch higher or lower (up to 4%), so a pack of ninjas don't sound like one
struct AcidV { const short* d = nullptr; long n = 0; double pos = 0; float fade = 1, step = 0; } acidV[2];   // (Quagmire 3) the acid's sizzle, its drain
struct NClip { const short* d = nullptr; long n = 0; double pos = 0, rate = 1; float gain = 1; bool call = false, angel = false; } nclip[3];
// (Quagmire 3) the angel's singing: quiet when she is far, louder as she nears, with more echo (a feedback delay,
// on her voice alone). The app sets the targets each frame from the nearest singing angel; they glide there.
float angGain = 0.3f, angEcho = 0.1f, angGainT = 0.3f, angEchoT = 0.1f;
std::vector<float> angBuf; size_t angPos = 0;

const SammySound* find(int id) {
    for (int i = 0; i < kSammySoundCount; i++) if (kSammySounds[i].id == id) return &kSammySounds[i];
    return nullptr;
}
inline float smp(const SammySound* s, long k) {
    if (k < 0) k = 0;
    if (k >= (long)s->len) return 0.0f;
    return ((int)s->data[k] - 128) / 128.0f;
}
void start(Voice& v, const SammySound* s, float gain = 1) {
    v.s = s; v.pos = 0; v.lp1 = v.lp2 = 0; v.gain = gain;
    double fc = 0.45 * s->rate; if (fc > 0.45 * devRate) fc = 0.45 * devRate;      // just under half the sound's own rate
    v.k = (float)(1.0 - std::exp(-2.0 * 3.14159265358979 * fc / devRate));
}
// ---------- (Quagmire 3) the music ----------
// Each track is packed by tools/music/encode.c: per channel, a 4-tap adaptive predictor (as QOA does it) corrected by
// 4-bit steps in slices of 15 samples; each 4095 samples the predictors' state is written again. A track plays through
// to its end; near the end (at loopAt) its start comes in again over the end's tail, the two crossfaded, so it loops
// without a seam. Changing track fades the old one out (and the new one in).
const MusicTrack* const kTracks[] = {&kMusic_title_track};
const float kMusicGain = 0.468f;            // (the tracks are packed 6.6 dB up, for detail: this puts them back as delivered)
enum { kSlice = 15, kFrame = kSlice * 273, kFrameWords = 8 + 273 * 4 };
int mSf[16], mDq[16][16];
struct MReader {                            // one place in a track, being decoded
    const MusicTrack* t = nullptr; long pos = 0;   // (pos: the next sample to decode)
    int h[2][4], w[2][4]; short buf[2][kSlice]; int bi = kSlice;
    float prev[2] = {0, 0}, cur[2] = {0, 0}; double ph = 1;
    void begin(const MusicTrack* tr) { t = tr; pos = 0; bi = kSlice; prev[0] = prev[1] = cur[0] = cur[1] = 0; ph = 1; }
    void slice() {
        const long fr = pos / kFrame, sl = (pos % kFrame) / kSlice; const uint32_t* f = t->d + fr * kFrameWords;
        if (pos % kFrame == 0) for (int c = 0; c < 2; c++) for (int i = 0; i < 4; i++) { uint32_t v = f[c * 4 + i]; h[c][i] = (int16_t)(v & 0xFFFF); w[c][i] = (int16_t)(v >> 16); }
        for (int c = 0; c < 2; c++) {
            const uint64_t s = ((uint64_t)f[8 + sl * 4 + c * 2] << 32) | f[8 + sl * 4 + c * 2 + 1]; const int* dq = mDq[s >> 60];
            int* H = h[c]; int* Wt = w[c];
            for (int i = 0; i < kSlice; i++) {
                long long p = 0; for (int j = 0; j < 4; j++) p += (long long)Wt[j] * H[j];
                int r = dq[(s >> (56 - 4 * i)) & 15], v = (int)(p >> 13) + r; v = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
                int d = r >> 4; for (int j = 0; j < 4; j++) Wt[j] += H[j] < 0 ? -d : d;
                H[0] = H[1]; H[1] = H[2]; H[2] = H[3]; H[3] = v; buf[c][i] = (short)v;
            }
        }
        bi = 0;
    }
    bool next(float& l, float& r) {         // the next output sample (at the device's rate); false at the track's end
        ph += (double)t->rate / devRate;
        while (ph >= 1) {
            if (pos >= t->frames) return false;
            if (bi >= kSlice) slice();
            prev[0] = cur[0]; prev[1] = cur[1]; cur[0] = buf[0][bi] / 32768.0f; cur[1] = buf[1][bi] / 32768.0f; bi++; pos++; ph -= 1;
        }
        float k = (float)ph; l = prev[0] + (cur[0] - prev[0]) * k; r = prev[1] + (cur[1] - prev[1]) * k; return true;
    }
};
struct MPlayer {                            // one track playing (two readers while it loops), fading in or out
    int id = -1; MReader a, b; float gain = 0, step = 0;   // (step: gain change a sample)
    bool on() const { return a.t != nullptr; }
    void mixInto(float& yl, float& yr) {
        float l = 0, r = 0, l2 = 0, r2 = 0;
        if (!a.next(l, r)) { a = b; b.t = nullptr; if (!a.t) return; a.next(l, r); }
        const MusicTrack* t = a.t;
        if (a.pos >= t->loopAt) {           // the end's tail, and the start again: crossfaded (equal power)
            if (!b.t) b.begin(t);
            b.next(l2, r2);
            float u = (float)(a.pos - t->loopAt) / (float)std::max(1L, t->frames - t->loopAt); u = std::min(1.0f, u);
            float ga = std::cos(u * 1.5707963f), gb = std::sin(u * 1.5707963f);
            l = l * ga + l2 * gb; r = r * ga + r2 * gb;
        }
        gain += step; if (gain >= 1) { gain = 1; step = 0; }
        if (gain <= 0 && step < 0) { a.t = b.t = nullptr; id = -1; return; }
        yl += l * gain * kMusicGain; yr += r * gain * kMusicGain;
    }
} mp[2];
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
            acc += v.lp2 * v.gain;
            v.pos += (double)v.s->rate / devRate;
        }
        float y = acc * 0.4f;                                    // (as loud as before: 96 a step, each voice)
        float yl = y, yr = y;
        if (startClip.on) {                                      // the Start sound, in stereo
            long k = (long)startClip.pos; const long n = startClip.n; const unsigned char* kStartMuLaw = startClip.d;
            if (k + 1 >= n) startClip.on = false;
            else { float t = (float)(startClip.pos - k);
                yl += muLaw[kStartMuLaw[k * 2]] * (1 - t) + muLaw[kStartMuLaw[k * 2 + 2]] * t;
                yr += muLaw[kStartMuLaw[k * 2 + 1]] * (1 - t) + muLaw[kStartMuLaw[k * 2 + 3]] * t;
                startClip.pos += (double)kStartRate / devRate; }
        }
        float ang = 0;
        for (auto& c : nclip) if (c.d) {                         // the ninjas, zombies, and the angel
            long k = (long)c.pos;
            if (k + 1 >= c.n) { c.d = nullptr; continue; }
            float t = (float)(c.pos - k), v = (c.d[k] * (1 - t) + c.d[k + 1] * t) / 32768.0f * c.gain; c.pos += c.rate;
            if (c.angel) ang += v; else { yl += v; yr += v; }
        }
        {   // the angel: her voice at her gain, and the echo of it (about 0.17 s, each repeat a little apart in the two ears)
            angGain += (angGainT - angGain) * 0.0005f; angEcho += (angEchoT - angEcho) * 0.0005f;
            if (angBuf.empty()) angBuf.assign((size_t)(devRate * 0.4), 0.0f);
            const size_t N = angBuf.size(), dl = (size_t)(devRate * 0.17), dr = (size_t)(devRate * 0.19);
            float tapL = angBuf[(angPos + N - dl) % N], tapR = angBuf[(angPos + N - dr) % N];
            float dry = ang * angGain;
            angBuf[angPos] = dry + (tapL + tapR) * 0.5f * (0.30f + 0.35f * angEcho);   // (more echo: longer to die away)
            angPos = (angPos + 1) % N;
            yl += dry + tapL * angEcho; yr += dry + tapR * angEcho;
        }
        for (auto& c : acidV) if (c.d) {                         // (Quagmire 3) the acid's sizzle and drain, on voices of their own
            long k = (long)c.pos;
            if (k + 1 >= c.n || c.fade <= 0) { c.d = nullptr; continue; }
            float t = (float)(c.pos - k), v = (c.d[k] * (1 - t) + c.d[k + 1] * t) / 32768.0f * c.fade; c.pos += (double)kNinjaRate / devRate;
            c.fade -= c.step; yl += v; yr += v;
        }
        if (uiClip.d) {                                          // the menu's click
            long k = (long)uiClip.pos;
            if (k + 1 >= uiClip.n) uiClip.d = nullptr;
            else { float t = (float)(uiClip.pos - k), v = (uiClip.d[k] * (1 - t) + uiClip.d[k + 1] * t) / 32768.0f; yl += v; yr += v; uiClip.pos += (double)kClickRate / devRate; }
        }
        for (auto& m : mp) if (m.on()) m.mixInto(yl, yr);    // the music
        if (isMuted) yl = yr = 0;
        yl = std::max(-1.0f, std::min(1.0f, yl)); yr = std::max(-1.0f, std::min(1.0f, yr));
        Sint16 ol = (Sint16)std::lround(yl * 32000.0f), orr = (Sint16)std::lround(yr * 32000.0f);
        if (devChannels == 1) out[i] = (Sint16)((ol + orr) / 2);
        else for (int c = 0; c < devChannels; c++) out[i * devChannels + c] = (c % 2) ? orr : ol;
    }
}
}

namespace Sound {
void playClip(const unsigned char* d, long frames);
bool init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    SDL_AudioSpec want{}, have{};
    for (int s = 0; s < 16; s++) { int f = (int)std::lround(std::pow(s + 1, 2.75)); for (int q = 0; q < 16; q++) { double v = (q >> 1) + 0.5; mDq[s][q] = (int)std::lround(f * ((q & 1) ? -v : v)); } mSf[s] = f; }
    for (int i = 0; i < 256; i++) { float e = i / 127.5f - 1; muLaw[i] = (e < 0 ? -1.0f : 1.0f) * (std::pow(256.0f, std::fabs(e)) - 1) / 255.0f; }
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
static constexpr float kAngelCryGain = 0.5f, kAngelSingGain = 1.6f;
static constexpr float kJingleGain = 0.32f, kKeyGain = 0.25f;     // (Quagmire 3) the jingle (485) and the key picked up (486): quieter   // (Quagmire 3) the angel: her cry quieter, her singing louder
void play(int id) {
    if ((id & 0xFFFF) == 479 || (id & 0xFFFF) == 500) {          // (Quagmire 3) the acid: 479 its sizzle (with kSndStop: fade it out), 500 its drain
        if (!dev) return; SDL_LockAudioDevice(dev);
        AcidV& c = acidV[(id & 0xFFFF) == 500 ? 1 : 0];
        if (id & (1 << 20)) { if (c.d) c.step = 1.0f / (0.08f * devRate); }
        else { c.d = (id & 0xFFFF) == 500 ? kAcidDrainSnd : kAcidHiss; c.n = (long)((id & 0xFFFF) == 500 ? sizeof kAcidDrainSnd : sizeof kAcidHiss) / 2; c.pos = 0; c.fade = 1; c.step = 0; }
        SDL_UnlockAudioDevice(dev); return;
    }
    const bool ifFree = (id & (1 << 16)) != 0, ifQuiet = (id & (1 << 17)) != 0, hunter = (id & (1 << 18)) != 0, soft = (id & (1 << 19)) != 0; id &= 0xFFFF;
    const int b = hunter ? 3 : 0;                                  // (Sammy's voices 0-1; a blue hunter's 3-4)
    if ((id >= 470 && id <= 478) || (id >= 480 && id <= 499)) {   // (Quagmire 3: a ninja's, a zombie's, the locks', the angel's)
        if (!dev) return;
        if (id == 488) return;                                   // (488: none)
        const NinjaClip& nc = id == 489 ? kAngelHitClip : id >= 490 ? kAngelClips[id - 490] : id >= 485 ? kLockClips[id - 485] : id >= 480 ? kZombieClips[id - 480] : kNinjaClips[id - 470]; const bool call = id >= 475;
        SDL_LockAudioDevice(dev);
        if (id == 489) for (auto& c : nclip) if (c.angel) c.d = nullptr;   // (her cry cuts her singing off)
        NClip* v = nullptr;
        for (auto& c : nclip) if (!c.d) { v = &c; break; }
        if (!v) for (auto& c : nclip) if (!c.call) { v = &c; break; }      // (all busy: a footstep gives way, never a call...)
        if (!v && call) { v = &nclip[0]; for (auto& c : nclip) if (c.pos / c.n > v->pos / v->n) v = &c; }   // (...or the call nearest its end, for a call)
        if (v) { v->d = nc.d; v->n = nc.n; v->pos = 0; v->call = call; v->angel = id >= 490; v->gain = id == 489 ? kAngelCryGain : id >= 490 ? kAngelSingGain : id == 485 ? kJingleGain : id == 486 ? kKeyGain : 1.0f; v->rate = (double)kNinjaRate / devRate * (id >= 485 ? 1.0 : 0.96 + 0.08 * (std::rand() % 1000) / 999.0); }   // (her singing stays in tune; her cry, 489, is heard as it is, not faded by distance)
        SDL_UnlockAudioDevice(dev);
        return;
    }
    if (id == 452) { playClip(kGameOverMuLaw, (long)sizeof kGameOverMuLaw / 2); return; }   // (Quagmire 3: game over is the first Quagmire's witch laugh)
    const SammySound* s = find(id); if (!s || !dev) return;
    SDL_LockAudioDevice(dev);
    if (ifQuiet && (voice[b].s || voice[b + 1].s)) { SDL_UnlockAudioDevice(dev); return; }
    if (ifFree) for (int i = b; i < b + 2; i++) if (voice[i].s && voice[i].s->pri == 3) { SDL_UnlockAudioDevice(dev); return; }   // (CODE 1 $534E)
    int slot = -1;
    for (int i = b; i < b + 2 && slot < 0; i++) if (!voice[i].s) slot = i;
    if (slot < 0) {                                                       // both busy: the lower priority one gives way
        int lo = voice[b].s->pri <= voice[b + 1].s->pri ? b : b + 1;
        if (s->pri >= voice[lo].s->pri) slot = lo;
    }
    if (slot >= 0) start(voice[slot], s, hunter ? kHunterGain : soft ? kSoftGain : 1.0f);
    SDL_UnlockAudioDevice(dev);
}
void playIntro() { if (!dev) return; SDL_LockAudioDevice(dev); start(voice[2], &kIntro); SDL_UnlockAudioDevice(dev); }
void playClick(bool choose) {
    if (!dev) return;
    SDL_LockAudioDevice(dev);
    uiClip.d = choose ? kClickChoose : kClickMove; uiClip.n = choose ? (long)(sizeof kClickChoose / 2) : (long)(sizeof kClickMove / 2); uiClip.pos = 0;
    SDL_UnlockAudioDevice(dev);
}
void playClip(const unsigned char* d, long frames) { if (!dev) return; SDL_LockAudioDevice(dev); startClip.on = true; startClip.pos = 0; startClip.d = d; startClip.n = frames; SDL_UnlockAudioDevice(dev); }
void playStart() { playClip(kStartMuLaw, (long)sizeof kStartMuLaw / 2); }
void stopIntro() { if (!dev) return; SDL_LockAudioDevice(dev); voice[2].s = nullptr; SDL_UnlockAudioDevice(dev); }
void stopAll() { if (!dev) return; SDL_LockAudioDevice(dev); for (auto& v : voice) v.s = nullptr; for (auto& c : nclip) c.d = nullptr; for (auto& c : acidV) c.d = nullptr; startClip.on = false; SDL_UnlockAudioDevice(dev); }
void music(int id, float fadeOut, float fadeIn) {
    if (!dev) return;
    if (id >= (int)(sizeof kTracks / sizeof kTracks[0])) id = -1;
    SDL_LockAudioDevice(dev);
    bool have = false;
    for (auto& m : mp) if (m.on() && m.id == id && m.step >= 0) have = true;   // (already playing, not fading out)
    if (!have) {
        for (auto& m : mp) if (m.on() && (m.step >= 0 || m.id == id)) m.step = -1.0f / std::max(1.0f, fadeOut * devRate);
        if (id >= 0) {
            MPlayer* f = !mp[0].on() ? &mp[0] : !mp[1].on() ? &mp[1] : (mp[0].gain < mp[1].gain ? &mp[0] : &mp[1]);   // (the quieter one gives way)
            f->id = id; f->a.begin(kTracks[id]); f->b.t = nullptr; f->gain = 0; f->step = 1.0f / std::max(1.0f, fadeIn * devRate);
        }
    }
    SDL_UnlockAudioDevice(dev);
}
void angelVoice(float nearness) {                       // 0 (half a level off, or none singing) .. 1 (upon him)
    nearness = std::max(0.0f, std::min(1.0f, nearness));
    angGainT = 0.18f + 0.82f * nearness * nearness;          // (quiet far off, full close by)
    angEchoT = 0.08f + 0.52f * nearness;                     // (and more echo the nearer she is)
}
void setMuted(bool m) { isMuted = m; }
bool muted() { return isMuted; }
}
