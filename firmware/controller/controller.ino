#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include "src/third_party/TFT9341Touch/TFT9341Touch.h"
#include <WiFi.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

constexpr int8_t TFT_CS_PIN = 5;
constexpr int8_t TFT_DC_PIN = 4;
constexpr int8_t TOUCH_CS_PIN = 15;
constexpr int8_t TOUCH_IRQ_PIN = 35;
tft9341touch lcd(TFT_CS_PIN, TFT_DC_PIN, TOUCH_CS_PIN, TOUCH_IRQ_PIN);

enum class Page { Calibration, Dashboard, Info };
enum class TouchState { Released, Unstable, Pressed };

struct Rect 
{
  int16_t x, y, width, height;

  bool contains(int16_t px, int16_t py) const 
  {
    return px >= x && px < x + width && py >= y && py < y + height;
  }
};

struct TouchPoint 
{
  uint16_t x, y;
};

struct ScreenPoint 
{
  int32_t x, y;
};

constexpr uint8_t CAL_POINT_COUNT = 4;
struct TouchCalibration 
{
  TouchPoint corners[CAL_POINT_COUNT];
};

struct TouchTransform 
{
  float centerX, centerY;
  float xx, xy, yx, yy;
};

// TFT9341Touch rotation 2 is the driver's standard landscape orientation.
constexpr uint8_t LANDSCAPE_ROTATION = 2;
constexpr int16_t SCREEN_WIDTH = 320;
constexpr int16_t SCREEN_HEIGHT = 240;
constexpr int16_t CAL_INSET = 20;
constexpr int32_t TOUCH_EDGE_MARGIN = 24;
constexpr uint16_t RAW_MAX = 4095;
constexpr int MIN_PRESSURE = 275;
constexpr int MIN_HELD_PRESSURE = 150;
constexpr int MAX_SAMPLE_JITTER = 140;
constexpr unsigned long TOUCH_POLL_MS = 8;
constexpr unsigned long TOUCH_RELEASE_MS = 24;
constexpr unsigned long NOTICE_DURATION_MS = 2500;
constexpr unsigned long STATUS_POLL_MS = 250;
constexpr int16_t STATUS_BAR_HEIGHT = 18;
constexpr size_t INFO_VALUE_SIZE = 33; 

// Fill these in locally to enable Wi-Fi and the internet clock.
constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";
constexpr char LOCAL_TIMEZONE[] = "IST-2IDT,M3.4.4/26,M10.5.0";
constexpr char NTP_SERVER[] = "pool.ntp.org";

constexpr char PREFERENCES_NAMESPACE[] = "astrotrack";
constexpr char CALIBRATION_KEY[] = "touch-r2-v2";
constexpr char PORTRAIT_CALIBRATION_KEY[] = "touch-r1-v2";
constexpr TouchPoint calibrationTargets[CAL_POINT_COUNT] = {
  {CAL_INSET, CAL_INSET},
  {SCREEN_WIDTH - 1 - CAL_INSET, CAL_INSET},
  {SCREEN_WIDTH - 1 - CAL_INSET, SCREEN_HEIGHT - 1 - CAL_INSET},
  {CAL_INSET, SCREEN_HEIGHT - 1 - CAL_INSET}
};

constexpr Rect cameraPanel = {0, 78, SCREEN_WIDTH, 122};
constexpr Rect cameraStatus = {4, 179, SCREEN_WIDTH - 8, 17};
constexpr Rect targetButton = {8, 50, 148, 24};
constexpr int16_t TARGET_ROW_HEIGHT = 28;
constexpr Rect infoButton = {8, 206, 96, 27};
constexpr Rect gotoButton = {112, 206, 96, 27};
constexpr Rect captureButton = {216, 206, 96, 27};
constexpr Rect backButton = {8, 21, 47, 25};
constexpr Rect calibrateButton = {249, 21, 63, 25};
constexpr Rect targetHit = targetButton;
constexpr Rect infoHit = {0, 202, 108, 38};
constexpr Rect gotoHit = {108, 202, 104, 38};
constexpr Rect captureHit = {212, 202, 108, 38};
constexpr Rect backHit = {0, STATUS_BAR_HEIGHT, 62, 32};
constexpr Rect calibrateHit = {232, STATUS_BAR_HEIGHT, 88, 32};
constexpr Rect infoNetworkPanel = {8, 50, 304, 105};
constexpr Rect infoClockPanel = {8, 163, 148, 69};
constexpr Rect infoDatePanel = {164, 163, 148, 69};

const char *const targetNames[] = {"Moon", "Mars", "Jupiter", "Vega"};
constexpr uint8_t TARGET_COUNT = sizeof(targetNames) / sizeof(targetNames[0]);

const uint16_t COLOR_BG = BLACK;
const uint16_t COLOR_PANEL = 0x18C3;
const uint16_t COLOR_PANEL_SELECTED = 0x4800;
const uint16_t COLOR_BORDER = 0x4208;
const uint16_t COLOR_MUTED = 0xAD55;
const uint16_t COLOR_ACCENT = 0xFA49;
const uint16_t COLOR_TEXT = WHITE;

Page page = Page::Calibration;
TouchTransform touchTransform = {};
TouchCalibration pendingCalibration = {};
uint8_t nextCalibrationPoint = 0;
uint8_t selectedTarget = 0;
bool targetDropdownOpen = false;
const char *notice = nullptr;
unsigned long noticeStarted = 0;
bool displayReady = false;
bool touchHandled = false;
unsigned long lastTouchPoll = 0;
unsigned long lastContactAt = 0;
unsigned long lastStatusPoll = 0;
bool ntpStarted = false;
bool lastWifiConnected = false;
char lastClockText[9] = "";
char lastDateText[11] = "";
char lastSsid[INFO_VALUE_SIZE] = "";
char lastIp[INFO_VALUE_SIZE] = "";
char lastSignal[INFO_VALUE_SIZE] = "";

Rect targetRow(uint8_t index);
void drawButton(const Rect &rect, const char *label, uint16_t fill, uint8_t scale = 1);
ScreenPoint mapTouch(const TouchPoint &point, const TouchTransform &transform);
bool buildTouchTransform(const TouchCalibration &candidate, TouchTransform &transform);
TouchState readTouchPoint(TouchPoint &point);
void captureCalibrationPoint(const TouchPoint &point);

Rect targetRow(uint8_t index) 
{
  return {targetButton.x, static_cast<int16_t>(targetButton.y + targetButton.height + index * TARGET_ROW_HEIGHT), targetButton.width, TARGET_ROW_HEIGHT};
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

void drawWifiIcon(bool connected) 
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

void updateInfoValue(int16_t y, const char *value, char *previous, bool redraw) 
{
  if (redraw || strcmp(value, previous) != 0) 
  {
    lcd.fillRect(104, y, 192, 8, COLOR_PANEL);
    drawText(104, y, value, 1, COLOR_TEXT);
    snprintf(previous, INFO_VALUE_SIZE, "%s", value);
  }
}

void updateInfoNetwork(bool connected, bool redraw) 
{
  const String network = connected ? WiFi.SSID() : String(WIFI_SSID);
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

  const String ip = connected ? WiFi.localIP().toString() : String("--");
  char signal[16] = "--";
  if (connected) 
  {
    snprintf(signal, sizeof(signal), "%ld dBm", static_cast<long>(WiFi.RSSI()));
  }

  if (redraw || connected != lastWifiConnected) 
  {
    lcd.fillRect(216, 66, 80, 8, COLOR_PANEL);
    drawText(216, 66, connected ? "CONNECTED" : "DISCONNECTED", 1, connected ? COLOR_TEXT : COLOR_ACCENT);
  }
  updateInfoValue(90, ssid, lastSsid, redraw);
  updateInfoValue(109, ip.c_str(), lastIp, redraw);
  updateInfoValue(128, signal, lastSignal, redraw);
}

void updateStatusBar(bool redraw) 
{
  const unsigned long now = millis();
  if (!redraw && now - lastStatusPoll < STATUS_POLL_MS) 
  {
    return;
  }
  lastStatusPoll = now;

  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !ntpStarted) 
  {
    configTzTime(LOCAL_TIMEZONE, NTP_SERVER);
    ntpStarted = true;
  }

  if (page == Page::Calibration) 
  {
    return;
  }

  const time_t seconds = time(nullptr);
  struct tm local = {};
  const bool clockValid = localtime_r(&seconds, &local) && local.tm_year >= 124;
  char clockText[9] = "--:--:--";
  if (clockValid) 
  {
    strftime(clockText, sizeof(clockText), "%H:%M:%S", &local);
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
    if (page == Page::Info) 
    {
      lcd.fillRect(20, 196, 96, 16, COLOR_PANEL);
      drawText(20, 196, clockText, 2, COLOR_TEXT);
    }
    memcpy(lastClockText, clockText, sizeof(lastClockText));
  }
  if (redraw || connected != lastWifiConnected) 
  {
    drawWifiIcon(connected);
  }
  if (page == Page::Info) 
  {
    char dateText[11] = "--/--/----";
    if (clockValid) 
    {
      strftime(dateText, sizeof(dateText), "%d/%m/%Y", &local);
    }
    if (redraw || strcmp(dateText, lastDateText) != 0) 
    {
      lcd.fillRect(176, 196, 120, 16, COLOR_PANEL);
      drawText(176, 196, dateText, 2, COLOR_TEXT);
      memcpy(lastDateText, dateText, sizeof(lastDateText));
    }
    updateInfoNetwork(connected, redraw);
  }
  lastWifiConnected = connected;
}

void drawCameraStatus() 
{
  if (page != Page::Dashboard || targetDropdownOpen) 
  {
    return;
  }

  lcd.fillRect(cameraStatus.x, cameraStatus.y, cameraStatus.width, cameraStatus.height, COLOR_PANEL);
  const char *label = notice ? notice : "CAMERA OFFLINE";
  const int16_t labelWidth = static_cast<int16_t>(strlen(label) * 6);
  drawText(cameraStatus.x + (cameraStatus.width - labelWidth) / 2, cameraStatus.y + 4, label, 1, notice ? COLOR_ACCENT : COLOR_MUTED);
}

void showNotice(const char *message) 
{
  notice = message;
  noticeStarted = millis();
  drawCameraStatus();
}

void drawCalibration() 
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

void drawDashboard() 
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

void drawInfo() 
{
  lcd.fillScreen(COLOR_BG);
  drawButton(backButton, "<", COLOR_PANEL, 2);
  drawText(68, 25, "DEVICE INFO", 2, COLOR_TEXT);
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

void printTFT() 
{
  switch (page) {
    case Page::Calibration:
      drawCalibration();
      break;
    case Page::Dashboard:
      drawDashboard();
      break;
    case Page::Info:
      drawInfo();
      break;
  }
  updateStatusBar(true);
}

ScreenPoint mapTouch(const TouchPoint &point, const TouchTransform &transform) 
{
  const float x = point.x - transform.centerX;
  const float y = point.y - transform.centerY;
  return {
    static_cast<int32_t>(lroundf((SCREEN_WIDTH - 1) * 0.5f + transform.xx * x + transform.xy * y)),
    static_cast<int32_t>(lroundf((SCREEN_HEIGHT - 1) * 0.5f + transform.yx * x + transform.yy * y))
  };
}

bool buildTouchTransform(const TouchCalibration &candidate, TouchTransform &transform) 
{
  for (const TouchPoint &point : candidate.corners) 
  {
    if (point.x > RAW_MAX || point.y > RAW_MAX) 
    {
      return false;
    }
  }

  const TouchPoint &tl = candidate.corners[0];
  const TouchPoint &tr = candidate.corners[1];
  const TouchPoint &br = candidate.corners[2];
  const TouchPoint &bl = candidate.corners[3];

  // Average opposite edges so the transform can correct offset, scale and skew.
  const float rightX = (tr.x - tl.x + br.x - bl.x) * 0.5f;
  const float rightY = (tr.y - tl.y + br.y - bl.y) * 0.5f;
  const float downX = (bl.x - tl.x + br.x - tr.x) * 0.5f;
  const float downY = (bl.y - tl.y + br.y - tr.y) * 0.5f;
  const float determinant = rightX * downY - rightY * downX;
  if (fabsf(determinant) < 250000.0f) 
  {
    return false;
  }

  const float width = SCREEN_WIDTH - 1 - 2 * CAL_INSET;
  const float height = SCREEN_HEIGHT - 1 - 2 * CAL_INSET;
  const TouchTransform result = {
    (tl.x + tr.x + br.x + bl.x) * 0.25f,
    (tl.y + tr.y + br.y + bl.y) * 0.25f,
    width * downY / determinant, -width * downX / determinant,
    -height * rightY / determinant, height * rightX / determinant
  };
  for (uint8_t i = 0; i < CAL_POINT_COUNT; ++i) {
    const ScreenPoint mapped = mapTouch(candidate.corners[i], result);
    if (labs(mapped.x - calibrationTargets[i].x) > 16 || labs(mapped.y - calibrationTargets[i].y) > 16) 
    {
      return false;
    }
  }

  transform = result;
  return true;
}

bool loadCalibration() 
{
  Preferences preferences;
  if (!preferences.begin(PREFERENCES_NAMESPACE, true)) 
  {
    return false;
  }

  TouchCalibration saved = {};
  bool valid = preferences.isKey(CALIBRATION_KEY) && preferences.getBytes(CALIBRATION_KEY, &saved, sizeof(saved)) == sizeof(saved) && buildTouchTransform(saved, touchTransform);
  if (!valid && preferences.isKey(PORTRAIT_CALIBRATION_KEY) && preferences.getBytes(PORTRAIT_CALIBRATION_KEY, &saved, sizeof(saved)) == sizeof(saved)) 
  {
    // Rotation 2 maps portrait (x, y) to (y, 239 - x). The saved corner
    // order therefore changes from TL, TR, BR, BL to TR, BR, BL, TL.
    const TouchCalibration rotated = {{
      saved.corners[1], saved.corners[2], saved.corners[3], saved.corners[0]
    }};
    valid = buildTouchTransform(rotated, touchTransform);
  }
  preferences.end();
  return valid;
}

bool saveCalibration() 
{
  Preferences preferences;
  if (!preferences.begin(PREFERENCES_NAMESPACE)) 
  {
    return false;
  }

  const bool saved = preferences.putBytes(CALIBRATION_KEY, &pendingCalibration, sizeof(pendingCalibration)) == sizeof(pendingCalibration);
  preferences.end();
  return saved;
}

uint16_t readTouchChannel(uint8_t command) 
{
  digitalWrite(TOUCH_CS_PIN, LOW);
  SPI.transfer(command);
  const uint16_t high = SPI.transfer(0);
  const uint16_t low = SPI.transfer(0);
  digitalWrite(TOUCH_CS_PIN, HIGH);
  return (((high << 8) | low) >> 3) & RAW_MAX;
}

int readTouchPressure() 
{
  const uint16_t z1 = readTouchChannel(0xB0);
  const uint16_t z2 = readTouchChannel(0xC0);
  // A disconnected or undriven input can return all zeros.
  return z1 ? RAW_MAX + z1 - z2 : 0;
}

TouchState readTouchPoint(TouchPoint &point) 
{
  // TFT9341Touch keeps the display SPI transaction open between draws.
  SPI.endTransaction();
  SPI.beginTransaction(SPISettings(SPI_TOUCH_FREQUENCY, MSBFIRST, SPI_MODE0));

  const int threshold = touchHandled ? MIN_HELD_PRESSURE : MIN_PRESSURE;
  int pressure = readTouchPressure();
  TouchPoint samples[3] = {};
  if (pressure >= threshold && !touchHandled) 
  {
    for (TouchPoint &sample : samples) 
    {
      sample.x = readTouchChannel(0xD0);
      sample.y = readTouchChannel(0x90);
      delayMicroseconds(5);
    }
    pressure = readTouchPressure();
  }

  SPI.endTransaction();
  SPI.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, SPI_MODE0));

  if (pressure < threshold) 
  {
    return TouchState::Released;
  }
  if (touchHandled) 
  {
    return TouchState::Pressed;
  }

  // Choose the closest pair from the same three X/Y samples.
  int bestDistance = MAX_SAMPLE_JITTER + 1;
  for (uint8_t i = 0; i < 2; ++i) 
  {
    for (uint8_t j = i + 1; j < 3; ++j) 
    {
      const int dx = abs(static_cast<int>(samples[i].x) - samples[j].x);
      const int dy = abs(static_cast<int>(samples[i].y) - samples[j].y);
      const int distance = dx > dy ? dx : dy;
      if (distance < bestDistance) 
      {
        bestDistance = distance;
        point.x = (samples[i].x + samples[j].x) / 2;
        point.y = (samples[i].y + samples[j].y) / 2;
      }
    }
  }
  return bestDistance <= MAX_SAMPLE_JITTER ? TouchState::Pressed : TouchState::Unstable;
}

void captureCalibrationPoint(const TouchPoint &point) 
{
  pendingCalibration.corners[nextCalibrationPoint++] = point;
  if (nextCalibrationPoint < CAL_POINT_COUNT) 
  {
    printTFT();
    return;
  }

  nextCalibrationPoint = 0;
  if (!buildTouchTransform(pendingCalibration, touchTransform)) 
  {
    printTFT();
    drawText(73, 157, "Try again. Aim at the center.", 1, COLOR_ACCENT);
    return;
  }

  const bool saved = saveCalibration();
  page = Page::Dashboard;
  notice = saved ? "TOUCH CALIBRATION SAVED" : "TOUCH CALIBRATION NOT SAVED";
  noticeStarted = millis();
  printTFT();
}

void handleDashboardTouch(int16_t x, int16_t y) 
{
  // Consume dismissal touches so underlying actions cannot fire accidentally.
  if (targetDropdownOpen) {
    for (uint8_t i = 0; i < TARGET_COUNT; ++i) 
    {
      if (targetRow(i).contains(x, y)) 
      {
        selectedTarget = i;
        Serial.print("Selected target: ");
        Serial.println(targetNames[selectedTarget]);
        showNotice("TARGET SELECTED");
        break;
      }
    }
    targetDropdownOpen = false;
    printTFT();
    return;
  }

  if (calibrateHit.contains(x, y)) 
  {
    page = Page::Calibration;
    nextCalibrationPoint = 0;
    notice = nullptr;
    printTFT();
  } 
  else if (targetHit.contains(x, y)) 
  {
    targetDropdownOpen = true;
    printTFT();
  } 
  else if (infoHit.contains(x, y)) 
  {
    page = Page::Info;
    printTFT();
  } 
  else if (gotoHit.contains(x, y)) 
  {
    Serial.print("GOTO requested for ");
    Serial.println(targetNames[selectedTarget]);
    showNotice("MOTION NOT CONNECTED");
  } 
  else if (captureHit.contains(x, y)) 
  {
    Serial.println("CAPTURE requested; camera/SD not connected");
    showNotice("CAMERA NOT CONNECTED");
  }
}

void touchTFT() 
{
  const unsigned long now = millis();
  if (now - lastTouchPoll < TOUCH_POLL_MS) 
  {
    return;
  }
  lastTouchPoll = now;

  TouchPoint raw;
  const TouchState state = readTouchPoint(raw);
  if (state == TouchState::Released) 
  {
    if (now - lastContactAt >= TOUCH_RELEASE_MS) 
    {
      touchHandled = false;
    }
    return;
  }
  lastContactAt = now;
  if (touchHandled || state == TouchState::Unstable) 
  {
    return;
  }
  touchHandled = true;

  if (page == Page::Calibration) 
  {
    captureCalibrationPoint(raw);
    return;
  }

  const ScreenPoint screen = mapTouch(raw, touchTransform);
  if (screen.x < -TOUCH_EDGE_MARGIN || screen.x >= SCREEN_WIDTH + TOUCH_EDGE_MARGIN || screen.y < -TOUCH_EDGE_MARGIN || screen.y >= SCREEN_HEIGHT + TOUCH_EDGE_MARGIN) 
  {
    return;
  }
  const int16_t x = constrain(screen.x, 0, SCREEN_WIDTH - 1);
  const int16_t y = constrain(screen.y, 0, SCREEN_HEIGHT - 1);

  if (page == Page::Dashboard) 
  {
    handleDashboardTouch(x, y);
  } 
  else if (backHit.contains(x, y)) 
  {
    page = Page::Dashboard;
    printTFT();
  }
}

void setup() 
{
  Serial.begin(115200);
  setenv("TZ", LOCAL_TIMEZONE, 1);
  tzset();
  if (WIFI_SSID[0] != '\0') 
  {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }

  // GPIO35 on the classic ESP32 needs an external pull-up if the
  // touchscreen module does not already pull its IRQ line high.
  pinMode(TOUCH_IRQ_PIN, INPUT);
  if (lcd.touched()) 
  {
    Serial.println("Release the touchscreen to initialize the display.");
  }
}

void loop() 
{
  if (!displayReady) 
  {
    // The display library checks IRQ during begin(). Start with a released screen.
    if (!lcd.touched()) 
    {
      lcd.begin();
      pinMode(TOUCH_IRQ_PIN, INPUT);
      lcd.setRotation(LANDSCAPE_ROTATION);
      page = loadCalibration() ? Page::Dashboard : Page::Calibration;
      printTFT();
      displayReady = true;
    }
  } 
  else 
  {
    touchTFT();
    updateStatusBar(false);

    if (notice && millis() - noticeStarted >= NOTICE_DURATION_MS) 
    {
      notice = nullptr;
      drawCameraStatus();
    }
  }

  delay(5);
}
