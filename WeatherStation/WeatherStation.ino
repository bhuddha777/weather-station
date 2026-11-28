#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include <string.h>
#include <Arduino_GFX_Library.h>

#define BLACK   0x0000
#define WHITE   0xFFFF
#define CYAN    0x07FF
#define YELLOW  0xFFE0
#define GREEN   0x07E0
#define ORANGE  0xFD20

// Wi-Fi credentials and location live in config.h (copy config.example.h to config.h)
#include "config.h"

// ---------- Display pins ----------
#define TFT_SCK   4
#define TFT_MOSI  6
#define TFT_CS    7
#define TFT_DC    3
#define TFT_RST   10

Arduino_DataBus *bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, -1, FSPI);
// 2.25" ST7789P3 76x284: the controller has 240x320 RAM and the visible area sits in the middle
// (column offset (240-76)/2 = 82, row offset (320-284)/2 = 18).
// Rotation 1 = landscape; if the image is upside down, use 3.
// If a noisy stripe shows up along an edge, adjust the 82/18 offsets.
const uint8_t ROTATION = 1;
// This panel shows correct colors without inversion; if the background turns white, set to true.
const bool INVERT_COLORS = false;
Arduino_GFX *gfx = new Arduino_ST7789(bus, TFT_RST, ROTATION, INVERT_COLORS, 76, 284, 82, 18, 82, 18);
const int16_t SCREEN_W = 284;
const int16_t SCREEN_H = 76;

// ---------- 4 boxes in a 2x2 grid: small label on the left, large value on the right ----------
const int16_t MARGIN = 2;
const int16_t BOX_W = (SCREEN_W - 3 * MARGIN) / 2;   // 139 px
const int16_t BOX_H = (SCREEN_H - 3 * MARGIN) / 2;   // 35 px
const uint8_t LABEL_SIZE = 1;                        // 6x8 px per character
const uint8_t VALUE_SIZE = 3;                        // 18x24 px per character
const int16_t PADDING = 6;
const int16_t VALUE_X0 = PADDING + 4 * 6 * LABEL_SIZE + 2;   // where the value area starts

enum Box { BOX_TEMP, BOX_HUMIDITY, BOX_FEELS_LIKE, BOX_TIME, NUM_BOXES };
// On-screen labels (4 characters each)
const char *LABELS[NUM_BOXES] = { "TEMP", "UMID", "SENS", "HORA" };
const uint16_t COLORS[NUM_BOXES] = { CYAN, GREEN, YELLOW, ORANGE };
char drawnValue[NUM_BOXES][12];

// ---------- Weather from the internet (Open-Meteo: free, no API key) ----------
float temperature = NAN;
float humidity = NAN;
float feelsLike = NAN;
unsigned long lastWeather = 0;
bool weatherTried = false;
unsigned long weatherInterval = 0;          // 10 min after success, 1 min after failure
const unsigned long WEATHER_OK = 10UL * 60 * 1000;
const unsigned long WEATHER_FAILED = 60UL * 1000;

// ---------- Clock ----------
unsigned long lastClock = 0;
bool colonOn = true;

// If Wi-Fi drops, try to reconnect every 30 seconds
unsigned long lastWiFiAttempt = 0;
void checkWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWiFiAttempt < 30000) return;
  lastWiFiAttempt = millis();
  Serial.println("Reconnecting Wi-Fi...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
}

// Downloads a web page; returns "" on failure
String download(const String &url) {
  HTTPClient http;
  http.setTimeout(5000);
  http.begin(url);
  int code = http.GET();
  String body = (code == 200) ? http.getString() : "";
  http.end();
  Serial.printf("GET %s -> %d\n", url.c_str(), code);
  return body;
}

// Finds "key" in the JSON starting at position "from" and reads the number right after it
bool numberAfter(const String &json, int from, const char *key, float &out) {
  if (from < 0) return false;
  int i = json.indexOf(key, from);
  if (i < 0) return false;
  i += strlen(key);
  while (i < (int)json.length() && json[i] == ' ') i++;
  if (i >= (int)json.length() || json[i] == 'n') return false;  // "null"
  out = json.substring(i, i + 16).toFloat();
  return true;
}

bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return false;

  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(LATITUDE, 4) +
               "&longitude=" + String(LONGITUDE, 4) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature"
               "&timezone=auto";
  String json = download(url);
  if (json.length() == 0) return false;

  // The same names also appear in "current_units", so search inside the "current" block
  int current = json.indexOf("\"current\":{");
  float t, h, f;
  bool ok = numberAfter(json, current, "\"temperature_2m\":", t) &&
            numberAfter(json, current, "\"relative_humidity_2m\":", h) &&
            numberAfter(json, current, "\"apparent_temperature\":", f);
  if (!ok) return false;
  temperature = t;
  humidity = h;
  feelsLike = f;
  Serial.printf("Weather: %.1f C, %.0f %%, feels like %.1f C\n", t, h, f);
  return true;
}

void checkWeather() {
  if (weatherTried && millis() - lastWeather < weatherInterval) return;
  weatherTried = true;
  lastWeather = millis();
  weatherInterval = fetchWeather() ? WEATHER_OK : WEATHER_FAILED;
}

int16_t boxX(Box b) { return MARGIN + (b % 2) * (BOX_W + MARGIN); }
int16_t boxY(Box b) { return MARGIN + (b / 2) * (BOX_H + MARGIN); }

void drawFrame(Box b) {
  gfx->drawRoundRect(boxX(b), boxY(b), BOX_W, BOX_H, 6, COLORS[b]);
  gfx->drawRoundRect(boxX(b) + 1, boxY(b) + 1, BOX_W - 2, BOX_H - 2, 5, COLORS[b]);
  // Small label, vertically centered, aligned to the left
  gfx->setTextColor(COLORS[b]);
  gfx->setTextSize(LABEL_SIZE);
  gfx->setCursor(boxX(b) + PADDING, boxY(b) + (BOX_H - 8 * LABEL_SIZE) / 2);
  gfx->print(LABELS[b]);
  drawnValue[b][0] = '\0';
}

// Redraws the value (right-aligned) only when it changes; with the same length it overwrites in place (no flicker)
void updateValue(Box b, const char *value) {
  if (strcmp(value, drawnValue[b]) == 0) return;
  int16_t y = boxY(b) + (BOX_H - 8 * VALUE_SIZE) / 2;
  if (strlen(value) != strlen(drawnValue[b])) {
    gfx->fillRect(boxX(b) + VALUE_X0, y, BOX_W - VALUE_X0 - 3, 8 * VALUE_SIZE, BLACK);
  }
  int16_t width = strlen(value) * 6 * VALUE_SIZE;
  gfx->setTextColor(COLORS[b], BLACK);
  gfx->setTextSize(VALUE_SIZE);
  gfx->setCursor(boxX(b) + BOX_W - PADDING - width, y);
  gfx->print(value);
  strncpy(drawnValue[b], value, sizeof(drawnValue[b]) - 1);
}

void showWeather() {
  char text[12];
  if (isnan(temperature)) snprintf(text, sizeof(text), "--");
  else snprintf(text, sizeof(text), "%.1fC", temperature);
  updateValue(BOX_TEMP, text);

  if (isnan(humidity)) snprintf(text, sizeof(text), "--");
  else snprintf(text, sizeof(text), "%.0f%%", humidity);
  updateValue(BOX_HUMIDITY, text);

  if (isnan(feelsLike)) snprintf(text, sizeof(text), "--");
  else snprintf(text, sizeof(text), "%.1fC", feelsLike);
  updateValue(BOX_FEELS_LIKE, text);
}

void updateClock() {
  if (millis() - lastClock < 1000) return;
  lastClock = millis();

  struct tm info;
  char text[12];
  if (!getLocalTime(&info, 0)) {
    snprintf(text, sizeof(text), "--:--");   // no time from NTP yet
  } else {
    colonOn = !colonOn;
    snprintf(text, sizeof(text), colonOn ? "%02d:%02d" : "%02d %02d", info.tm_hour, info.tm_min);
  }
  updateValue(BOX_TIME, text);
}

void setup() {
  Serial.begin(115200);

  gfx->begin();
  gfx->fillScreen(BLACK);
  gfx->setTextWrap(false);
  for (int b = 0; b < NUM_BOXES; b++) drawFrame((Box)b);
  showWeather();
  updateClock();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  // The C3 Super Mini antenna fails at full power; 8.5 dBm works on most boards
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(250);
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? "Wi-Fi connected" : "Wi-Fi failed (will keep retrying)");

  // Sync time over NTP (the ESP32 keeps re-syncing in the background)
  configTime(GMT_OFFSET, DST_OFFSET, "pool.ntp.org", "a.st1.ntp.br");
}

void loop() {
  checkWeather();
  showWeather();
  updateClock();
  checkWiFi();
}
