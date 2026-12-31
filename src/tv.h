#pragma once
#include <SDL2/SDL.h>
#include "channels.h"
#include "store.h"
// The TV engine: one channel at a time. Every pass of the main loop: tv_update() (sound, clock, watchdog, the picture
// that's due). When drawing: tv_draw() draws the picture (or snow + tuning image, or NO SIGNAL) and the overlay, then
// draw menus/banners on top.
enum { TV_OFF, TV_TUNING, TV_PLAYING, TV_NO_SIGNAL };
void tv_setup(SDL_Renderer *ren, SDL_AudioDeviceID audio, Settings *set);
void tv_tune(Channel *c);          // NULL switches off
Channel *tv_channel(void);
int tv_state(void);
Uint32 tv_tuned_ms(void);
int tv_retries(void);              // reconnect attempts so far (0-3) for the channel being tuned
int tv_buffering(void);
// START while watching: pause (the picture and sound stop; the stream goes on into memory) and play on, behind live.
void tv_pause(int on);
int tv_paused(void);
int tv_pause_full(void);           // paused, and the memory for it is full (the stream will jump ahead there)
Uint32 tv_behind_ms(void);         // how far behind live the channel plays (0: live)            // playing, but the stream has run dry (picture frozen, no sound)
int tv_update(Uint32 *wait);       // 1: a new picture to draw; *wait: ms until it wants to be called again
void tv_draw(void);
void tv_overlay_step(int dir);
const char *tv_overlay_name(void);
int tv_nerd(char out[][96], int max);
// The picker (LEFT/RIGHT while watching): the tracks as labels and the one on (-1 none); choosing one (remembered
// per channel; subtitles -1 = off).
int tv_audio_tracks(char labels[][48], int max, int *cur);
void tv_audio_set(int t);
int tv_sub_tracks(char labels[][48], int max, int *cur);
void tv_sub_set(int t);
void tv_subtitle(char *out, size_t n);   // the subtitle on now, lines split by \n ("" none)
void tv_hwdec(int on);             // Settings > Hardware decoding (takes effect on the next channel)   // stats for nerds: "LABEL|values" lines, returns how many
