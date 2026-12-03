#include <Arduino.h>

#include "src/gui/gui.h"
#include "src/network/wifiManager.h"
#include "src/system/timeManager.h"

// Astronomy Engine's event searches (eclipses especially) need about 7 KB of stack on
// their own, so the default 8 KB loop stack is too tight.
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

void setup()
{
  Serial.begin(115200);
  timeBegin();
  wifiBegin();
  guiBegin();
}

void loop()
{
  timeUpdate();
  guiUpdate();
  delay(5);
}
