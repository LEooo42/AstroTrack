#pragma once
#include <stdint.h>

/* Draws the page: one live sky table with the solar system bodies and famous stars, galaxies and black holes */
void astronomyTestPageDraw();

/* Recalculates every sky position once a second. Shows a waiting message until the clock is set */
void astronomyTestPageUpdate(bool redraw);

/* Handles touch events on the astronomy test page */
void astronomyTestPageHandleTouch(int16_t x, int16_t y);
