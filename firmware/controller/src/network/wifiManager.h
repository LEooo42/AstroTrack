#pragma once
#include <Arduino.h>

/* Starts joining the network set in config.h */
void wifiBegin();

/* Checks if the device is connected to the WiFi network */
bool wifiConnected();

/* The connected networks name */
String wifiNetworkName();

/* Get the local IP address */
String wifiLocalIp();

/* Get the signal strength in dBm */
long wifiSignalDbm();