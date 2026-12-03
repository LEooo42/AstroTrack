#include "astronomyEngine.h"
#include "../third_party/astronomy/astronomy.h"

// Astronomy Engine counts time in days from 2000-01-01 12:00 UTC, which is this Unix time.
constexpr double J2000_UNIX_SECONDS = 946728000.0;
constexpr double SECONDS_PER_DAY = 86400.0;

// Astronomy Engine has eight slots for user-defined stars. Fixed objects are calculated one at a time,
// so they all share the first slot.
constexpr astro_body_t FIXED_OBJECT_SLOT = BODY_STAR1;

struct BodyInfo
{
  astro_body_t id;
  const char *name;
  const char *kind;
};

// In the same order as SkyBody.
static const BodyInfo bodies[] = {
  {BODY_SUN, "SUN", "STAR"},
  {BODY_MOON, "MOON", "SATELLITE"},
  {BODY_MERCURY, "MERCURY", "PLANET"},
  {BODY_VENUS, "VENUS", "PLANET"},
  {BODY_MARS, "MARS", "PLANET"},
  {BODY_JUPITER, "JUPITER", "PLANET"},
  {BODY_SATURN, "SATURN", "PLANET"},
  {BODY_URANUS, "URANUS", "PLANET"},
  {BODY_NEPTUNE, "NEPTUNE", "PLANET"}
};
static_assert(sizeof(bodies) / sizeof(bodies[0]) == static_cast<uint8_t>(SkyBody::Neptune) + 1, "Every SkyBody needs an entry in bodies");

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
Function to get what kind of body a sky body is
Parameters:
- body: The body to describe
Returns:
- STAR, SATELLITE or PLANET
*/
const char *astronomyBodyKind(SkyBody body)
{
  return bodies[static_cast<uint8_t>(body)].kind;
}

/*
Function to calculate where an Astronomy Engine body appears in the sky for an observer
Parameters:
- id: The Astronomy Engine body to locate
- utc: The moment to calculate for, in Unix seconds
- site: Where the observer stands
- position: Filled with the body's azimuth and altitude in degrees
Returns:
- true if the position was calculated, false if Astronomy Engine reported an error
*/
static bool horizontalPosition(astro_body_t id, time_t utc, const ObserverSite &site, HorizontalPosition &position)
{
  astro_time_t time = Astronomy_TimeFromDays((utc - J2000_UNIX_SECONDS) / SECONDS_PER_DAY);
  const astro_observer_t observer = Astronomy_MakeObserver(site.latitude, site.longitude, site.elevation);

  // Right ascension and declination of date, corrected for aberration, give the direction
  // the observer actually sees. Horizon() then turns that into azimuth and altitude.
  const astro_equatorial_t equator = Astronomy_Equator(id, &time, observer, EQUATOR_OF_DATE, ABERRATION);
  if (equator.status != ASTRO_SUCCESS)
  {
    return false;
  }

  const astro_horizon_t horizon = Astronomy_Horizon(&time, observer, equator.ra, equator.dec, REFRACTION_NORMAL);
  position = {horizon.azimuth, horizon.altitude};
  return true;
}

/*
Function to calculate where a solar system body appears in the sky for an observer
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
  return horizontalPosition(bodies[static_cast<uint8_t>(body)].id, utc, site, position);
}

/*
Function to calculate where an object outside the solar system appears in the sky for an observer
Parameters:
- object: The object's J2000 coordinates and distance
- utc: The moment to calculate for, in Unix seconds
- site: Where the observer stands
- position: Filled with the object's azimuth and altitude in degrees
Returns:
- true if the position was calculated, false if the coordinates are out of range or Astronomy Engine reported an error
*/
bool astronomyGetFixedPosition(const FixedObject &object, time_t utc, const ObserverSite &site, HorizontalPosition &position)
{
  // Astronomy Engine moves the J2000 coordinates to the date's equator, so the object
  // goes through the same precession, nutation and aberration as the planets.
  if (Astronomy_DefineStar(FIXED_OBJECT_SLOT, object.rightAscension, object.declination, object.distanceLightYears) != ASTRO_SUCCESS)
  {
    return false;
  }
  return horizontalPosition(FIXED_OBJECT_SLOT, utc, site, position);
}
