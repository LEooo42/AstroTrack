#include "infoPage.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "../gui.h"
#include "../theme.h"
#include "../../network/wifiManager.h"

constexpr size_t INFO_VALUE_SIZE = 33;

constexpr Rect backButton = {8, 21, 47, 25};
constexpr Rect backHit = {0, STATUS_BAR_HEIGHT, 62, 32};
constexpr Rect testButton = {249, 21, 63, 25};
constexpr Rect testHit = {232, STATUS_BAR_HEIGHT, 88, 32};
constexpr Rect infoNetworkPanel = {8, 50, 304, 105};
constexpr Rect infoClockPanel = {8, 163, 148, 69};
constexpr Rect infoDatePanel = {164, 163, 148, 69};

static bool lastWifiConnected = false;
static char lastClockText[9] = "";
static char lastDateText[11] = "";
static char lastSsid[INFO_VALUE_SIZE] = "";
static char lastIp[INFO_VALUE_SIZE] = "";
static char lastSignal[INFO_VALUE_SIZE] = "";

static void updateInfoValue(int16_t y, const char *value, char *previous, bool redraw)
{
  if (redraw || strcmp(value, previous) != 0)
  {
    lcd.fillRect(104, y, 192, 8, COLOR_PANEL);
    drawText(104, y, value, 1, COLOR_TEXT);
    snprintf(previous, INFO_VALUE_SIZE, "%s", value);
  }
}

static void updateInfoNetwork(bool connected, bool redraw)
{
  const String network = wifiNetworkName();
  char ssid[INFO_VALUE_SIZE];
  snprintf(ssid, sizeof(ssid), "%s", network.length() ? network.c_str() : "--");
  // The display's built-in font supports printable ASCII.
  for (char *ch = ssid; *ch; ++ch)
  {
    const unsigned char value = static_cast<unsigned char>(*ch);
    if (value < 32 || value > 126)
    {
      *ch = '?';
    }
  }

  const String ip = connected ? wifiLocalIp() : String("--");
  char signal[16] = "--";
  if (connected)
  {
    snprintf(signal, sizeof(signal), "%ld dBm", wifiSignalDbm());
  }

  if (redraw || connected != lastWifiConnected)
  {
    lcd.fillRect(216, 66, 80, 8, COLOR_PANEL);
    drawText(216, 66, connected ? "CONNECTED" : "DISCONNECTED", 1, connected ? COLOR_TEXT : COLOR_ACCENT);
  }
  updateInfoValue(90, ssid, lastSsid, redraw);
  updateInfoValue(109, ip.c_str(), lastIp, redraw);
  updateInfoValue(128, signal, lastSignal, redraw);
  lastWifiConnected = connected;
}

void infoPageDraw()
{
  lcd.fillScreen(COLOR_BG);
  drawButton(backButton, "<", COLOR_PANEL, 2);
  drawText(68, 25, "DEVICE INFO", 2, COLOR_TEXT);
  drawButton(testButton, "TEST", COLOR_PANEL_SELECTED, 2);
  lcd.drawHLine(8, 48, 304, COLOR_BORDER);

  drawPanel(infoNetworkPanel);
  drawText(20, 61, "WI-FI", 2, COLOR_TEXT);
  lcd.drawHLine(20, 82, 280, COLOR_BORDER);
  drawText(20, 90, "NETWORK", 1, COLOR_MUTED);
  drawText(20, 109, "LOCAL IP", 1, COLOR_MUTED);
  drawText(20, 128, "SIGNAL", 1, COLOR_MUTED);

  drawPanel(infoClockPanel);
  drawPanel(infoDatePanel);
  drawText(20, 176, "LOCAL TIME", 1, COLOR_MUTED);
  drawText(176, 176, "LOCAL DATE", 1, COLOR_MUTED);
}

void infoPageUpdate(const struct tm *clock, bool connected, bool redraw)
{
  char clockText[9] = "--:--:--";
  char dateText[11] = "--/--/----";
  if (clock)
  {
    strftime(clockText, sizeof(clockText), "%H:%M:%S", clock);
    strftime(dateText, sizeof(dateText), "%d/%m/%Y", clock);
  }

  if (redraw || strcmp(clockText, lastClockText) != 0)
  {
    lcd.fillRect(20, 196, 96, 16, COLOR_PANEL);
    drawText(20, 196, clockText, 2, COLOR_TEXT);
    memcpy(lastClockText, clockText, sizeof(lastClockText));
  }
  if (redraw || strcmp(dateText, lastDateText) != 0)
  {
    lcd.fillRect(176, 196, 120, 16, COLOR_PANEL);
    drawText(176, 196, dateText, 2, COLOR_TEXT);
    memcpy(lastDateText, dateText, sizeof(lastDateText));
  }
  updateInfoNetwork(connected, redraw);
}

void infoPageHandleTouch(int16_t x, int16_t y)
{
  if (backHit.contains(x, y))
  {
    showPage(Page::Dashboard);
  }
  else if (testHit.contains(x, y))
  {
    showPage(Page::AstronomyTest);
  }
}
