#pragma once

/* WiFi Configuration */
const char WIFI_SSID[] = "Center-Free";
const char WIFI_PASSWORD[] = "";

/* System Configuration */
const char LOCAL_TIMEZONE[] = "IST-2IDT,M3.4.4/26,M10.5.0";
const char NTP_SERVER[] = "pool.ntp.org";

/* Observer site used for sky positions until the GPS module is connected.
   Degrees north and east, elevation in meters. Placeholder: Tel Aviv. */
const double SITE_LATITUDE = 32.0853;
const double SITE_LONGITUDE = 34.7818;
const double SITE_ELEVATION = 30.0;
