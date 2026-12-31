// What Tuner costs: its own CPU time (100 % = one core busy), the main thread's part of it (drawing), the whole
// device's load, the average CPU clock, the governor and the temperature. Numbers only, never what is being watched.
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "perf.h"

int old_way(const char *what) { const char *e = getenv("TUNER_OLD"); return e && strstr(e, what) != NULL; }

static double secs(clockid_t c) { struct timespec t; return clock_gettime(c, &t) == 0 ? t.tv_sec + t.tv_nsec / 1e9 : 0; }

static int device_cpu(void) {   // % of all cores since the last call, -1 the first time
  static unsigned long long pbusy, ptotal;
  unsigned long long v[8] = {0}, total = 0; int r = -1;
  FILE *f = fopen("/proc/stat", "r"); if (!f) return -1;
  int n = fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]);
  fclose(f);
  if (n < 4) return -1;
  for (int i = 0; i < 8; i++) total += v[i];
  unsigned long long busy = total - v[3] - v[4];
  if (ptotal && total > ptotal) r = (int)((busy - pbusy) * 100 / (total - ptotal));
  pbusy = busy; ptotal = total;
  return r;
}

#define CPUFREQ "/sys/devices/system/cpu/cpu0/cpufreq/"
static int read_int(const char *path) { FILE *f = fopen(path, "r"); int v = -1; if (f) { if (fscanf(f, "%d", &v) != 1) v = -1; fclose(f); } return v; }
static int avg_mhz(void) {   // the average clock since the last call (else the clock right now), -1 unknown
  static double pk, pt; static int seen;
  FILE *f = fopen(CPUFREQ "stats/time_in_state", "r");
  if (f) {
    unsigned long long khz, ticks; double k = 0, t = 0; int r = -1;
    while (fscanf(f, "%llu %llu", &khz, &ticks) == 2) { k += (double)khz * ticks; t += ticks; }
    fclose(f);
    if (seen && t > pt) r = (int)((k - pk) / (t - pt) / 1000);
    pk = k; pt = t; seen = 1;
    if (r > 0) return r;
  }
  int now = read_int(CPUFREQ "scaling_cur_freq");
  return now > 0 ? now / 1000 : -1;
}

void perf_tick(const char *where, int drew) {
  static Uint32 at; static double cpu, main_cpu; static int draws, passes; static char was[24];
  draws += drew; passes++;
  Uint32 now = SDL_GetTicks();
  int moved = strcmp(was, where) != 0;   // another screen: count from here, so a line is about one thing
  if (at && !moved && now - at < 5000) return;
  double c = secs(CLOCK_PROCESS_CPUTIME_ID), m = secs(CLOCK_THREAD_CPUTIME_ID), sec = (now - at) / 1000.0;
  int dev = device_cpu(), mhz = avg_mhz();
  if (at && !moved) {
    char gov[24] = "-"; FILE *f = fopen(CPUFREQ "scaling_governor", "r"); if (f) { if (fscanf(f, "%23s", gov) != 1) strcpy(gov, "-"); fclose(f); }
    int temp = read_int("/sys/class/thermal/thermal_zone0/temp"); if (temp > 1000) temp /= 1000;
    fprintf(stderr, "perf %s: cpu %.0f%% of a core (main thread %.0f%%), device %d%%, %d MHz %s, %d C, %.0f draws/s, %.0f passes/s\n",
            where, (c - cpu) * 100 / sec, (m - main_cpu) * 100 / sec, dev, mhz, gov, temp, draws / sec, passes / sec);
  }
  snprintf(was, sizeof was, "%s", where);
  at = now; cpu = c; main_cpu = m; draws = passes = 0;
}
