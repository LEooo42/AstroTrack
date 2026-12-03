#pragma once
#include <stddef.h>

/* Reads a saved value. Fails unless the key exists and holds exactly `size` bytes. */
bool storageReadBytes(const char *key, void *buffer, size_t size);

/* Saves a value, replacing any previous value under the same key. */
bool storageWriteBytes(const char *key, const void *buffer, size_t size);
