#pragma once
#include <stdint.h>

/* Draws the page and runs the Astronomy Engine reference checks on the device */
void astronomyTestPageDraw();

/* Recalculates the live sky positions once a second. Shows a waiting message until the clock is set */
void astronomyTestPageUpdate(bool redraw);

/* Handles touch events on the astronomy test page */
void astronomyTestPageHandleTouch(int16_t x, int16_t y);
