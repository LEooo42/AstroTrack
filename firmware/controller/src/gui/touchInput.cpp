#include "touchInput.h"
#include <Arduino.h>
#include <SPI.h>
#include <math.h>
#include <stdlib.h>
#include "../system/pins.h"
#include "../system/storage.h"
#include "../third_party/TFT9341Touch/TFT9341Touch.h"

enum class TouchState { Released, Unstable, Pressed };

struct ScreenPoint
{
  int32_t x, y;
};

struct TouchTransform
{
  float centerX, centerY;
  float xx, xy, yx, yy;
};

constexpr int32_t TOUCH_EDGE_MARGIN = 24;
constexpr uint16_t RAW_MAX = 4095;
constexpr int MIN_PRESSURE = 275;
constexpr int MIN_HELD_PRESSURE = 150;
constexpr int MAX_SAMPLE_JITTER = 140;
constexpr unsigned long TOUCH_POLL_MS = 8;
constexpr unsigned long TOUCH_RELEASE_MS = 24;

constexpr char CALIBRATION_KEY[] = "touch-r2-v2";
constexpr char PORTRAIT_CALIBRATION_KEY[] = "touch-r1-v2";

static TouchTransform touchTransform = {};
static bool touchHandled = false;
static unsigned long lastTouchPoll = 0;
static unsigned long lastContactAt = 0;

static ScreenPoint mapTouch(const TouchPoint &point, const TouchTransform &transform)
{
  const float x = point.x - transform.centerX;
  const float y = point.y - transform.centerY;
  return {
    static_cast<int32_t>(lroundf((SCREEN_WIDTH - 1) * 0.5f + transform.xx * x + transform.xy * y)),
    static_cast<int32_t>(lroundf((SCREEN_HEIGHT - 1) * 0.5f + transform.yx * x + transform.yy * y))
  };
}

static bool buildTouchTransform(const TouchCalibration &candidate, TouchTransform &transform)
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
  for (uint8_t i = 0; i < CAL_POINT_COUNT; ++i)
  {
    const ScreenPoint mapped = mapTouch(candidate.corners[i], result);
    if (labs(mapped.x - calibrationTargets[i].x) > 16 || labs(mapped.y - calibrationTargets[i].y) > 16)
    {
      return false;
    }
  }

  transform = result;
  return true;
}

static uint16_t readTouchChannel(uint8_t command)
{
  digitalWrite(TOUCH_CS_PIN, LOW);
  SPI.transfer(command);
  const uint16_t high = SPI.transfer(0);
  const uint16_t low = SPI.transfer(0);
  digitalWrite(TOUCH_CS_PIN, HIGH);
  return (((high << 8) | low) >> 3) & RAW_MAX;
}

static int readTouchPressure()
{
  const uint16_t z1 = readTouchChannel(0xB0);
  const uint16_t z2 = readTouchChannel(0xC0);
  // A disconnected or undriven input can return all zeros.
  return z1 ? RAW_MAX + z1 - z2 : 0;
}

static TouchState readTouchPoint(TouchPoint &point)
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

bool touchReadPress(TouchPoint &raw)
{
  const unsigned long now = millis();
  if (now - lastTouchPoll < TOUCH_POLL_MS)
  {
    return false;
  }
  lastTouchPoll = now;

  const TouchState state = readTouchPoint(raw);
  if (state == TouchState::Released)
  {
    if (now - lastContactAt >= TOUCH_RELEASE_MS)
    {
      touchHandled = false;
    }
    return false;
  }
  lastContactAt = now;
  if (touchHandled || state == TouchState::Unstable)
  {
    return false;
  }
  touchHandled = true;
  return true;
}

bool touchToScreen(const TouchPoint &raw, int16_t &x, int16_t &y)
{
  const ScreenPoint screen = mapTouch(raw, touchTransform);
  if (screen.x < -TOUCH_EDGE_MARGIN || screen.x >= SCREEN_WIDTH + TOUCH_EDGE_MARGIN || screen.y < -TOUCH_EDGE_MARGIN || screen.y >= SCREEN_HEIGHT + TOUCH_EDGE_MARGIN)
  {
    return false;
  }
  x = constrain(screen.x, 0, SCREEN_WIDTH - 1);
  y = constrain(screen.y, 0, SCREEN_HEIGHT - 1);
  return true;
}

bool touchLoadCalibration()
{
  TouchCalibration saved = {};
  if (storageReadBytes(CALIBRATION_KEY, &saved, sizeof(saved)) && buildTouchTransform(saved, touchTransform))
  {
    return true;
  }
  if (!storageReadBytes(PORTRAIT_CALIBRATION_KEY, &saved, sizeof(saved)))
  {
    return false;
  }

  // Rotation 2 maps portrait (x, y) to (y, 239 - x). The saved corner
  // order therefore changes from TL, TR, BR, BL to TR, BR, BL, TL.
  const TouchCalibration rotated = {{
    saved.corners[1], saved.corners[2], saved.corners[3], saved.corners[0]
  }};
  return buildTouchTransform(rotated, touchTransform);
}

bool touchApplyCalibration(const TouchCalibration &calibration)
{
  return buildTouchTransform(calibration, touchTransform);
}

bool touchSaveCalibration(const TouchCalibration &calibration)
{
  return storageWriteBytes(CALIBRATION_KEY, &calibration, sizeof(calibration));
}
