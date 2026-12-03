#pragma once
#include <stdint.h>
#include <time.h>
#include "astronomyEngine.h"
#include "starCatalog.h"

/* Everything AstroTrack can point at, numbered from 0: every SkyBody in its enum order (Sun to Neptune),
   then every star catalog object */
constexpr uint8_t SKY_TARGET_COUNT = SKY_BODY_COUNT + STAR_CATALOG_COUNT;

/* Whether the target is a body of the solar system rather than a star catalog object */
inline bool skyTargetInSolarSystem(uint8_t target)
{
  return target < SKY_BODY_COUNT;
}

/* The target's name in capitals, as shown on screen */
const char *skyTargetName(uint8_t target);

/* What kind of object the target is (STAR, PLANET, GALAXY, ...), in capitals, as shown on screen */
const char *skyTargetKind(uint8_t target);

/* Calculates where the target appears from `site` at `utc` (Unix seconds), corrected for atmospheric refraction.
   Returns false if the position could not be calculated. */
bool skyTargetGetPosition(uint8_t target, time_t utc, const ObserverSite &site, HorizontalPosition &position);
