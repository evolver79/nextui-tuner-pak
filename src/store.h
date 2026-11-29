// Settings and the user's lists (favourites, hidden, dead channels), kept in the data folder.
#pragma once
#include "channels.h"

typedef struct {
  char languages[256];   // "eng,nor" (ISO 639-3, as iptv-org names its lists)
  char countries[256];   // "NO,GB"
  unsigned genres;       // bit per genre (1 << G_xxx): shown
  int adult;
  int max_height;        // 480 / 720 / 1080: skip iptv-org streams above it
  int overlay;
  int theme;
  int free_off;          // only your own playlists (no Pluto, Samsung, iptv-org, epgshare01)
  int mine_off;          // only the free channels: playlists.txt and custom_m3u skipped (kept, just not loaded)
  int suggest_favs;      // suggest a favourite after a lot of watching (off by default)
  int mine_az;           // your channels A-Z instead of playlist order
  int plain_tuning;      // 1: no snow/picture/hiss while a channel loads, just the channel info and LOADING
  int hwdec;             // 1: H.264/H.265 on the video engine (hwdec.c), 0: always in software
  int autocrop;
  int guide_favs;        // the Guide page shows only favourites (X there)          // 1: crop black borders (a 4:3 film pillarboxed in a 16:9 feed fills the screen)
  char pin[5];           // adult PIN, "" = none
  char last_channel[64]; // key of the channel watched last (Tuner starts on it)
  int setup_done;
  char custom_m3u[1024];   // extra playlists: URLs or files, separated by spaces
  char custom_xmltv[1024]; // their guides
  char pak_dir[512];       // not saved: where playlists.txt lives
} Settings;

extern char data_dir[512];
void store_init(const char *dir);
void settings_defaults(Settings *s);
void settings_load(Settings *s);
void settings_save(const Settings *s);
int list_has(const char *csv, const char *item);      // "eng,nor" contains "nor"
void list_toggle(char *csv, size_t size, const char *item);

// Favourites and hidden channels, by Channel.key. Dead channels: hidden for a week after the watchdog gives up.
int is_fav(const char *key);
void toggle_fav(const char *key);
int is_hidden(const char *key);
void toggle_hidden(const char *key);
int is_dead(const char *key);
void mark_dead(const char *key);
int fav_count(void);
void unhide_all(void);

// Watching: seconds per channel, fading (half-life 14 days), and the channels watched most recently.
void watch_add(const char *key, double seconds);   // records a viewing (counts toward Most watched and Recently watched)
double watch_score(const char *key);               // faded seconds, 0 when never watched
int recent_count(void);
const char *recent_key(int i);                     // 0 = the most recent
// The audio track chosen on a channel (LEFT/RIGHT while watching): its language (may be "") and position, -1 if none.
int audio_pref_get(const char *key, char *lang, size_t n);
void audio_pref_set(const char *key, const char *lang, int pos);
// The subtitles you chose per channel (subs.txt): 1 and the language (or name) when you chose, "" = off; 0 never.
int sub_pref_get(const char *key, char *lang, size_t n);
void sub_pref_set(const char *key, const char *lang);
// Backup (Settings): the lists and the settings in one text file, and back (then load the settings again). 0 = done.
int store_backup(const char *file);
int store_restore(const char *file);
int was_suggested(const char *key);                // favourite suggestions: each channel once
void mark_suggested(const char *key);
