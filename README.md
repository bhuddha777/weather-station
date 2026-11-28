# Weather Station

A mini weather station built with an **ESP32-C3 Super Mini** and a **2.25" ST7789P3 TFT (76x284)**, designed to be embedded in a power strip and powered from its 5 V USB output.

It shows four colored boxes in a 2x2 grid:

| Label | Data | Source |
|---|---|---|
| TEMP | Temperature (°C) | [Open-Meteo](https://open-meteo.com) |
| UMID | Relative humidity (%) | Open-Meteo |
| SENS | Feels-like temperature (°C) | Open-Meteo |
| HORA | Time (HH:MM, blinking colon) | NTP |

The on-screen labels are in Portuguese; change `LABELS` in the sketch if you prefer others (4 characters each).

No sensors and no API key are needed. Weather comes from Open-Meteo (free, no sign-up) and refreshes every 10 minutes, or after 1 minute if a request fails. Wi-Fi reconnects on its own if it drops.

## Hardware

- ESP32-C3 Super Mini
- 2.25" ST7789P3 76x284 TFT module (8 pins: GND, VCC, SCL, SDA, RST, DC, CS, BL)
- 5 V supply (USB charger or the USB output of a power strip)

## Wiring

| Display | ESP32-C3 |
|---|---|
| GND | G |
| VCC | 3V3 |
| SCL | GPIO 4 |
| SDA | GPIO 6 |
| RST | GPIO 10 |
| DC | GPIO 3 |
| CS | GPIO 7 |
| BL | **G (GND)** |

Power: 5 V from the supply to the ESP's **5V** pin, ground to **G**.

### Gotchas

- **Active-low backlight:** on this module BL turns the backlight on when pulled **low**. With BL on 3.3 V the image is barely visible; tie BL to GND.
- **Display VCC on 3.3 V:** the module has its own regulator and accepts 5 V, but that only makes the regulator run hot. Brightness is the same on 3.3 V.
- **Don't power from the pins and USB at the same time:** most C3 Super Mini boards have no diode between the two. Disconnect the external supply before flashing.
- **C3 Super Mini Wi-Fi:** the antenna on these boards often fails at full power; the sketch uses `WiFi.setTxPower(WIFI_POWER_8_5dBm)`.
- Avoid GPIO 2, 8 and 9 (strapping pins) and 20/21 (UART) for other connections.
- If you build it into a power strip: solder with it unplugged, take 5 V and GND only from the USB output side, and insulate the board from the 110/220 V contacts.

## Setup

1. In the Arduino IDE, install:
   - Boards: **esp32** by Espressif, version 3.x
   - Library: **GFX Library for Arduino** by moononournation
2. Copy `WeatherStation/config.example.h` to `WeatherStation/config.h` and fill in:
   - Wi-Fi network name and password (2.4 GHz)
   - latitude and longitude of your location
   - time zone (default: UTC-3)
3. Board: **ESP32C3 Dev Module**, with **USB CDC On Boot: Enabled** (so the serial monitor works over USB).
4. Upload, then open the serial monitor at 115200 baud to follow the connection and readings.

`config.h` is in `.gitignore`, so your password never ends up in the repository.

## Display tuning

At the top of `WeatherStation.ino`:

- `ROTATION = 1`: set to `3` if the image is upside down.
- `INVERT_COLORS = false`: set to `true` if the background turns white.
- Offsets `82, 18`: the ST7789 RAM is 240x320 and the visible 76x284 area sits in the middle. Adjust them if a noisy stripe appears along an edge.

## Memory usage

About 1.18 MB (90%) of the default 1.3 MB app partition.
