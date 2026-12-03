#include "starCatalog.h"

/*
Function to turn a value written in hours (or degrees), minutes and seconds into a decimal number
Parameters:
- whole: The hours or degrees
- minutes: The minutes, 1/60 of the whole
- seconds: The seconds, 1/3600 of the whole
Returns:
- The value in decimal hours or degrees
*/
static constexpr double sexagesimal(double whole, double minutes, double seconds)
{
  return whole + minutes / 60.0 + seconds / 3600.0;
}

// J2000 coordinates from the SIMBAD astronomical database. The distance only sets the tiny
// parallax shift seen from Earth, so rounded values are enough.
static const CatalogObject catalog[] = {
  // The North Star. It sits almost on the celestial pole, so its altitude stays close to the site's latitude.
  {"POLARIS", "STAR", {sexagesimal(2, 31, 49.09), sexagesimal(89, 15, 50.8), 433.0}},
  // The brightest star in the night sky.
  {"SIRIUS", "STAR", {sexagesimal(6, 45, 8.917), -sexagesimal(16, 42, 58.02), 8.6}},
  // M31, the nearest large galaxy to the Milky Way.
  {"ANDROMEDA", "GALAXY", {sexagesimal(0, 42, 44.3), sexagesimal(41, 16, 9.0), 2.5e6}},
  // Sagittarius A*, the supermassive black hole at the center of the Milky Way.
  {"SGR A*", "BLACK HOLE", {sexagesimal(17, 45, 40.04), -sexagesimal(29, 0, 28.1), 26700.0}}
};
static_assert(sizeof(catalog) / sizeof(catalog[0]) == STAR_CATALOG_COUNT, "STAR_CATALOG_COUNT must match the catalog");

/*
Function to get an object from the star catalog
Parameters:
- index: The object's place in the catalog, from 0 up to STAR_CATALOG_COUNT - 1
Returns:
- The catalog object
*/
const CatalogObject &starCatalogObject(uint8_t index)
{
  return catalog[index];
}
