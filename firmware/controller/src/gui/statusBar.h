#pragma once

#include <time.h>

/* Draws the clock and Wi-Fi icon along the top of the screen. `clock` is null while
   the time is unknown. Only changed parts are redrawn unless `redraw` is set. */
void statusBarUpdate(const struct tm *clock, bool connected, bool redraw);
