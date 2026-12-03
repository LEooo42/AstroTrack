#pragma once
#include <stdint.h>
#include "astronomyEngine.h"

/* A famous object outside the solar system */
struct CatalogObject
{
  const char *name;  // in capitals, as shown on screen
  const char *kind;  // STAR, GALAXY or BLACK HOLE
  FixedObject position;
};

constexpr uint8_t STAR_CATALOG_COUNT = 4;

/* The catalog object at `index`, from 0 up to STAR_CATALOG_COUNT - 1 */
const CatalogObject &starCatalogObject(uint8_t index);
