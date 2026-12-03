#include "astronomyEngine.h"
#include "../third_party/astronomy/astronomy.h"

// Astronomy Engine counts time in days from 2000-01-01 12:00 UTC, which is this Unix time.
constexpr double J2000_UNIX_SECONDS = 946728000.0;
constexpr double SECONDS_PER_DAY = 86400.0;

struct BodyInfo
{
  astro_body_t id;
  const char *name;
};

// In the same order as SkyBody.
static const BodyInfo bodies[] = {
  {BODY_SUN, "SUN"},
  {BODY_MOON, "MOON"},
  {BODY_MERCURY, "MERCURY"},
  {BODY_VENUS, "VENUS"},
  {BODY_MARS, "MARS"},
  {BODY_JUPITER, "JUPITER"},
  {BODY_SATURN, "SATURN"}
};
static_assert(sizeof(bodies) / sizeof(bodies[0]) == static_cast<uint8_t>(SkyBody::Saturn) + 1, "Every SkyBody needs an entry in bodies");

/*
Function to get the display name of a sky body
Parameters:
- body: The body to name
Returns:
- The body's name in capitals
*/
const char *astronomyBodyName(SkyBody body)
{
  return bodies[static_cast<uint8_t>(body)].name;
}

/*
Function to calculate where a body appears in the sky for an observer
Parameters:
- body: The body to locate
- utc: The moment to calculate for, in Unix seconds
- site: Where the observer stands
- position: Filled with the body's azimuth and altitude in degrees
Returns:
- true if the position was calculated, false if Astronomy Engine reported an error
*/
bool astronomyGetPosition(SkyBody body, time_t utc, const ObserverSite &site, HorizontalPosition &position)
{
  astro_time_t time = Astronomy_TimeFromDays((utc - J2000_UNIX_SECONDS) / SECONDS_PER_DAY);
  const astro_observer_t observer = Astronomy_MakeObserver(site.latitude, site.longitude, site.elevation);

  // Right ascension and declination of date, corrected for aberration, give the direction
  // the observer actually sees. Horizon() then turns that into azimuth and altitude.
  const astro_equatorial_t equator = Astronomy_Equator(bodies[static_cast<uint8_t>(body)].id, &time, observer, EQUATOR_OF_DATE, ABERRATION);
  if (equator.status != ASTRO_SUCCESS)
  {
    return false;
  }

  const astro_horizon_t horizon = Astronomy_Horizon(&time, observer, equator.ra, equator.dec, REFRACTION_NORMAL);
  position = {horizon.azimuth, horizon.altitude};
  return true;
}
