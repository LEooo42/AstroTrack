#include "wifiManager.h"
#include <WiFi.h>
#include "../system/config.h"

/*
Function to start the WiFi connection using the SSID and password defined in config.h
Parameters:
- None
Returns:
- None
*/
void wifiBegin()
{
  if (WIFI_SSID[0] != '\0')
  {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

/*
Function to check if the device is connected to the WiFi network
Parameters:
- None
Returns:
- true if connected, false otherwise
*/
bool wifiConnected()
{
  return WiFi.status() == WL_CONNECTED;
}

/*
Function to get the name of the connected network or the configured one while offline
Parameters:
- None
Returns:
- The SSID of the connected network or the configured SSID
*/
String wifiNetworkName()
{
  return wifiConnected() ? WiFi.SSID() : String(WIFI_SSID);
}

/*
Function to get the local IP address of the device
Parameters:
- None
Returns:
- The local IP address as a String
*/
String wifiLocalIp()
{
  return WiFi.localIP().toString();
}

/*
Function to get the signal strength in dBm
Parameters:
- None
Returns:
- The signal strength in dBm as a long
*/
long wifiSignalDbm()
{
  return WiFi.RSSI();
}