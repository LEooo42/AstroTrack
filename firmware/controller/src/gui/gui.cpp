#include "gui.h"
#include <Arduino.h>
#include <string.h>
#include <time.h>
#include "statusBar.h"
#include "theme.h"
#include "touchInput.h"
#include "pages/astronomyTestPage.h"
#include "pages/calibrationPage.h"
#include "pages/dashboard.h"
#include "pages/infoPage.h"
#include "../network/wifiManager.h"
#include "../system/pins.h"
#include "../system/timeManager.h"

tft9341touch lcd(TFT_CS_PIN, TFT_DC_PIN, TOUCH_CS_PIN, TOUCH_IRQ_PIN);

/* FT9341Touch rotation 2 is the drivers standard landscape orientation */
constexpr uint8_t LANDSCAPE_ROTATION = 2;
constexpr unsigned long STATUS_POLL_MS = 250;

/* Page management */
static Page activePage = Page::Calibration;
static bool displayReady = false;
static unsigned long lastStatusPoll = 0;

/*
Function to update the live data on the current page, including WiFi status and time
Parameters:
- redraw: Whether to redraw the entire page
Returns:
- None
*/
static void updateLiveData(bool redraw)
{
  const unsigned long now = millis();
  if (!redraw && now - lastStatusPoll < STATUS_POLL_MS)
  {
    return;
  }
  lastStatusPoll = now;

  if (activePage == Page::Calibration)
  {
    return;
  }

  const bool connected = wifiConnected();
  struct tm local;
  const struct tm *clock = timeGetLocal(local) ? &local : nullptr;
  statusBarUpdate(clock, connected, redraw);
  if (activePage == Page::Info)
  {
    infoPageUpdate(clock, connected, redraw);
  }
  else if (activePage == Page::Dashboard)
  {
    dashboardUpdateLiveData(redraw);
  }
  else if (activePage == Page::AstronomyTest)
  {
    astronomyTestPageUpdate(redraw);
  }
}

static void handleTouch()
{
  TouchPoint raw;
  if (!touchReadPress(raw))
  {
    return;
  }

  if (activePage == Page::Calibration)
  {
    calibrationPageHandleTouch(raw);
    return;
  }

  int16_t x, y;
  if (!touchToScreen(raw, x, y))
  {
    return;
  }

  if (activePage == Page::Dashboard)
  {
    dashboardHandleTouch(x, y);
  }
  else if (activePage == Page::Info)
  {
    infoPageHandleTouch(x, y);
  }
  else
  {
    astronomyTestPageHandleTouch(x, y);
  }
}

void guiBegin()
{
  // GPIO35 on the classic ESP32 needs an external pull-up if the
  // touchscreen module does not already pull its IRQ line high.
  pinMode(TOUCH_IRQ_PIN, INPUT);
  if (lcd.touched())
  {
    Serial.println("Release the touchscreen to initialize the display.");
  }
}

void guiUpdate()
{
  if (!displayReady)
  {
    if (!lcd.touched())
    {
      lcd.begin();
      pinMode(TOUCH_IRQ_PIN, INPUT);
      lcd.setRotation(LANDSCAPE_ROTATION);
      showPage(touchLoadCalibration() ? Page::Dashboard : Page::Calibration);
      displayReady = true;
    }
    return;
  }

  handleTouch();
  updateLiveData(false);
  dashboardUpdate();
}

Page currentPage()
{
  return activePage;
}

void showPage(Page page)
{
  activePage = page;
  redrawPage();
}

void redrawPage()
{
  switch (activePage)
  {
    case Page::Calibration:
      calibrationPageDraw();
      break;
    case Page::Dashboard:
      dashboardDraw();
      break;
    case Page::Info:
      infoPageDraw();
      break;
    case Page::AstronomyTest:
      astronomyTestPageDraw();
      break;
  }
  updateLiveData(true);
}

void drawText(int16_t x, int16_t y, const char *message, uint8_t scale, uint16_t color)
{
  lcd.print(static_cast<uint16_t>(x), static_cast<uint16_t>(y), String(message), scale, color);
}

void drawButton(const Rect &rect, const char *label, uint16_t fill, uint8_t scale)
{
  lcd.fillRoundRect(rect.x, rect.y, rect.width, rect.height, 5, fill);
  lcd.drawRoundRect(rect.x, rect.y, rect.width, rect.height, 5, COLOR_BORDER);

  const int16_t textWidth = static_cast<int16_t>(strlen(label) * 6 * scale);
  const int16_t labelX = rect.x + (rect.width - textWidth) / 2;
  const int16_t labelY = rect.y + (rect.height - 8 * scale) / 2;
  drawText(labelX, labelY, label, scale, COLOR_TEXT);
}

void drawPanel(const Rect &rect)
{
  lcd.fillRect(rect.x, rect.y, rect.width, rect.height, COLOR_PANEL);
  lcd.drawRect(rect.x, rect.y, rect.width - 1, rect.height - 1, COLOR_BORDER);
}
