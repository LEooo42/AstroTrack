#include "astronomyTestPage.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../gui.h"
#include "../theme.h"
#include "../../astronomy/astronomyEngine.h"
#include "../../astronomy/astronomySelfTest.h"
#include "../../system/config.h"
#include "../../system/timeManager.h"

/* UI elements settings */
constexpr Rect backButton = {8, 21, 47, 25};
constexpr Rect backHit = {0, STATUS_BAR_HEIGHT, 62, 32};
constexpr Rect checksPanel = {8, 52, 304, 86};
constexpr Rect skyPanel = {8, 142, 304, 92};
constexpr int16_t CHAR_WIDTH = 6;
constexpr int16_t TEXT_HEIGHT = 8;
constexpr int16_t ROW_HEIGHT = 12;
constexpr int16_t LEFT_X = 16;
constexpr int16_t RIGHT_X = 300;

/* Reference checks panel */
constexpr int16_t CHECKS_HEADER_Y = 58;
constexpr int16_t CHECKS_ROW_Y = 72;
constexpr int16_t RESULT_X = 124;
constexpr int16_t VERDICT_X = 272;

/* Live sky panel */
constexpr int16_t SKY_HEADER_Y = 148;
constexpr int16_t SKY_ROW_Y = 162;
constexpr int16_t AZIMUTH_X = 96;
constexpr int16_t ALTITUDE_X = 150;
constexpr int16_t HORIZON_X = 196;
constexpr int16_t SIDEBAR_X = 244;
constexpr int16_t SKY_TABLE_WIDTH = SIDEBAR_X - 8 - LEFT_X;

/* Sky bodies */
constexpr SkyBody skyBodies[] = {SkyBody::Sun, SkyBody::Moon, SkyBody::Mars, SkyBody::Jupiter, SkyBody::Saturn};
constexpr uint8_t SKY_BODY_COUNT = sizeof(skyBodies) / sizeof(skyBodies[0]);
static const ObserverSite site = {SITE_LATITUDE, SITE_LONGITUDE, SITE_ELEVATION};

/* Calculation state */
static bool clockKnown = false;
static time_t lastSkyTime = 0;
static char lastSkyRows[SKY_BODY_COUNT][16] = {};
static char lastCalcText[12] = "";

/*
Function to draw right-aligned text. The right edge of the text is at "right", and the top edge is at "y". The text is drawn in "color"
Parameters:
- right: The x-coordinate of the right edge of the text
- y: The y-coordinate of the top edge of the text
- text: The null-terminated string to be drawn
- color: The color of the text
Returns:
- None
*/
static void drawTextRight(int16_t right, int16_t y, const char *text, uint16_t color)
{
  drawText(right - static_cast<int16_t>(strlen(text)) * CHAR_WIDTH, y, text, 1, color);
}

/*
Function to draw the self-test results
Parameters:
- None
Returns:
- None
*/
static void drawSelfTest()
{
  /* Draw reference checks header */
  drawText(LEFT_X, CHECKS_HEADER_Y, "REFERENCE CHECKS", 1, COLOR_MUTED);
  drawTextRight(RIGHT_X, CHECKS_HEADER_Y, "RUNNING...", COLOR_MUTED);

  /* Run the self-test */
  AstronomySelfTest report;
  astronomyRunSelfTest(report);

  /* Display the test results */
  char summary[28];
  snprintf(summary, sizeof(summary), "%u/%u PASSED, %lu ms", static_cast<unsigned>(report.passedCount), static_cast<unsigned>(ASTRONOMY_CHECK_COUNT), report.durationMs);
  lcd.fillRect(RESULT_X, CHECKS_HEADER_Y, RIGHT_X - RESULT_X, TEXT_HEIGHT, COLOR_PANEL);
  drawTextRight(RIGHT_X, CHECKS_HEADER_Y, summary, report.passedCount == ASTRONOMY_CHECK_COUNT ? COLOR_SUCCESS : COLOR_ACCENT);

  /* Draw individual check results */
  for (uint8_t i = 0; i < ASTRONOMY_CHECK_COUNT; ++i)
  {
    const AstronomyCheck &check = report.checks[i];
    const int16_t y = CHECKS_ROW_Y + i * ROW_HEIGHT;
    drawText(LEFT_X, y, check.name, 1, COLOR_MUTED);
    drawText(RESULT_X, y, check.result, 1, COLOR_TEXT);
    drawText(VERDICT_X, y, check.passed ? "PASS" : "FAIL", 1, check.passed ? COLOR_SUCCESS : COLOR_ACCENT);
  }
}

/*
Function to draw the sky frame, including column headings and site coordinates
Parameters:
- None
Returns:
- None
*/
static void drawSkyFrame()
{
  /* Draw sky frame headers */
  drawText(LEFT_X, SKY_HEADER_Y, "LIVE SKY", 1, COLOR_MUTED);
  drawText(AZIMUTH_X + 3 * CHAR_WIDTH, SKY_HEADER_Y, "AZ", 1, COLOR_MUTED);
  drawText(ALTITUDE_X + 2 * CHAR_WIDTH, SKY_HEADER_Y, "ALT", 1, COLOR_MUTED);
  drawText(SIDEBAR_X, SKY_HEADER_Y, "SITE", 1, COLOR_MUTED);

  /* Draw site coordinates */
  char coordinate[12];
  snprintf(coordinate, sizeof(coordinate), "%.3f%c", fabs(site.latitude), site.latitude >= 0 ? 'N' : 'S');
  drawText(SIDEBAR_X, SKY_ROW_Y, coordinate, 1, COLOR_TEXT);
  snprintf(coordinate, sizeof(coordinate), "%.3f%c", fabs(site.longitude), site.longitude >= 0 ? 'E' : 'W');
  drawText(SIDEBAR_X, SKY_ROW_Y + ROW_HEIGHT, coordinate, 1, COLOR_TEXT);
  drawText(SIDEBAR_X, SKY_ROW_Y + 3 * ROW_HEIGHT, "CALC", 1, COLOR_MUTED);
}

/*
Function to clear the sky table
Parameters:
- None
Returns:
- None
*/
static void clearSkyTable()
{ 
  /* Clear the sky table */
  lcd.fillRect(LEFT_X, SKY_ROW_Y, SKY_TABLE_WIDTH, SKY_BODY_COUNT * ROW_HEIGHT, COLOR_PANEL);
  for (auto &row : lastSkyRows)
  {
    row[0] = '\0';
  }
  lastCalcText[0] = '\0';
  lastSkyTime = 0;
}

/*
Function to draw a single row of the sky table, including azimuth, altitude, and visibility status
Parameters:
- index: The index of the sky body in the skyBodies array
- position: Pointer to the HorizontalPosition struct containing azimuth and altitude; if nullptr, the
Returns:
- None
*/
static void drawSkyRow(uint8_t index, const HorizontalPosition *position)
{
  /* Draw the sky row */
  char azimuth[8] = "  ---";
  char altitude[8] = "  ---";
  if (position)
  {
    snprintf(azimuth, sizeof(azimuth), "%5.1f", position->azimuth);
    snprintf(altitude, sizeof(altitude), "%+5.1f", position->altitude);
  }

  /* Positions move slowly, so most rows are unchanged from one second to the next */
  char row[sizeof(lastSkyRows[0])];
  snprintf(row, sizeof(row), "%s %s", azimuth, altitude);
  if (strcmp(row, lastSkyRows[index]) == 0)
  {
    return;
  }
  memcpy(lastSkyRows[index], row, sizeof(row));
  
  const int16_t y = SKY_ROW_Y + index * ROW_HEIGHT;
  lcd.fillRect(LEFT_X, y, SKY_TABLE_WIDTH, TEXT_HEIGHT, COLOR_PANEL);
  drawText(LEFT_X, y, astronomyBodyName(skyBodies[index]), 1, COLOR_TEXT);
  drawText(AZIMUTH_X, y, azimuth, 1, COLOR_TEXT);
  drawText(ALTITUDE_X, y, altitude, 1, COLOR_TEXT);
  if (position)
  {
    const bool visible = position->altitude > 0;
    drawText(HORIZON_X, y, visible ? "ABOVE" : "BELOW", 1, visible ? COLOR_SUCCESS : COLOR_MUTED);
  }
}

/*
Function to draw the astronomy test page, including the reference checks and live sky panels
Parameters:
- None
Returns:
- None
*/
void astronomyTestPageDraw()
{
  lcd.fillScreen(COLOR_BG);
  drawButton(backButton, "<", COLOR_PANEL, 2);
  drawText(68, 25, "ASTRO TEST", 2, COLOR_TEXT);
  drawText(212, 22, "ASTRONOMY ENGINE", 1, COLOR_MUTED);
  char version[20];
  snprintf(version, sizeof(version), "VERSION %s", ASTRONOMY_ENGINE_VERSION);
  drawText(212, 35, version, 1, COLOR_TEXT);
  lcd.drawHLine(8, 48, 304, COLOR_BORDER);

  drawPanel(checksPanel);
  drawPanel(skyPanel);
  drawSkyFrame();
  // The checks run on every visit, so the results on screen are always freshly calculated.
  drawSelfTest();
}

/*
Function to update the astronomy test page
Parameters:
- redraw: Whether to redraw the entire page
Returns:
- None
*/
void astronomyTestPageUpdate(bool redraw)
{
  time_t utc;
  const bool known = timeGetUtc(utc);
  if (redraw || known != clockKnown)
  {
    clearSkyTable();
    if (!known)
    {
      drawText(LEFT_X, SKY_ROW_Y + ROW_HEIGHT, "WAITING FOR THE CLOCK", 1, COLOR_TEXT);
      drawText(LEFT_X, SKY_ROW_Y + 2 * ROW_HEIGHT, "Connect Wi-Fi for NTP time", 1, COLOR_MUTED);
    }
    clockKnown = known;
  }
  if (!known || utc == lastSkyTime)
  {
    return;
  }
  lastSkyTime = utc;

  HorizontalPosition positions[SKY_BODY_COUNT];
  bool calculated[SKY_BODY_COUNT];
  const unsigned long started = millis();
  for (uint8_t i = 0; i < SKY_BODY_COUNT; ++i)
  {
    calculated[i] = astronomyGetPosition(skyBodies[i], utc, site, positions[i]);
  }
  const unsigned long elapsed = millis() - started;

  for (uint8_t i = 0; i < SKY_BODY_COUNT; ++i)
  {
    drawSkyRow(i, calculated[i] ? &positions[i] : nullptr);
  }

  char calcText[sizeof(lastCalcText)];
  snprintf(calcText, sizeof(calcText), "%lu ms", elapsed);
  if (strcmp(calcText, lastCalcText) != 0)
  {
    const int16_t y = SKY_ROW_Y + 4 * ROW_HEIGHT;
    lcd.fillRect(SIDEBAR_X, y, RIGHT_X - SIDEBAR_X, TEXT_HEIGHT, COLOR_PANEL);
    drawText(SIDEBAR_X, y, calcText, 1, COLOR_TEXT);
    memcpy(lastCalcText, calcText, sizeof(lastCalcText));
  }
}

/*
Function to handle touch events on the astronomy test page
Parameters:
- x: The x-coordinate of the touch event
- y: The y-coordinate of the touch event
Returns:
- None
*/
void astronomyTestPageHandleTouch(int16_t x, int16_t y)
{
  if (backHit.contains(x, y))
  {
    showPage(Page::Info);
  }
}
