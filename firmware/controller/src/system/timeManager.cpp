#include "timeManager.h"
#include <Arduino.h>
#include <stdlib.h>
#include "config.h"
#include "../network/wifiManager.h"

static bool ntpStarted = false; //flag to indicate if the NTP client has been started

/*
Function to initialize the time manager, setting the timezone and starting the NTP client if WiFi is connected
Parameters:
- None
Returns:
- None
*/
void timeBegin()
{
  setenv("TZ", LOCAL_TIMEZONE, 1);
  tzset();
}

/*
Function to update the time from the NTP server if WiFi is connected and the NTP client has not been started
Parameters:
- None
Returns:
- None
*/
void timeUpdate()
{
  if (!ntpStarted && wifiConnected())
  {
    configTzTime(LOCAL_TIMEZONE, NTP_SERVER);
    ntpStarted = true;
  }
}

/*
Function to get the local time as a struct tm
Parameters:
- local: A reference to a struct tm where the local time will be stored
Returns:
- true if the local time was successfully retrieved, false otherwise
*/
bool timeGetLocal(struct tm &local)
{
  const time_t seconds = time(nullptr);
  local = {};
  //tm_year counts from 1900, so anything before 2024 means the clock was never set.
  return localtime_r(&seconds, &local) && local.tm_year >= 124;
}

/*
Function to get the current time as Unix seconds in UTC
Parameters:
- utc: A reference to a time_t where the current time will be stored
Returns:
- true if the clock has been set, false otherwise
*/
bool timeGetUtc(time_t &utc)
{
  //1704067200 is 2024-01-01 00:00 UTC, matching the check in timeGetLocal.
  utc = time(nullptr);
  return utc >= 1704067200;
}
