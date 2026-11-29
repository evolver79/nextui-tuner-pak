#include "store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <math.h>

char data_dir[512] = ".";

typedef struct { char key[64]; long when; } Entry;
typedef struct { Entry *v; int n; const char *file; } KeySet;
static KeySet favs = { 0, 0, "favourites.txt" }, hidden = { 0, 0, "hidden.txt" }, dead = { 0, 0, "dead.txt" }, suggested = { 0, 0, "suggested.txt" };

static void path(char *out, size_t size, const char *file) { snprintf(out, size, "%s/%s", data_dir, file); }

static void set_load(KeySet *s) {
  char p[600]; path(p, sizeof p, s->file);
  FILE *f = fopen(p, "r"); if (!f) return;
  char line[160];
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    if (!line[0]) continue;
    s->v = realloc(s->v, (s->n + 1) * sizeof *s->v);
    char *tab = strchr(line, '\t');
    s->v[s->n].when = tab ? atol(tab + 1) : 0;
    if (tab) *tab = 0;
    snprintf(s->v[s->n].key, sizeof s->v[s->n].key, "%s", line);
    s->n++;
  }
  fclose(f);
}

static void set_save(KeySet *s) {
  char p[600]; path(p, sizeof p, s->file);
  FILE *f = fopen(p, "w"); if (!f) return;
  for (int i = 0; i < s->n; i++) fprintf(f, "%s\t%ld\n", s->v[i].key, s->v[i].when);
  fclose(f);
}

static int set_find(KeySet *s, const char *key) {
  for (int i = 0; i < s->n; i++) if (!strcmp(s->v[i].key, key)) return i;
  return -1;
}

static void set_toggle(KeySet *s, const char *key) {
  int i = set_find(s, key);
  if (i >= 0) s->v[i] = s->v[--s->n];
  else { s->v = realloc(s->v, (s->n + 1) * sizeof *s->v); snprintf(s->v[s->n].key, sizeof s->v[s->n].key, "%s", key); s->v[s->n].when = time(NULL); s->n++; }
  set_save(s);
}


// --- watching statistics: watched.txt (key \t seconds \t last time), recent.txt (most recent first) ----------------
typedef struct { char key[64]; double secs; long last; } Watched;
static Watched *watched; static int nwatched;
static char recent[10][64]; static int nrecent;
#define HALF_LIFE (14.0 * 24 * 3600)

static double faded(const Watched *w, long now) { return w->secs * pow(0.5, (now - w->last) / HALF_LIFE); }

static void watch_save(void) {
  char p[600]; path(p, sizeof p, "watched.txt");
  FILE *f = fopen(p, "w");
  if (f) { long now = time(NULL); for (int i = 0; i < nwatched; i++) if (faded(&watched[i], now) > 10) fprintf(f, "%s\t%.0f\t%ld\n", watched[i].key, watched[i].secs, watched[i].last); fclose(f); }
  path(p, sizeof p, "recent.txt");
  f = fopen(p, "w");
  if (f) { for (int i = 0; i < nrecent; i++) fprintf(f, "%s\n", recent[i]); fclose(f); }
}

static void watch_load(void) {
  char p[600]; path(p, sizeof p, "watched.txt");
  FILE *f = fopen(p, "r"); char line[200];
  if (f) {
    while (fgets(line, sizeof line, f)) {
      char k[64]; double sec; long last;
      if (sscanf(line, "%63[^\t]\t%lf\t%ld", k, &sec, &last) == 3) {
        watched = realloc(watched, (nwatched + 1) * sizeof *watched);
        snprintf(watched[nwatched].key, sizeof watched[nwatched].key, "%s", k); watched[nwatched].secs = sec; watched[nwatched].last = last; nwatched++;
      }
    }
    fclose(f);
  }
  path(p, sizeof p, "recent.txt");
  f = fopen(p, "r");
  if (f) { while (nrecent < 10 && fgets(line, sizeof line, f)) { line[strcspn(line, "\r\n")] = 0; if (line[0]) snprintf(recent[nrecent++], 64, "%s", line); } fclose(f); }
}

void watch_add(const char *key, double seconds) {
  long now = time(NULL);
  int i = 0; while (i < nwatched && strcmp(watched[i].key, key)) i++;
  if (i == nwatched) { watched = realloc(watched, (nwatched + 1) * sizeof *watched); snprintf(watched[i].key, sizeof watched[i].key, "%s", key); watched[i].secs = 0; watched[i].last = now; nwatched++; }
  watched[i].secs = faded(&watched[i], now) + seconds;   // fade what was there, then add
  watched[i].last = now;
  // recent: move to the front
  int r = 0; while (r < nrecent && strcmp(recent[r], key)) r++;
  if (r == nrecent && nrecent < 10) nrecent++;
  if (r == nrecent) r = nrecent - 1;
  memmove(recent[1], recent[0], r * sizeof recent[0]);
  snprintf(recent[0], sizeof recent[0], "%s", key);
  watch_save();
}

double watch_score(const char *key) {
  for (int i = 0; i < nwatched; i++) if (!strcmp(watched[i].key, key)) return faded(&watched[i], time(NULL));
  return 0;
}
int recent_count(void) { return nrecent; }
const char *recent_key(int i) { return i >= 0 && i < nrecent ? recent[i] : ""; }
int was_suggested(const char *key) { return set_find(&suggested, key) >= 0; }
void mark_suggested(const char *key) { if (!was_suggested(key)) set_toggle(&suggested, key); }

void store_init(const char *dir) {
  snprintf(data_dir, sizeof data_dir, "%s", dir);
  mkdir(data_dir, 0755);
  char p[600]; path(p, sizeof p, "cache"); mkdir(p, 0755);
  set_load(&favs); set_load(&hidden); set_load(&dead); set_load(&suggested);
  watch_load();
}

void settings_defaults(Settings *s) {
  memset(s, 0, sizeof *s);
  snprintf(s->languages, sizeof s->languages, "eng");
  s->genres = (1u << G_COUNT) - 1;
  s->genres &= ~((1u << G_RELIGIOUS) | (1u << G_SHOP) | (1u << G_LEGISLATIVE) | (1u << G_ADULT));
  s->max_height = 720;
  s->hwdec = 1;
}

void settings_load(Settings *s) {
  settings_defaults(s);
  char p[600]; path(p, sizeof p, "settings.ini");
  FILE *f = fopen(p, "r"); if (!f) return;
  char line[1200];
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    char *eq = strchr(line, '='); if (!eq) continue;
    *eq = 0; const char *k = line, *v = eq + 1;
    if (!strcmp(k, "languages")) snprintf(s->languages, sizeof s->languages, "%s", v);
    else if (!strcmp(k, "countries")) snprintf(s->countries, sizeof s->countries, "%s", v);
    else if (!strcmp(k, "genres")) s->genres = (unsigned)strtoul(v, NULL, 16);
    else if (!strcmp(k, "adult")) s->adult = atoi(v);
    else if (!strcmp(k, "max_height")) s->max_height = atoi(v);
    else if (!strcmp(k, "overlay")) s->overlay = atoi(v);
    else if (!strcmp(k, "theme")) s->theme = atoi(v);
    else if (!strcmp(k, "plain_tuning")) s->plain_tuning = atoi(v);
    else if (!strcmp(k, "hwdec")) s->hwdec = atoi(v);
    else if (!strcmp(k, "autocrop")) s->autocrop = atoi(v);
    else if (!strcmp(k, "guide_favs")) s->guide_favs = atoi(v);
    else if (!strcmp(k, "mine_az")) s->mine_az = atoi(v);
    else if (!strcmp(k, "suggest_favs")) s->suggest_favs = atoi(v);
    else if (!strcmp(k, "free_off")) s->free_off = atoi(v);
    else if (!strcmp(k, "mine_off")) s->mine_off = atoi(v);
    else if (!strcmp(k, "pin")) snprintf(s->pin, sizeof s->pin, "%s", v);
    else if (!strcmp(k, "last_channel")) snprintf(s->last_channel, sizeof s->last_channel, "%s", v);
    else if (!strcmp(k, "setup_done")) s->setup_done = atoi(v);
    else if (!strcmp(k, "custom_m3u")) snprintf(s->custom_m3u, sizeof s->custom_m3u, "%s", v);
    else if (!strcmp(k, "custom_xmltv")) snprintf(s->custom_xmltv, sizeof s->custom_xmltv, "%s", v);
  }
  fclose(f);
}

void settings_save(const Settings *s) {
  char p[600]; path(p, sizeof p, "settings.ini");
  FILE *f = fopen(p, "w"); if (!f) return;
  fprintf(f, "languages=%s\ncountries=%s\ngenres=%x\nadult=%d\nmax_height=%d\noverlay=%d\ntheme=%d\nplain_tuning=%d\nhwdec=%d\nautocrop=%d\nguide_favs=%d\nmine_az=%d\nsuggest_favs=%d\nfree_off=%d\nmine_off=%d\npin=%s\nlast_channel=%s\nsetup_done=%d\ncustom_m3u=%s\ncustom_xmltv=%s\n",
          s->languages, s->countries, s->genres, s->adult, s->max_height, s->overlay, s->theme, s->plain_tuning, s->hwdec, s->autocrop, s->guide_favs, s->mine_az, s->suggest_favs, s->free_off, s->mine_off, s->pin, s->last_channel, s->setup_done, s->custom_m3u, s->custom_xmltv);
  fclose(f);
}

int list_has(const char *csv, const char *item) {
  size_t n = strlen(item);
  for (const char *p = csv; (p = strstr(p, item)); p += n)
    if ((p == csv || p[-1] == ',') && (p[n] == 0 || p[n] == ',')) return 1;
  return 0;
}

void list_toggle(char *csv, size_t size, const char *item) {
  char out[512] = ""; int found = 0;
  char tmp[512]; snprintf(tmp, sizeof tmp, "%s", csv);
  for (char *t = strtok(tmp, ","); t; t = strtok(NULL, ",")) {
    if (!strcmp(t, item)) { found = 1; continue; }
    if (out[0]) strncat(out, ",", sizeof out - strlen(out) - 1);
    strncat(out, t, sizeof out - strlen(out) - 1);
  }
  if (!found) { if (out[0]) strncat(out, ",", sizeof out - strlen(out) - 1); strncat(out, item, sizeof out - strlen(out) - 1); }
  snprintf(csv, size, "%s", out);
}

int is_fav(const char *key) { return set_find(&favs, key) >= 0; }
void toggle_fav(const char *key) { set_toggle(&favs, key); }
int is_hidden(const char *key) { return set_find(&hidden, key) >= 0; }
void toggle_hidden(const char *key) { set_toggle(&hidden, key); }
int fav_count(void) { return favs.n; }
void unhide_all(void) { hidden.n = 0; set_save(&hidden); dead.n = 0; set_save(&dead); }

int is_dead(const char *key) {
  int i = set_find(&dead, key);
  return i >= 0 && time(NULL) - dead.v[i].when < 7 * 24 * 3600;
}

void mark_dead(const char *key) {
  int i = set_find(&dead, key);
  if (i < 0) { dead.v = realloc(dead.v, (dead.n + 1) * sizeof *dead.v); i = dead.n++; snprintf(dead.v[i].key, sizeof dead.v[i].key, "%s", key); }
  dead.v[i].when = time(NULL);
  set_save(&dead);
}

// --- the audio track you chose per channel (audio.txt: key, language, position), found again by language first ------
typedef struct { char key[64]; char lang[8]; int pos; } AudioPref;
static AudioPref *aprefs; static int naprefs, aprefs_loaded;
static void aprefs_load(void) {
  if (aprefs_loaded) return;
  aprefs_loaded = 1;
  char p[600]; path(p, sizeof p, "audio.txt");
  FILE *f = fopen(p, "r"); if (!f) return;
  char line[160];
  while (fgets(line, sizeof line, f)) {
    AudioPref a = {0};
    if (sscanf(line, "%63s %7s %d", a.key, a.lang, &a.pos) == 3) {
      if (!strcmp(a.lang, "-")) a.lang[0] = 0;
      aprefs = realloc(aprefs, (naprefs + 1) * sizeof *aprefs); aprefs[naprefs++] = a;
    }
  }
  fclose(f);
}
int audio_pref_get(const char *key, char *lang, size_t n) {
  aprefs_load();
  for (int i = 0; i < naprefs; i++) if (!strcmp(aprefs[i].key, key)) { snprintf(lang, n, "%s", aprefs[i].lang); return aprefs[i].pos; }
  if (n) lang[0] = 0;
  return -1;
}
void audio_pref_set(const char *key, const char *lang, int pos) {
  aprefs_load();
  int i = 0; while (i < naprefs && strcmp(aprefs[i].key, key)) i++;
  if (i == naprefs) { aprefs = realloc(aprefs, (naprefs + 1) * sizeof *aprefs); naprefs++; snprintf(aprefs[i].key, sizeof aprefs[i].key, "%s", key); }
  snprintf(aprefs[i].lang, sizeof aprefs[i].lang, "%s", lang); aprefs[i].pos = pos;
  char p[600]; path(p, sizeof p, "audio.txt");
  FILE *f = fopen(p, "w"); if (!f) return;
  for (int k = 0; k < naprefs; k++) fprintf(f, "%s %s %d\n", aprefs[k].key, aprefs[k].lang[0] ? aprefs[k].lang : "-", aprefs[k].pos);
  fclose(f);
}

// --- the subtitles you chose per channel (subs.txt: key, then the language or name, or "-" for off) --------------
typedef struct { char key[64]; char lang[48]; } SubPref;
static SubPref *sprefs; static int nsprefs, sprefs_loaded;
static void sprefs_load(void) {
  if (sprefs_loaded) return;
  sprefs_loaded = 1;
  char p[600]; path(p, sizeof p, "subs.txt");
  FILE *f = fopen(p, "r"); if (!f) return;
  char line[160];
  while (fgets(line, sizeof line, f)) {
    SubPref a = {0};
    if (sscanf(line, "%63s %47[^\n]", a.key, a.lang) == 2) {
      if (!strcmp(a.lang, "-")) a.lang[0] = 0;
      sprefs = realloc(sprefs, (nsprefs + 1) * sizeof *sprefs); sprefs[nsprefs++] = a;
    }
  }
  fclose(f);
}
int sub_pref_get(const char *key, char *lang, size_t n) {
  sprefs_load();
  for (int i = 0; i < nsprefs; i++) if (!strcmp(sprefs[i].key, key)) { snprintf(lang, n, "%s", sprefs[i].lang); return 1; }
  if (n) lang[0] = 0;
  return 0;
}
void sub_pref_set(const char *key, const char *lang) {
  sprefs_load();
  int i = 0; while (i < nsprefs && strcmp(sprefs[i].key, key)) i++;
  if (i == nsprefs) { sprefs = realloc(sprefs, (nsprefs + 1) * sizeof *sprefs); nsprefs++; snprintf(sprefs[i].key, sizeof sprefs[i].key, "%s", key); }
  snprintf(sprefs[i].lang, sizeof sprefs[i].lang, "%s", lang);
  char p[600]; path(p, sizeof p, "subs.txt");
  FILE *f = fopen(p, "w"); if (!f) return;
  for (int k = 0; k < nsprefs; k++) fprintf(f, "%s %s\n", sprefs[k].key, sprefs[k].lang[0] ? sprefs[k].lang : "-");
  fclose(f);
}

// --- backup: the lists and the settings in one text file, a [file] line before each file's lines ------------------
static const char *BACKUP_FILES[] = { "settings.ini", "favourites.txt", "hidden.txt", "watched.txt", "recent.txt",
                                      "audio.txt", "subs.txt", "suggested.txt" };
#define NBACKUP (int)(sizeof BACKUP_FILES / sizeof BACKUP_FILES[0])

int store_backup(const char *file) {
  char tmp[600]; snprintf(tmp, sizeof tmp, "%s.new", file);
  FILE *out = fopen(tmp, "w"); if (!out) return -1;
  char when[32]; time_t t = time(NULL); strftime(when, sizeof when, "%Y-%m-%d %H:%M", localtime(&t));
  fprintf(out, "# Tuner backup, %s: favourites, hidden channels, what you watched, audio and subtitle choices and\n"
               "# settings. Settings > Restore from SD card reads it back, also on another card or device.\n", when);
  for (int i = 0; i < NBACKUP; i++) {
    char p[600]; path(p, sizeof p, BACKUP_FILES[i]);
    FILE *f = fopen(p, "r"); if (!f) continue;
    fprintf(out, "[%s]\n", BACKUP_FILES[i]);
    char line[2048];
    while (fgets(line, sizeof line, f)) { if (line[0] == '[') continue; fputs(line, out); if (!strchr(line, '\n')) fputc('\n', out); }
    fclose(f);
  }
  int bad = ferror(out); bad |= fclose(out) != 0;
  if (bad || rename(tmp, file) != 0) { remove(tmp); return -1; }
  return 0;
}

static void set_reload(KeySet *s) { free(s->v); s->v = NULL; s->n = 0; set_load(s); }

int store_restore(const char *file) {
  FILE *in = fopen(file, "r"); if (!in) return -1;
  FILE *out = NULL; int files = 0;
  char line[2048];
  while (fgets(line, sizeof line, in)) {
    if (line[0] == '[') {   // the next file: one of ours, else skipped
      char name[64] = ""; sscanf(line, "[%63[^]]]", name);
      if (out) { fclose(out); out = NULL; }
      for (int i = 0; i < NBACKUP; i++) if (!strcmp(name, BACKUP_FILES[i])) {
        char p[600]; path(p, sizeof p, name);
        if ((out = fopen(p, "w"))) files++;
      }
      continue;
    }
    if (out && line[0] != '#') fputs(line, out);
  }
  if (out) fclose(out);
  fclose(in);
  if (!files) return -1;
  // everything read again from the files just written
  set_reload(&favs); set_reload(&hidden); set_reload(&suggested);
  free(watched); watched = NULL; nwatched = 0; nrecent = 0; watch_load();
  free(aprefs); aprefs = NULL; naprefs = aprefs_loaded = 0;
  free(sprefs); sprefs = NULL; nsprefs = sprefs_loaded = 0;
  return 0;
}
