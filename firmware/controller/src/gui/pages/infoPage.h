#pragma once

#include <stdint.h>
#include <time.h>

void infoPageDraw();

/* Refreshes the clock, date and Wi-Fi details. `clock` is null while the time is unknown. */
void infoPageUpdate(const struct tm *clock, bool connected, bool redraw);

void infoPageHandleTouch(int16_t x, int16_t y);
