#include "dashboard.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "calibrationPage.h"
#include "../gui.h"
#include "../theme.h"
#include "../../astronomy/skyTargets.h"
#include "../../system/config.h"
#include "../../system/timeManager.h"

constexpr unsigned long NOTICE_DURATION_MS = 2500;

constexpr Rect cameraPanel = {0, 78, SCREEN_WIDTH, 122};
constexpr Rect cameraStatus = {4, 179, SCREEN_WIDTH - 8, 17};
constexpr Rect targetButton = {8, 50, 148, 24};
constexpr Rect infoButton = {8, 206, 96, 27};
constexpr Rect gotoButton = {112, 206, 96, 27};
constexpr Rect captureButton = {216, 206, 96, 27};
constexpr Rect calibrateButton = {249, 21, 63, 25};
constexpr Rect targetHit = targetButton;
constexpr Rect infoHit = {0, 202, 108, 38};
constexpr Rect gotoHit = {108, 202, 104, 38};
constexpr Rect captureHit = {212, 202, 108, 38};
constexpr Rect calibrateHit = {232, STATUS_BAR_HEIGHT, 88, 32};

/* Live azimuth and altitude of the selected target, on the same line as the target button.
   Each value is 5 characters wide, such as "359.9" or "+89.9". */
constexpr int16_t POSITION_Y = 58;
constexpr int16_t AZIMUTH_LABEL_X = 166;
constexpr int16_t AZIMUTH_VALUE_X = AZIMUTH_LABEL_X + 3 * 6;
constexpr int16_t ALTITUDE_LABEL_X = 244;
constexpr int16_t ALTITUDE_VALUE_X = ALTITUDE_LABEL_X + 4 * 6;
constexpr int16_t POSITION_VALUE_WIDTH = 5 * 6;

/* Target menu: a grid that opens over the camera view, with the solar system bodies
   in one section and the star catalog objects in a second section below it */
constexpr int16_t MENU_X = 8;
constexpr int16_t MENU_Y = 78;
constexpr int16_t MENU_WIDTH = 304;
constexpr int16_t MENU_PADDING = 6;
constexpr int16_t MENU_GAP = 4;
constexpr int16_t MENU_CELL_HEIGHT = 26;
constexpr int16_t MENU_HEADING_HEIGHT = 12;
constexpr uint8_t SOLAR_SYSTEM_COLUMNS = 3;
constexpr uint8_t DEEP_SKY_COLUMNS = 4;

/* Rows needed to hold "count" cells in "columns" columns */
constexpr int16_t gridRows(uint8_t count, uint8_t columns)
{
  return (count + columns - 1) / columns;
}

constexpr int16_t SOLAR_SYSTEM_HEADING_Y = MENU_Y + MENU_PADDING;
constexpr int16_t SOLAR_SYSTEM_GRID_Y = SOLAR_SYSTEM_HEADING_Y + MENU_HEADING_HEIGHT;
constexpr int16_t DEEP_SKY_HEADING_Y = SOLAR_SYSTEM_GRID_Y + gridRows(SKY_BODY_COUNT, SOLAR_SYSTEM_COLUMNS) * (MENU_CELL_HEIGHT + MENU_GAP) + 2;
constexpr int16_t DEEP_SKY_GRID_Y = DEEP_SKY_HEADING_Y + MENU_HEADING_HEIGHT;
constexpr int16_t MENU_BOTTOM = DEEP_SKY_GRID_Y + gridRows(STAR_CATALOG_COUNT, DEEP_SKY_COLUMNS) * (MENU_CELL_HEIGHT + MENU_GAP) - MENU_GAP + MENU_PADDING;
static_assert(MENU_BOTTOM <= SCREEN_HEIGHT, "Every target must fit in the target menu");
constexpr Rect targetMenu = {MENU_X, MENU_Y, MENU_WIDTH, MENU_BOTTOM - MENU_Y};

static uint8_t selectedTarget = static_cast<uint8_t>(SkyBody::Moon);
static const ObserverSite site = {SITE_LATITUDE, SITE_LONGITUDE, SITE_ELEVATION};
static time_t lastPositionTime = 0;
static char lastPositionText[20] = "";
static bool targetDropdownOpen = false;
static const char *notice = nullptr;
static unsigned long noticeStarted = 0;

/*
Function to find one cell of a grid in the target menu
Parameters:
- top: The y-coordinate of the grid's first row
- columns: How many cells fit side by side
- index: The cell's place in the grid, filled left to right and then top to bottom
Returns:
- The cell's rectangle on screen
*/
static Rect menuGridCell(int16_t top, uint8_t columns, uint8_t index)
{
  // Each column gets an equal share of the width, gap included. Working out both edges this way
  // spreads the leftover pixels across the columns, so the last cell ends exactly at the padding.
  const int16_t left = MENU_X + MENU_PADDING;
  const int16_t span = MENU_WIDTH - 2 * MENU_PADDING + MENU_GAP;
  const uint8_t column = index % columns;
  const int16_t x = left + column * span / columns;
  const int16_t right = left + (column + 1) * span / columns - MENU_GAP;
  const int16_t y = top + (index / columns) * (MENU_CELL_HEIGHT + MENU_GAP);
  return {x, y, static_cast<int16_t>(right - x), MENU_CELL_HEIGHT};
}

/*
Function to find a target's cell in the target menu
Parameters:
- target: The target's number, from 0 up to SKY_TARGET_COUNT - 1
Returns:
- The cell's rectangle on screen
*/
static Rect targetCell(uint8_t target)
{
  if (skyTargetInSolarSystem(target))
  {
    return menuGridCell(SOLAR_SYSTEM_GRID_Y, SOLAR_SYSTEM_COLUMNS, target);
  }
  return menuGridCell(DEEP_SKY_GRID_Y, DEEP_SKY_COLUMNS, target - SKY_BODY_COUNT);
}

/*
Function to draw the target menu over the camera view, with the selected target highlighted
Parameters:
- None
Returns:
- None
*/
static void drawTargetMenu()
{
  lcd.fillRect(targetMenu.x, targetMenu.y, targetMenu.width, targetMenu.height, COLOR_BG);
  lcd.drawRect(targetMenu.x, targetMenu.y, targetMenu.width - 1, targetMenu.height - 1, COLOR_BORDER);
  drawText(MENU_X + MENU_PADDING, SOLAR_SYSTEM_HEADING_Y, "SOLAR SYSTEM", 1, COLOR_MUTED);
  drawText(MENU_X + MENU_PADDING, DEEP_SKY_HEADING_Y, "STARS, GALAXIES & BLACK HOLES", 1, COLOR_MUTED);
  for (uint8_t i = 0; i < SKY_TARGET_COUNT; ++i)
  {
    drawButton(targetCell(i), skyTargetName(i), i == selectedTarget ? COLOR_PANEL_SELECTED : COLOR_PANEL);
  }
}

static void drawCameraStatus()
{
  if (currentPage() != Page::Dashboard || targetDropdownOpen)
  {
    return;
  }

  lcd.fillRect(cameraStatus.x, cameraStatus.y, cameraStatus.width, cameraStatus.height, COLOR_PANEL);
  const char *label = notice ? notice : "CAMERA OFFLINE";
  const int16_t labelWidth = static_cast<int16_t>(strlen(label) * 6);
  drawText(cameraStatus.x + (cameraStatus.width - labelWidth) / 2, cameraStatus.y + 4, label, 1, notice ? COLOR_ACCENT : COLOR_MUTED);
}

/*
Function to draw the selected target's azimuth and altitude. Only redraws when the shown values change.
Parameters:
- position: The target's position, or nullptr to show --.- while it is unknown
Returns:
- None
*/
static void drawTargetPosition(const HorizontalPosition *position)
{
  char azimuth[8] = " --.-";
  char altitude[8] = " --.-";
  const bool visible = position && position->altitude > 0;
  if (position)
  {
    snprintf(azimuth, sizeof(azimuth), "%5.1f", position->azimuth);
    snprintf(altitude, sizeof(altitude), "%+5.1f", position->altitude);
  }

  /* Positions move slowly, so the values are usually unchanged from one second to the next */
  char text[sizeof(lastPositionText)];
  snprintf(text, sizeof(text), "%s %s %d", azimuth, altitude, visible);
  if (strcmp(text, lastPositionText) == 0)
  {
    return;
  }
  memcpy(lastPositionText, text, sizeof(text));

  // Altitude is green while the target is above the horizon, as on the astronomy test page.
  lcd.fillRect(AZIMUTH_VALUE_X, POSITION_Y, POSITION_VALUE_WIDTH, 8, COLOR_BG);
  lcd.fillRect(ALTITUDE_VALUE_X, POSITION_Y, POSITION_VALUE_WIDTH, 8, COLOR_BG);
  drawText(AZIMUTH_VALUE_X, POSITION_Y, azimuth, 1, position ? COLOR_TEXT : COLOR_MUTED);
  drawText(ALTITUDE_VALUE_X, POSITION_Y, altitude, 1, visible ? COLOR_SUCCESS : COLOR_MUTED);
}

void dashboardUpdateLiveData(bool redraw)
{
  if (redraw)
  {
    lastPositionTime = 0;
    lastPositionText[0] = '\0';
  }

  time_t utc;
  if (!timeGetUtc(utc))
  {
    drawTargetPosition(nullptr);
    return;
  }
  if (utc == lastPositionTime)
  {
    return;
  }
  lastPositionTime = utc;

  HorizontalPosition position;
  const bool calculated = skyTargetGetPosition(selectedTarget, utc, site, position);
  drawTargetPosition(calculated ? &position : nullptr);
}

void dashboardShowNotice(const char *message)
{
  notice = message;
  noticeStarted = millis();
  drawCameraStatus();
}

void dashboardUpdate()
{
  if (notice && millis() - noticeStarted >= NOTICE_DURATION_MS)
  {
    notice = nullptr;
    drawCameraStatus();
  }
}

void dashboardDraw()
{
  lcd.fillScreen(COLOR_BG);
  drawText(8, 25, "ASTROTRACK", 2, COLOR_ACCENT);
  drawButton(calibrateButton, "CAL", COLOR_PANEL_SELECTED, 2);
  lcd.drawHLine(8, 48, 304, COLOR_BORDER);

  drawPanel(cameraPanel);
  const int16_t centerX = cameraPanel.x + cameraPanel.width / 2;
  const int16_t centerY = cameraPanel.y + cameraPanel.height / 2;
  lcd.drawHLine(centerX - 17, centerY, 35, COLOR_MUTED);
  lcd.drawVLine(centerX, centerY - 17, 35, COLOR_MUTED);
  drawCameraStatus();

  drawPanel(targetButton);
  drawText(14, 58, "TARGET", 1, COLOR_MUTED);
  drawText(56, 58, skyTargetName(selectedTarget), 1, COLOR_TEXT);
  drawText(142, 58, targetDropdownOpen ? "^" : "v", 1, COLOR_ACCENT);
  drawText(AZIMUTH_LABEL_X, POSITION_Y, "AZ", 1, COLOR_MUTED);
  drawText(ALTITUDE_LABEL_X, POSITION_Y, "ALT", 1, COLOR_MUTED);
  // The open target menu covers the bottom buttons, so they are only drawn while it is closed.
  if (targetDropdownOpen)
  {
    drawTargetMenu();
  }
  else
  {
    drawButton(infoButton, "INFO", COLOR_PANEL, 2);
    drawButton(gotoButton, "GOTO", COLOR_PANEL, 2);
    drawButton(captureButton, "CAPTURE", COLOR_PANEL_SELECTED, 2);
  }
}

void dashboardHandleTouch(int16_t x, int16_t y)
{
  // Consume dismissal touches so underlying actions cannot fire accidentally.
  if (targetDropdownOpen)
  {
    for (uint8_t i = 0; i < SKY_TARGET_COUNT; ++i)
    {
      if (targetCell(i).contains(x, y))
      {
        selectedTarget = i;
        Serial.print("Selected target: ");
        Serial.println(skyTargetName(selectedTarget));
        dashboardShowNotice("TARGET SELECTED");
        break;
      }
    }
    targetDropdownOpen = false;
    redrawPage();
    return;
  }

  if (calibrateHit.contains(x, y))
  {
    notice = nullptr;
    calibrationPageStart();
  }
  else if (targetHit.contains(x, y))
  {
    targetDropdownOpen = true;
    redrawPage();
  }
  else if (infoHit.contains(x, y))
  {
    showPage(Page::Info);
  }
  else if (gotoHit.contains(x, y))
  {
    Serial.print("GOTO requested for ");
    Serial.println(skyTargetName(selectedTarget));
    dashboardShowNotice("MOTION NOT CONNECTED");
  }
  else if (captureHit.contains(x, y))
  {
    Serial.println("CAPTURE requested; camera/SD not connected");
    dashboardShowNotice("CAMERA NOT CONNECTED");
  }
}
