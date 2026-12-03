#pragma once

#include <stdint.h>

#include "../third_party/TFT9341Touch/TFT9341Touch.h"

enum class Page { Calibration, Dashboard, Info, AstronomyTest };

struct Rect
{
  int16_t x, y, width, height;

  bool contains(int16_t px, int16_t py) const
  {
    return px >= x && px < x + width && py >= y && py < y + height;
  }
};

extern tft9341touch lcd;

/* Call once from setup(). */
void guiBegin();

/* Starts the display once the screen is released, then handles touches and live readouts. Call from loop(). */
void guiUpdate();

Page currentPage();
void showPage(Page page);
void redrawPage();

void drawText(int16_t x, int16_t y, const char *message, uint8_t scale, uint16_t color);
void drawButton(const Rect &rect, const char *label, uint16_t fill, uint8_t scale = 1);
void drawPanel(const Rect &rect);
