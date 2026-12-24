// Quagmire 3 - Sammy's own sounds, played the way Sammy plays them: two voices; a new sound takes a free voice, or
// replaces the one playing at a lower priority (CODE 1 $2B16).
#pragma once
namespace Sound {
bool init();                 // opens the audio device (false: no sound, the game still runs)
void play(int id);           // one of Sammy's sound numbers (398-462); with kSndIfNoPri3 (world.h) added: only if
                             // neither voice is playing a priority-3 sound (Sammy's rolling sound)
void playIntro();            // the first Quagmire's fanfare (on its own voice), for the start-up card
void stopIntro();
void stopAll();
void setMuted(bool m);
bool muted();
}
