#include "astronomyTestPage.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../gui.h"
#include "../theme.h"
#include "../../astronomy/astronomyEngine.h"
#include "../../astronomy/starCatalog.h"
#include "../../system/config.h"
#include "../../system/timeManager.h"

/* UI elements settings */
constexpr Rect backButton = {8, 21, 47, 25};
constexpr Rect backHit = {0, STATUS_BAR_HEIGHT, 62, 32};
constexpr Rect skyPanel = {8, 52, 304, 184};
constexpr int16_t CHAR_WIDTH = 6;
constexpr int16_t TEXT_HEIGHT = 8;
constexpr int16_t ROW_HEIGHT = 11;
constexpr int16_t LEFT_X = 16;
constexpr int16_t RIGHT_X = 300;
constexpr int16_t TABLE_WIDTH = RIGHT_X - LEFT_X;

/* Live sky table columns and rows */
constexpr int16_t HEADER_Y = 58;
constexpr int16_t ROW_Y = 72;
constexpr int16_t FOOTER_Y = 218;
constexpr int16_t KIND_X = 88;
constexpr int16_t AZIMUTH_X = 166;
constexpr int16_t ALTITUDE_X = 214;
constexpr int16_t HORIZON_X = 262;
constexpr int16_t CALC_LABEL_X = 232;

/* Solar system bodies fill the top of the table, and the star catalog objects follow them */
constexpr SkyBody solarSystem[] = {SkyBody::Sun, SkyBody::Moon, SkyBody::Mercury, SkyBody::Venus, SkyBody::Mars,
                                   SkyBody::Jupiter, SkyBody::Saturn, SkyBody::Uranus, SkyBody::Neptune};
constexpr uint8_t SOLAR_SYSTEM_COUNT = sizeof(solarSystem) / sizeof(solarSystem[0]);
constexpr uint8_t SKY_ROW_COUNT = SOLAR_SYSTEM_COUNT + STAR_CATALOG_COUNT;
static_assert(ROW_Y + SKY_ROW_COUNT * ROW_HEIGHT <= FOOTER_Y, "Every sky row must fit above the footer");
static const ObserverSite site = {SITE_LATITUDE, SITE_LONGITUDE, SITE_ELEVATION};

/* Calculation state */
static bool clockKnown = false;
static time_t lastSkyTime = 0;
static char lastSkyRows[SKY_ROW_COUNT][16] = {};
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
Function to calculate where the object in a row of the sky table appears in the sky
Parameters:
- row: The row of the sky table, solar system bodies first and then the star catalog
- utc: The moment to calculate for, in Unix seconds
- position: Filled with the object's azimuth and altitude in degrees
Returns:
- true if the position was calculated, false otherwise
*/
static bool calculateRow(uint8_t row, time_t utc, HorizontalPosition &position)
{
  if (row < SOLAR_SYSTEM_COUNT)
  {
    return astronomyGetPosition(solarSystem[row], utc, site, position);
  }
  return astronomyGetFixedPosition(starCatalogObject(row - SOLAR_SYSTEM_COUNT).position, utc, site, position);
}

/*
Function to draw the sky frame, including column headings, the site coordinates and the calculation time label
Parameters:
- None
Returns:
- None
*/
static void drawSkyFrame()
{
  /* Draw column headings */
  drawText(LEFT_X, HEADER_Y, "LIVE SKY", 1, COLOR_MUTED);
  drawText(KIND_X, HEADER_Y, "TYPE", 1, COLOR_MUTED);
  drawTextRight(AZIMUTH_X + 5 * CHAR_WIDTH, HEADER_Y, "AZ", COLOR_MUTED);
  drawTextRight(ALTITUDE_X + 5 * CHAR_WIDTH, HEADER_Y, "ALT", COLOR_MUTED);

  /* Draw site coordinates */
  char coordinates[24];
  snprintf(coordinates, sizeof(coordinates), "%.3f%c %.3f%c", fabs(site.latitude), site.latitude >= 0 ? 'N' : 'S',
           fabs(site.longitude), site.longitude >= 0 ? 'E' : 'W');
  drawText(LEFT_X, FOOTER_Y, "SITE", 1, COLOR_MUTED);
  drawText(LEFT_X + 5 * CHAR_WIDTH, FOOTER_Y, coordinates, 1, COLOR_TEXT);
  drawText(CALC_LABEL_X, FOOTER_Y, "CALC", 1, COLOR_MUTED);
}

/*
Function to clear the sky table and the calculation time
Parameters:
- None
Returns:
- None
*/
static void clearSkyTable()
{
  lcd.fillRect(LEFT_X, ROW_Y, TABLE_WIDTH, SKY_ROW_COUNT * ROW_HEIGHT, COLOR_PANEL);
  lcd.fillRect(HORIZON_X, FOOTER_Y, RIGHT_X - HORIZON_X, TEXT_HEIGHT, COLOR_PANEL);
  for (auto &row : lastSkyRows)
  {
    row[0] = '\0';
  }
  lastCalcText[0] = '\0';
  lastSkyTime = 0;
}

/*
Function to draw a single row of the sky table, including name, type, azimuth, altitude, and visibility status
Parameters:
- row: The row of the sky table, solar system bodies first and then the star catalog
- position: Pointer to the HorizontalPosition struct containing azimuth and altitude; if nullptr, the position is shown as ---
Returns:
- None
*/
static void drawSkyRow(uint8_t row, const HorizontalPosition *position)
{
  char azimuth[8] = "  ---";
  char altitude[8] = "  ---";
  if (position)
  {
    snprintf(azimuth, sizeof(azimuth), "%5.1f", position->azimuth);
    snprintf(altitude, sizeof(altitude), "%+5.1f", position->altitude);
  }

  /* Positions move slowly, so most rows are unchanged from one second to the next */
  char text[sizeof(lastSkyRows[0])];
  snprintf(text, sizeof(text), "%s %s", azimuth, altitude);
  if (strcmp(text, lastSkyRows[row]) == 0)
  {
    return;
  }
  memcpy(lastSkyRows[row], text, sizeof(text));

  const bool inSolarSystem = row < SOLAR_SYSTEM_COUNT;
  const char *name = inSolarSystem ? astronomyBodyName(solarSystem[row]) : starCatalogObject(row - SOLAR_SYSTEM_COUNT).name;
  const char *kind = inSolarSystem ? astronomyBodyKind(solarSystem[row]) : starCatalogObject(row - SOLAR_SYSTEM_COUNT).kind;

  const int16_t y = ROW_Y + row * ROW_HEIGHT;
  lcd.fillRect(LEFT_X, y, TABLE_WIDTH, TEXT_HEIGHT, COLOR_PANEL);
  drawText(LEFT_X, y, name, 1, COLOR_TEXT);
  drawText(KIND_X, y, kind, 1, COLOR_MUTED);
  drawText(AZIMUTH_X, y, azimuth, 1, COLOR_TEXT);
  drawText(ALTITUDE_X, y, altitude, 1, COLOR_TEXT);
  if (position)
  {
    const bool visible = position->altitude > 0;
    drawText(HORIZON_X, y, visible ? "ABOVE" : "BELOW", 1, visible ? COLOR_SUCCESS : COLOR_MUTED);
  }
}

/*
Function to draw the astronomy test page, a single live sky panel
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

  drawPanel(skyPanel);
  drawSkyFrame();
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
      drawText(LEFT_X, ROW_Y + ROW_HEIGHT, "WAITING FOR THE CLOCK", 1, COLOR_TEXT);
      drawText(LEFT_X, ROW_Y + 2 * ROW_HEIGHT, "Connect Wi-Fi for NTP time", 1, COLOR_MUTED);
    }
    clockKnown = known;
  }
  if (!known || utc == lastSkyTime)
  {
    return;
  }
  lastSkyTime = utc;

  HorizontalPosition positions[SKY_ROW_COUNT];
  bool calculated[SKY_ROW_COUNT];
  const unsigned long started = millis();
  for (uint8_t i = 0; i < SKY_ROW_COUNT; ++i)
  {
    calculated[i] = calculateRow(i, utc, positions[i]);
  }
  const unsigned long elapsed = millis() - started;

  for (uint8_t i = 0; i < SKY_ROW_COUNT; ++i)
  {
    drawSkyRow(i, calculated[i] ? &positions[i] : nullptr);
  }

  char calcText[sizeof(lastCalcText)];
  snprintf(calcText, sizeof(calcText), "%lu ms", elapsed);
  if (strcmp(calcText, lastCalcText) != 0)
  {
    lcd.fillRect(HORIZON_X, FOOTER_Y, RIGHT_X - HORIZON_X, TEXT_HEIGHT, COLOR_PANEL);
    drawText(HORIZON_X, FOOTER_Y, calcText, 1, COLOR_TEXT);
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
