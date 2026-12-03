#include "astronomySelfTest.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include "astronomyEngine.h"
#include "../third_party/astronomy/astronomy.h"

// Published event times are rounded to the minute, so allow two minutes either way.
constexpr double EVENT_TOLERANCE_SECONDS = 120.0;
// 0.01 degrees is 36 arcseconds, far finer than the camera needs to point.
constexpr double POSITION_TOLERANCE_DEGREES = 0.01;
constexpr double SECONDS_PER_DAY = 86400.0;

/* An event time published by USNO or NASA, in UTC */
struct EventReference
{
  const char *name;
  const char *source;
  int year, month, day, hour, minute;
};

/* An apparent, refracted position from JPL Horizons, seen from the Royal Observatory, Greenwich */
struct PositionReference
{
  const char *name;
  SkyBody body;
  time_t utc;
  double azimuth, altitude;
};

static const EventReference marchEquinox = {"MARCH EQUINOX", "USNO", 2024, 3, 20, 3, 6};
static const EventReference fullMoon = {"FULL MOON", "USNO", 2024, 1, 25, 17, 54};
static const EventReference totalEclipse = {"TOTAL ECLIPSE", "NASA", 2024, 4, 8, 18, 17};

constexpr ObserverSite GREENWICH = {51.4769, -0.0005, 46.0};
static const PositionReference positions[] = {
  {"SUN @ GREENWICH", SkyBody::Sun, 1710936000, 177.6596, 38.6656},    // 2024-03-20 12:00 UTC
  {"MOON @ GREENWICH", SkyBody::Moon, 1706227200, 166.1453, 60.2642}   // 2024-01-26 00:00 UTC
};

constexpr uint8_t EVENT_CHECK_COUNT = 3;
constexpr uint8_t POSITION_CHECK_COUNT = sizeof(positions) / sizeof(positions[0]);
static_assert(EVENT_CHECK_COUNT + POSITION_CHECK_COUNT == ASTRONOMY_CHECK_COUNT, "ASTRONOMY_CHECK_COUNT must match the checks run");

/*
Function to compare a calculated event time with its published time
Parameters:
- check: Filled with the outcome
- reference: The published event
- found: Whether the library found the event at all
- calculated: The time the library calculated
Returns:
- None
*/
static void checkEvent(AstronomyCheck &check, const EventReference &reference, bool found, astro_time_t calculated)
{
  check.name = reference.name;
  check.passed = false;
  if (!found)
  {
    snprintf(check.result, sizeof(check.result), "NOT FOUND");
    Serial.printf("[astro] %-17s not found  FAIL\n", reference.name);
    return;
  }

  const astro_time_t published = Astronomy_MakeTime(reference.year, reference.month, reference.day, reference.hour, reference.minute, 0);
  const double errorSeconds = fabs(calculated.ut - published.ut) * SECONDS_PER_DAY;
  check.passed = errorSeconds <= EVENT_TOLERANCE_SECONDS;

  const astro_utc_t utc = Astronomy_UtcFromTime(calculated);
  snprintf(check.result, sizeof(check.result), "%02d/%02d/%04d %02d:%02d", utc.day, utc.month, utc.year, utc.hour, utc.minute);
  Serial.printf("[astro] %-17s %04d-%02d-%02d %02d:%02d:%02d UTC, %s says %02d:%02d, off by %.0f s  %s\n",
                reference.name, utc.year, utc.month, utc.day, utc.hour, utc.minute, static_cast<int>(utc.second),
                reference.source, reference.hour, reference.minute, errorSeconds, check.passed ? "PASS" : "FAIL");
}

/*
Function to compare a calculated sky position with JPL Horizons
Parameters:
- check: Filled with the outcome
- reference: The JPL Horizons position
Returns:
- None
*/
static void checkPosition(AstronomyCheck &check, const PositionReference &reference)
{
  check.name = reference.name;
  check.passed = false;

  HorizontalPosition position;
  if (!astronomyGetPosition(reference.body, reference.utc, GREENWICH, position))
  {
    snprintf(check.result, sizeof(check.result), "ERROR");
    Serial.printf("[astro] %-17s library error  FAIL\n", reference.name);
    return;
  }

  // remainder() wraps the azimuth difference into -180..180, so 359.9 and 0.1 are 0.2 apart.
  const double azimuthError = fabs(remainder(position.azimuth - reference.azimuth, 360.0));
  const double altitudeError = fabs(position.altitude - reference.altitude);
  const double error = fmax(azimuthError, altitudeError);
  check.passed = error <= POSITION_TOLERANCE_DEGREES;

  snprintf(check.result, sizeof(check.result), "AZ %.2f ALT %.2f", position.azimuth, position.altitude);
  Serial.printf("[astro] %-17s az %.4f alt %.4f, JPL Horizons says az %.4f alt %.4f, off by %.4f deg  %s\n",
                reference.name, position.azimuth, position.altitude, reference.azimuth, reference.altitude,
                error, check.passed ? "PASS" : "FAIL");
}

/*
Function to run every Astronomy Engine reference check
Parameters:
- report: Filled with each check's outcome, the pass count and how long the checks took
Returns:
- None
*/
void astronomyRunSelfTest(AstronomySelfTest &report)
{
  Serial.printf("[astro] Astronomy Engine %s self-test\n", ASTRONOMY_ENGINE_VERSION);
  const unsigned long started = millis();
  const astro_time_t searchStart = Astronomy_MakeTime(2024, 1, 1, 0, 0, 0);

  const astro_seasons_t seasons = Astronomy_Seasons(2024);
  checkEvent(report.checks[0], marchEquinox, seasons.status == ASTRO_SUCCESS, seasons.mar_equinox);

  // 180 degrees of lunar phase is full moon.
  const astro_search_result_t moon = Astronomy_SearchMoonPhase(180.0, searchStart, 40.0);
  checkEvent(report.checks[1], fullMoon, moon.status == ASTRO_SUCCESS, moon.time);

  const astro_global_solar_eclipse_t eclipse = Astronomy_SearchGlobalSolarEclipse(searchStart);
  checkEvent(report.checks[2], totalEclipse, eclipse.status == ASTRO_SUCCESS && eclipse.kind == ECLIPSE_TOTAL, eclipse.peak);
  if (eclipse.status == ASTRO_SUCCESS)
  {
    Serial.printf("[astro]   eclipse is %s, darkest at %.2f, %.2f\n", eclipse.kind == ECLIPSE_TOTAL ? "total" : "not total",
                  eclipse.latitude, eclipse.longitude);
  }

  for (uint8_t i = 0; i < POSITION_CHECK_COUNT; ++i)
  {
    checkPosition(report.checks[EVENT_CHECK_COUNT + i], positions[i]);
  }

  report.durationMs = millis() - started;
  report.passedCount = 0;
  for (const AstronomyCheck &check : report.checks)
  {
    report.passedCount += check.passed;
  }
  Serial.printf("[astro] %u/%u checks passed in %lu ms, %u bytes of stack left\n", static_cast<unsigned>(report.passedCount),
                static_cast<unsigned>(ASTRONOMY_CHECK_COUNT), report.durationMs, static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
}
