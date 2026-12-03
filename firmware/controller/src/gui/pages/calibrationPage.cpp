#include "calibrationPage.h"

#include "dashboard.h"
#include "../gui.h"
#include "../theme.h"

static TouchCalibration pendingCalibration = {};
static uint8_t nextCalibrationPoint = 0;

void calibrationPageStart()
{
  nextCalibrationPoint = 0;
  showPage(Page::Calibration);
}

void calibrationPageDraw()
{
  lcd.fillScreen(COLOR_BG);

  drawText(109, 88, "TOUCH CALIBRATION", 1, COLOR_TEXT);
  drawText(82, 109, "Tap the center of the cross", 1, COLOR_MUTED);
  char progress[] = "1 / 4";
  progress[0] += nextCalibrationPoint;
  drawText(145, 130, progress, 1, COLOR_ACCENT);

  const TouchPoint &point = calibrationTargets[nextCalibrationPoint];
  lcd.drawCircle(point.x, point.y, 7, COLOR_ACCENT);
  lcd.drawHLine(point.x - 10, point.y, 21, COLOR_ACCENT);
  lcd.drawVLine(point.x, point.y - 10, 21, COLOR_ACCENT);
}

void calibrationPageHandleTouch(const TouchPoint &point)
{
  pendingCalibration.corners[nextCalibrationPoint++] = point;
  if (nextCalibrationPoint < CAL_POINT_COUNT)
  {
    redrawPage();
    return;
  }

  nextCalibrationPoint = 0;
  if (!touchApplyCalibration(pendingCalibration))
  {
    redrawPage();
    drawText(73, 157, "Try again. Aim at the center.", 1, COLOR_ACCENT);
    return;
  }

  const bool saved = touchSaveCalibration(pendingCalibration);
  // Set the notice first so the dashboard is drawn with it.
  dashboardShowNotice(saved ? "TOUCH CALIBRATION SAVED" : "TOUCH CALIBRATION NOT SAVED");
  showPage(Page::Dashboard);
}
