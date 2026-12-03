#include "statusBar.h"

#include <string.h>

#include "gui.h"
#include "theme.h"

static bool lastWifiConnected = false;
static char lastClockText[9] = "";

static void drawWifiIcon(bool connected)
{
  constexpr int16_t x = SCREEN_WIDTH - 28;
  constexpr int16_t y = 3;
  const uint16_t color = connected ? COLOR_TEXT : COLOR_MUTED;

  lcd.fillRect(x - 2, 2, 23, 14, COLOR_PANEL);
  lcd.drawHLine(x + 5, y, 8, color);
  lcd.drawLine(x, y + 5, x + 5, y, color);
  lcd.drawLine(x + 12, y, x + 17, y + 5, color);
  lcd.drawHLine(x + 6, y + 4, 6, color);
  lcd.drawLine(x + 3, y + 7, x + 6, y + 4, color);
  lcd.drawLine(x + 11, y + 4, x + 14, y + 7, color);
  lcd.fillRect(x + 8, y + 8, 2, 2, color);

  if (!connected)
  {
    lcd.drawLine(x + 2, y, x + 15, y + 11, COLOR_ACCENT);
  }
}

void statusBarUpdate(const struct tm *clock, bool connected, bool redraw)
{
  char clockText[9] = "--:--:--";
  if (clock)
  {
    strftime(clockText, sizeof(clockText), "%H:%M:%S", clock);
  }

  if (redraw)
  {
    lcd.fillRect(0, 0, SCREEN_WIDTH, STATUS_BAR_HEIGHT, COLOR_PANEL);
    lcd.drawHLine(0, STATUS_BAR_HEIGHT - 1, SCREEN_WIDTH, COLOR_BORDER);
  }
  if (redraw || strcmp(clockText, lastClockText) != 0)
  {
    lcd.fillRect(12, 4, 48, 10, COLOR_PANEL);
    drawText(12, 5, clockText, 1, COLOR_TEXT);
    memcpy(lastClockText, clockText, sizeof(lastClockText));
  }
  if (redraw || connected != lastWifiConnected)
  {
    drawWifiIcon(connected);
  }
  lastWifiConnected = connected;
}
