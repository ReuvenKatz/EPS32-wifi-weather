#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const char* SSID     = "AndroidAP";
const char* PASSWORD = "hpdz6539";

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET   -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Haifa coordinates
const char* WEATHER_URL =
  "https://api.open-meteo.com/v1/forecast"
  "?latitude=32.8&longitude=34.99"
  "&current=temperature_2m,wind_speed_10m";

const char* AQ_URL =
  "https://air-quality-api.open-meteo.com/v1/air-quality"
  "?latitude=32.8&longitude=34.99"
  "&current=pm2_5,european_aqi";

const unsigned long FETCH_INTERVAL = 600000; // refresh every 10 minutes
unsigned long lastFetch = 0;

float temperature = 0;
float windspeed   = 0;
float pm25        = 0;
int   aqi         = 0;

const char* aqiLabel(int v) {
  if (v <= 20) return "Good";
  if (v <= 40) return "Fair";
  if (v <= 60) return "Moderate";
  if (v <= 80) return "Poor";
  return "Very Poor";
}

void showWeather() {
  display.clearDisplay();
  display.setCursor(0, 0);

  display.println("--- Haifa ---");

  display.print("Temp:  ");
  display.print(temperature, 1);
  display.println(" C");

  display.print("Wind:  ");
  display.print(windspeed, 1);
  display.println(" km/h");

  display.print("PM2.5: ");
  display.print(pm25, 1);
  display.println(" ug/m3");

  display.print("AQI:   ");
  display.print(aqi);
  display.print(" ");
  display.println(aqiLabel(aqi));

  display.display();
}

bool fetchWeather() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  http.begin(client, WEATHER_URL);
  int code = http.GET();
  if (code != 200) {
    Serial.printf("Weather HTTP error: %d\n", code);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();
  Serial.println("Weather response: " + body.substring(0, 100));
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    Serial.printf("Weather JSON error: %s\n", err.c_str());
    return false;
  }
  temperature = doc["current"]["temperature_2m"].as<float>();
  windspeed   = doc["current"]["wind_speed_10m"].as<float>();
  Serial.printf("Weather: %.1f C, %.1f km/h\n", temperature, windspeed);
  return true;
}

bool fetchAirQuality() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  http.begin(client, AQ_URL);
  int code = http.GET();
  if (code != 200) {
    Serial.printf("AQ HTTP error: %d\n", code);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();
  Serial.println("AQ response: " + body.substring(0, 100));
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    Serial.printf("AQ JSON error: %s\n", err.c_str());
    return false;
  }
  pm25 = doc["current"]["pm2_5"].as<float>();
  aqi  = doc["current"]["european_aqi"].as<int>();
  Serial.printf("AQ: PM2.5=%.1f, AQI=%d (%s)\n", pm25, aqi, aqiLabel(aqi));
  return true;
}

void fetchAndDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Fetching data...");
  display.display();

  if (!fetchWeather()) {
    Serial.println("Retrying weather...");
    delay(2000);
    fetchWeather();
  }
  delay(1000);
  fetchAirQuality();
  showWeather();
}

void setup() {
  Serial.begin(115200);
  delay(500);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 init failed!");
    while (true) delay(1000);
  }
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Connecting...");
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() != WL_CONNECTED) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi failed!");
    display.display();
    return;
  }

  Serial.printf("\nConnected! IP: %s\n", WiFi.localIP().toString().c_str());
  fetchAndDisplay();
  lastFetch = millis();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost. Reconnecting...");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi lost...");
    display.display();
    WiFi.reconnect();
    delay(5000);
    return;
  }

  if (millis() - lastFetch >= FETCH_INTERVAL) {
    fetchAndDisplay();
    lastFetch = millis();
  }
}
