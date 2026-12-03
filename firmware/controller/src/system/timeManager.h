#pragma once
#include <time.h>

/* Applies the local time zone. Call once from setup(). */
void timeBegin();

/* Starts internet time sync once Wi-Fi is connected. Call from loop(). */
void timeUpdate();

/* Fills `local` with the local time. Returns false until the clock has been set. */
bool timeGetLocal(struct tm &local);

/* Fills `utc` with the current Unix time. Returns false until the clock has been set. */
bool timeGetUtc(time_t &utc);
