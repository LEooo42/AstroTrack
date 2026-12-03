#include "storage.h"
#include <Preferences.h>

const char PREFERENCES_NAMESPACE[] = "astrotrack"; //name of the namespace used for storing preferences

/*
Function to read a saved value from storage
Parameters:
- key: The key under which the value is stored
- buffer: A pointer to the buffer where the read value will be stored
- size: The size of the value to read in bytes
Returns:
- true if the value was successfully read, false otherwise
*/
bool storageReadBytes(const char *key, void *buffer, size_t size)
{
  Preferences preferences;
  if (!preferences.begin(PREFERENCES_NAMESPACE, true))
  {
    return false;
  }

  const bool found = preferences.isKey(key) && preferences.getBytes(key, buffer, size) == size;
  preferences.end();
  return found;
}

/*
Function to save a value to storage
Parameters:
- key: The key under which the value will be stored
- buffer: A pointer to the buffer containing the value to save
- size: The size of the value to save in bytes
Returns:
- true if the value was successfully saved, false otherwise
*/
bool storageWriteBytes(const char *key, const void *buffer, size_t size)
{
  Preferences preferences;
  if (!preferences.begin(PREFERENCES_NAMESPACE))
  {
    return false;
  }

  const bool saved = preferences.putBytes(key, buffer, size) == size;
  preferences.end();
  return saved;
}
