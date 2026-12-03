#pragma once
#include <stdint.h>

/* One comparison between Astronomy Engine and a published reference value */
struct AstronomyCheck
{
  const char *name;  // what was checked, e.g. "MARCH EQUINOX"
  char result[24];   // what the library calculated, ready to display
  bool passed;
};

constexpr uint8_t ASTRONOMY_CHECK_COUNT = 5;

struct AstronomySelfTest
{
  AstronomyCheck checks[ASTRONOMY_CHECK_COUNT];
  uint8_t passedCount;
  unsigned long durationMs;
};

/* Runs every reference check on the device, logs the details to Serial and fills `report`. */
void astronomyRunSelfTest(AstronomySelfTest &report);
