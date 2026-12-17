#pragma once

#include <stdint.h>

void dashboardDraw();

void dashboardHandleTouch(int16_t x, int16_t y);

/* Recalculates the selected target's azimuth and altitude once a second and shows them.
   Shows --.- until the clock is set. Call from the GUI's live data poll. */
void dashboardUpdateLiveData(bool redraw);

/* Shows a short message in place of the camera status for a few seconds. */
void dashboardShowNotice(const char *message);

/* Clears the notice once it has expired. Call from the GUI loop. */
void dashboardUpdate();
