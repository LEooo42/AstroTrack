#pragma once
#include <stdint.h>
#include "theme.h"

/* A raw reading from the touch controller, 0 to 4095 on each axis */
struct TouchPoint
{
  uint16_t x, y;
};

constexpr uint8_t CAL_POINT_COUNT = 4;
struct TouchCalibration
{
  TouchPoint corners[CAL_POINT_COUNT];
};

/* Where the calibration crosses are drawn: top-left, top-right, bottom-right, bottom-left */
constexpr int16_t CAL_INSET = 20;
constexpr TouchPoint calibrationTargets[CAL_POINT_COUNT] = {
  {CAL_INSET, CAL_INSET},
  {SCREEN_WIDTH - 1 - CAL_INSET, CAL_INSET},
  {SCREEN_WIDTH - 1 - CAL_INSET, SCREEN_HEIGHT - 1 - CAL_INSET},
  {CAL_INSET, SCREEN_HEIGHT - 1 - CAL_INSET}
};

/* Returns true once for each new, steady press, with its raw coordinates. */
bool touchReadPress(TouchPoint &raw);

/* Converts a raw point to screen pixels. Returns false for presses well outside the screen. */
bool touchToScreen(const TouchPoint &raw, int16_t &x, int16_t &y);

/* Loads the saved calibration. Returns false when the screen still needs calibrating. */
bool touchLoadCalibration();

/* Starts using `calibration`. Returns false if its four corners do not fit together. */
bool touchApplyCalibration(const TouchCalibration &calibration);

bool touchSaveCalibration(const TouchCalibration &calibration);
