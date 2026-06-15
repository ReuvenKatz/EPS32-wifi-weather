# ESP32 WiFi Weather Display — Project Guide

## What This Project Does

This project turns an ESP32 microcontroller into a live weather station for Haifa.
Every 10 minutes it connects to the internet, fetches real weather and air quality
data, and displays it on a small OLED screen:

```
--- Haifa ---
Temp:  24.3 C
Wind:  12.5 km/h
PM2.5: 8.1 ug/m3
AQI:   36 Fair
```

No subscriptions, no API keys, no cost — it uses the free Open-Meteo service.

---

## Hardware

| Part | Details |
|------|---------|
| Microcontroller | ESP32 DevKit (any standard 38-pin board) |
| Display | SSD1306 OLED, 128×64 pixels, I2C interface |
| Connection | USB to computer (for power and programming) |

### How the OLED is wired to the ESP32

| OLED pin | ESP32 pin |
|----------|-----------|
| VCC | 3.3V |
| GND | GND |
| SCL | GPIO 22 |
| SDA | GPIO 21 |

**Important:** The OLED I2C address on this module is **0x3C**.
Some modules use 0x3D — if you swap the display, try both.

---

## How the Code Works (non-technical)

Think of the program as having two phases:

### Phase 1 — Startup (`setup` function, runs once)
1. Turn on the OLED screen
2. Show "Connecting..." on screen
3. Connect to WiFi (network: AndroidAP)
4. Fetch weather + air quality data from the internet
5. Show the data on screen

### Phase 2 — Ongoing (`loop` function, repeats forever)
- Every 10 minutes: fetch new data and refresh the screen
- If WiFi drops: show "WiFi lost..." and try to reconnect every 5 seconds

### How data is fetched
The ESP32 makes two HTTPS requests (like a web browser visiting a website):

1. **Weather** → `api.open-meteo.com` → returns temperature and wind speed
2. **Air quality** → `air-quality-api.open-meteo.com` → returns PM2.5 and AQI

The response arrives as JSON (structured text), which the ArduinoJson library
reads and extracts the numbers from.

### Why there is a retry for weather
The first HTTPS connection after boot sometimes fails on ESP32 because
establishing a secure connection (SSL) takes longer than expected. The code
automatically retries once after a 2-second pause.

---

## Files in This Project

| File | Purpose |
|------|---------|
| `src/main.cpp` | All the program code |
| `platformio.ini` | Build settings and library list |
| `.gitignore` | Tells git which files to ignore (build output) |
| `CLAUDE.md` | This document |

---

## Build Environment

**Tool:** PlatformIO (VS Code extension)
**Platform version:** `espressif32@6.9.0` — pinned to this specific version intentionally.

> Why pinned? The latest ESP32 platform (version 3.x) has a rewritten I2C driver
> that caused the OLED to fail silently. Version 6.9.0 uses the older, stable
> driver. Do not change this version unless you have a specific reason.

**Libraries used:**

| Library | What it does |
|---------|-------------|
| `Adafruit SSD1306` | Controls the OLED display |
| `Adafruit GFX` | Drawing and text on the display |
| `ArduinoJson` | Reads the JSON data from the weather API |
| `WiFi`, `WiFiClientSecure`, `HTTPClient` | Built into ESP32, handles internet connection |

---

## Key Settings You Might Want to Change

All of these are near the top of `src/main.cpp`:

```cpp
const char* SSID     = "AndroidAP";   // Your WiFi network name
const char* PASSWORD = "hpdz6539";    // Your WiFi password
```

```cpp
// Haifa coordinates — change these for a different city
"?latitude=32.8&longitude=34.99"
```

To find coordinates for another city, search "latitude longitude [city name]"
on Google. For example, Tel Aviv is approximately `32.07, 34.78`.

```cpp
const unsigned long FETCH_INTERVAL = 600000; // 10 minutes in milliseconds
```
600000 = 10 minutes. Change to 300000 for 5 minutes, 1800000 for 30 minutes.

---

## Lessons Learned (Important for Future Projects)

### 1. Always test hardware alone before combining with other code
The OLED worked when tested alone ("Hello Tulu" test) but failed when combined
with WiFi code. Isolating components first saves hours of debugging.

### 2. Find the I2C address before writing application code
Run a simple I2C scanner sketch first to find which address your OLED uses
(0x3C or 0x3D). One line wrong here causes the screen to stay blank.

### 3. The serial monitor and upload cannot share the port
You cannot upload new code while the serial monitor is open — they both use
COM3. Always close the monitor before uploading.

### 4. Double Wire.begin() breaks I2C on new ESP32 cores
Calling `Wire.begin()` manually AND letting the Adafruit library call it
internally causes `ESP_ERR_INVALID_STATE` on ESP32 Arduino 3.x.
The fix: let the library handle it, don't call `Wire.begin()` yourself.

### 5. The first HTTPS request after boot often fails
This is a known ESP32 behaviour. Always add a retry for the first network call.

---

## Ideas for Extending This Project

### Easy additions (same hardware)
- **Humidity and rainfall** — Open-Meteo also provides these; just add
  `&current=relative_humidity_2m,precipitation` to the weather URL
- **Sunrise / sunset times** — Add `&daily=sunrise,sunset` to the weather URL
- **Weather icon** — Draw a simple bitmap sun/cloud/rain on the OLED based
  on the `weathercode` field returned by Open-Meteo
- **Multiple cities** — Cycle through cities every few seconds

### Medium additions (small hardware change)
- **Bigger display** — Replace the SSD1306 with a larger I2C display
  (e.g. 128×128 or a colour TFT) for more data on screen
- **Button to switch views** — Add a pushbutton on any GPIO to toggle between
  weather view and air quality view
- **LED air quality indicator** — Connect an RGB LED; green = Good, yellow = Fair,
  red = Poor, based on AQI value

### Advanced additions
- **Web dashboard** — Serve a webpage from the ESP32 itself so anyone on the
  same WiFi can see the data in a browser (ESP32 can be both a WiFi client
  and a web server simultaneously)
- **Data logging** — Save readings to an SD card or send them to Google Sheets
  via a free webhook service
- **Alert system** — Send a notification to your phone when AQI exceeds a
  threshold, using a free service like Ntfy or Pushover

---

## How to Upload the Program

1. Make sure the WiFi hotspot (AndroidAP) is **on**
2. Make sure the serial monitor is **closed**
3. Click the **Upload** arrow in PlatformIO (bottom toolbar in VS Code)
4. Wait ~25 seconds for the upload to complete
5. The ESP32 resets automatically and starts running

If upload fails with "port busy": open the VS Code terminal and press Ctrl+C
in any PlatformIO terminal tab that is running.

## How to See Debug Output

Click the **Monitor** plug icon in PlatformIO after uploading.
You will see lines like:
```
Connected! IP: 10.210.46.237
Weather: 24.3 C, 12.5 km/h
AQ: PM2.5=8.1, AQI=36 (Fair)
```

---

## GitHub Repository

This project is saved at:
**https://github.com/ReuvenKatz/EPS32-wifi-weather**

To save future changes:
```
git add src/main.cpp
git commit -m "describe what you changed"
git push
```
