// What Tuner costs: a "perf" line in the log every 5 s, to compare builds and settings on the device.
#pragma once
void perf_tick(const char *where, int drew);   // every pass of the main loop: what's on screen, and whether it was drawn
// For comparing on the device: TUNER_OLD="redraw colour" in the environment brings back how those were done before.
int old_way(const char *what);
