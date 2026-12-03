#include "skyTargets.h"

/*
Function to get the display name of a target
Parameters:
- target: The target's number, from 0 up to SKY_TARGET_COUNT - 1
Returns:
- The target's name in capitals
*/
const char *skyTargetName(uint8_t target)
{
  if (skyTargetInSolarSystem(target))
  {
    return astronomyBodyName(static_cast<SkyBody>(target));
  }
  return starCatalogObject(target - SKY_BODY_COUNT).name;
}

/*
Function to get what kind of object a target is
Parameters:
- target: The target's number, from 0 up to SKY_TARGET_COUNT - 1
Returns:
- The kind in capitals, such as STAR, PLANET or GALAXY
*/
const char *skyTargetKind(uint8_t target)
{
  if (skyTargetInSolarSystem(target))
  {
    return astronomyBodyKind(static_cast<SkyBody>(target));
  }
  return starCatalogObject(target - SKY_BODY_COUNT).kind;
}

/*
Function to calculate where a target appears in the sky for an observer
Parameters:
- target: The target's number, from 0 up to SKY_TARGET_COUNT - 1
- utc: The moment to calculate for, in Unix seconds
- site: Where the observer stands
- position: Filled with the target's azimuth and altitude in degrees
Returns:
- true if the position was calculated, false otherwise
*/
bool skyTargetGetPosition(uint8_t target, time_t utc, const ObserverSite &site, HorizontalPosition &position)
{
  if (skyTargetInSolarSystem(target))
  {
    return astronomyGetPosition(static_cast<SkyBody>(target), utc, site, position);
  }
  return astronomyGetFixedPosition(starCatalogObject(target - SKY_BODY_COUNT).position, utc, site, position);
}
