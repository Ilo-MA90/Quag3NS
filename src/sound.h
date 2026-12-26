// Quagmire 3 - Sammy's own sounds, played the way Sammy plays them: two voices; a new sound takes a free voice, or
// replaces the one playing at a lower priority (CODE 1 $2B16).
#pragma once
namespace Sound {
bool init();                 // opens the audio device (false: no sound, the game still runs)
void play(int id);           // one of Sammy's sound numbers (398-462); with kSndIfNoPri3 (world.h) added: only if
                             // neither voice is playing a priority-3 sound (Sammy's rolling sound)
void playIntro();            // the first Quagmire's fanfare (on its own voice), for the start-up card
void playClick(bool choose);   // (Quagmire 3) the menu's click: moving (or opening it), and choosing
void playStart();            // (Quagmire 3) the Start sound: the teleporter's beam, slowed, in a soft reverb
void stopIntro();
// (Quagmire 3) the music: which track should be playing (-1: none). Asking for the one already playing does nothing;
// another fades the old one out over fadeOut seconds and starts the new one from its beginning, fading in over fadeIn.
enum { kMusicNone = -1, kMusicTitle = 0 };
void music(int id, float fadeOut = 3.0f, float fadeIn = 0.3f);
// (Quagmire 3) how near the nearest singing angel is: 0 (half a level away, or none) .. 1 (upon him); her singing is
// louder and echoes more the nearer she is
void angelVoice(float nearness);
void stopAll();
void setMuted(bool m);
bool muted();
}
