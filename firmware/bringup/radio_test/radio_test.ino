// Test sketch: Wi-Fi + BLE running together, with status shown on the onboard LED.
// Without secrets.h it only scans for networks; with it, it also connects.
//
// LED: blue = Wi-Fi scan, yellow = connecting, green = connected,
//      red = Wi-Fi failed, purple = BLE scan, white flash = cycle done
#include <Adafruit_NeoPixel.h>
#include <NimBLEDevice.h>
#include <WiFi.h>

#if __has_include("secrets.h")
#include "secrets.h"
#define HAVE_WIFI_CREDENTIALS 1
#endif

constexpr uint8_t ONBOARD_PIN = 8;
constexpr uint8_t BRIGHTNESS = 32;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t BLE_SCAN_MS = 5000;

Adafruit_NeoPixel led(1, ONBOARD_PIN, NEO_GRB + NEO_KHZ800);

void showColour(uint8_t r, uint8_t g, uint8_t b) {
  led.setPixelColor(0, led.Color(r, g, b));
  led.show();
}

void scanWifi() {
  showColour(0, 0, 255);
  int count = WiFi.scanNetworks();
  Serial.printf("Wi-Fi: %d networks found\n", count);
  for (int i = 0; i < count && i < 10; i++) {
    Serial.printf("  %-32s %4d dBm  ch%d\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
  }
  WiFi.scanDelete();
}

void connectWifi() {
#ifdef HAVE_WIFI_CREDENTIALS
  if (WiFi.status() == WL_CONNECTED) return;

  showColour(255, 160, 0);
  Serial.printf("Wi-Fi: connecting to %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    showColour(0, 255, 0);
    Serial.printf("Wi-Fi: connected, IP %s, RSSI %d dBm\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    showColour(255, 0, 0);
    Serial.println("Wi-Fi: connection failed");
  }
#else
  Serial.println("Wi-Fi: no secrets.h, skipping connect (scan only)");
#endif
}

void scanBle() {
  showColour(160, 0, 255);
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  NimBLEScanResults results = scan->getResults(BLE_SCAN_MS, false);

  Serial.printf("BLE: %d devices found\n", results.getCount());
  for (int i = 0; i < results.getCount() && i < 10; i++) {
    const NimBLEAdvertisedDevice* device = results.getDevice(i);
    Serial.printf("  %s  %4d dBm  %s\n", device->getAddress().toString().c_str(),
                  device->getRSSI(), device->getName().c_str());
  }
  scan->clearResults();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  led.begin();
  led.setBrightness(BRIGHTNESS);

  WiFi.mode(WIFI_STA);
  NimBLEDevice::init("");
}

void loop() {
  Serial.println("--- cycle ---");
  scanWifi();
  connectWifi();
  scanBle();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Wi-Fi still connected after BLE scan, RSSI %d dBm\n", WiFi.RSSI());
  }

  showColour(255, 255, 255);
  delay(500);
}
