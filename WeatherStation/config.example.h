// Copy this file to config.h (same folder) and fill in your own values.
// config.h is listed in .gitignore, so your password never goes to GitHub.
#pragma once

// ---------- Wi-Fi (2.4 GHz network) ----------
const char *WIFI_SSID     = "YOUR_NETWORK";
const char *WIFI_PASSWORD = "YOUR_PASSWORD";

// ---------- Weather location ----------
// Latitude and longitude (Google Maps > right-click on the map)
const float LATITUDE  = -23.5505;   // example: São Paulo
const float LONGITUDE = -46.6333;

// ---------- Time zone ----------
const long GMT_OFFSET = -3 * 3600;  // UTC-3
const int  DST_OFFSET = 0;          // no daylight saving time
