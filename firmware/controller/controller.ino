#include <Arduino.h>

#include "src/gui/gui.h"
#include "src/network/wifiManager.h"
#include "src/system/timeManager.h"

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
