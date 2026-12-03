#include "dashboard.h"

#include <Arduino.h>
#include <string.h>

#include "calibrationPage.h"
#include "../gui.h"
#include "../theme.h"

constexpr unsigned long NOTICE_DURATION_MS = 2500;

constexpr Rect cameraPanel = {0, 78, SCREEN_WIDTH, 122};
constexpr Rect cameraStatus = {4, 179, SCREEN_WIDTH - 8, 17};
constexpr Rect targetButton = {8, 50, 148, 24};
constexpr int16_t TARGET_ROW_HEIGHT = 28;
constexpr Rect infoButton = {8, 206, 96, 27};
constexpr Rect gotoButton = {112, 206, 96, 27};
constexpr Rect captureButton = {216, 206, 96, 27};
constexpr Rect calibrateButton = {249, 21, 63, 25};
constexpr Rect targetHit = targetButton;
constexpr Rect infoHit = {0, 202, 108, 38};
constexpr Rect gotoHit = {108, 202, 104, 38};
constexpr Rect captureHit = {212, 202, 108, 38};
constexpr Rect calibrateHit = {232, STATUS_BAR_HEIGHT, 88, 32};

const char *const targetNames[] = {"Moon", "Mars", "Jupiter", "Vega"};
constexpr uint8_t TARGET_COUNT = sizeof(targetNames) / sizeof(targetNames[0]);

static uint8_t selectedTarget = 0;
static bool targetDropdownOpen = false;
static const char *notice = nullptr;
static unsigned long noticeStarted = 0;

static Rect targetRow(uint8_t index)
{
  return {targetButton.x, static_cast<int16_t>(targetButton.y + targetButton.height + index * TARGET_ROW_HEIGHT), targetButton.width, TARGET_ROW_HEIGHT};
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
  drawText(56, 58, targetNames[selectedTarget], 1, COLOR_TEXT);
  drawText(142, 58, targetDropdownOpen ? "^" : "v", 1, COLOR_ACCENT);
  drawText(166, 58, "AZ --.-", 1, COLOR_MUTED);
  drawText(244, 58, "ALT --.-", 1, COLOR_MUTED);
  drawButton(infoButton, "INFO", COLOR_PANEL, 2);
  drawButton(gotoButton, "GOTO", COLOR_PANEL, 2);
  drawButton(captureButton, "CAPTURE", COLOR_PANEL_SELECTED, 2);

  if (targetDropdownOpen)
  {
    for (uint8_t i = 0; i < TARGET_COUNT; ++i)
    {
      const Rect row = targetRow(i);
      drawButton(row, targetNames[i], i == selectedTarget ? COLOR_PANEL_SELECTED : COLOR_PANEL);
    }
  }
}

void dashboardHandleTouch(int16_t x, int16_t y)
{
  // Consume dismissal touches so underlying actions cannot fire accidentally.
  if (targetDropdownOpen)
  {
    for (uint8_t i = 0; i < TARGET_COUNT; ++i)
    {
      if (targetRow(i).contains(x, y))
      {
        selectedTarget = i;
        Serial.print("Selected target: ");
        Serial.println(targetNames[selectedTarget]);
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
    Serial.println(targetNames[selectedTarget]);
    dashboardShowNotice("MOTION NOT CONNECTED");
  }
  else if (captureHit.contains(x, y))
  {
    Serial.println("CAPTURE requested; camera/SD not connected");
    dashboardShowNotice("CAMERA NOT CONNECTED");
  }
}
