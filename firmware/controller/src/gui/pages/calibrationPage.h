#pragma once

#include "../touchInput.h"

/* Restarts touch calibration from the first corner and shows the calibration page. */
void calibrationPageStart();

void calibrationPageDraw();

/* Records one corner. After the last one, saves the calibration and opens the dashboard. */
void calibrationPageHandleTouch(const TouchPoint &point);
