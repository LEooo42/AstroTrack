#pragma once
#include <stdint.h>
#include <time.h>

/* The Astronomy Engine release kept in src/third_party/astronomy */
constexpr char ASTRONOMY_ENGINE_VERSION[] = "2.1.19";

/* A place on Earth. Latitude and longitude in degrees, north and east positive. Elevation in meters above sea level. */
struct ObserverSite
{
  double latitude, longitude, elevation;
};

/* Solar system bodies AstroTrack can point at */
enum class SkyBody : uint8_t { Sun, Moon, Mercury, Venus, Mars, Jupiter, Saturn, Uranus, Neptune };
constexpr uint8_t SKY_BODY_COUNT = static_cast<uint8_t>(SkyBody::Neptune) + 1;

/* An object outside the solar system, such as a star, galaxy or black hole, given by its J2000 coordinates.
   Right ascension in hours (0 up to 24), declination in degrees (north positive), distance in light-years (at least 1). */
struct FixedObject
{
  double rightAscension, declination, distanceLightYears;
};

/* Where an object appears in the sky, in degrees. Azimuth runs clockwise from north (90 = east).
   Altitude is the angle above the horizon, negative below it. */
struct HorizontalPosition
{
  double azimuth, altitude;
};

/* The body's name in capitals, as shown on screen */
const char *astronomyBodyName(SkyBody body);

/* What kind of body it is (STAR, SATELLITE or PLANET), in capitals, as shown on screen */
const char *astronomyBodyKind(SkyBody body);

/* Calculates where `body` appears from `site` at `utc` (Unix seconds), corrected for atmospheric refraction.
   Returns false if Astronomy Engine reports an error. */
bool astronomyGetPosition(SkyBody body, time_t utc, const ObserverSite &site, HorizontalPosition &position);

/* Same as astronomyGetPosition, for an object outside the solar system.
   Returns false if the object's coordinates are out of range or Astronomy Engine reports an error. */
bool astronomyGetFixedPosition(const FixedObject &object, time_t utc, const ObserverSite &site, HorizontalPosition &position);
