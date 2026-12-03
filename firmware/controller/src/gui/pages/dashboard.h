#pragma once

#include <stdint.h>

void dashboardDraw();

void dashboardHandleTouch(int16_t x, int16_t y);

/* Shows a short message in place of the camera status for a few seconds. */
void dashboardShowNotice(const char *message);

/* Clears the notice once it has expired. Call from the GUI loop. */
void dashboardUpdate();
