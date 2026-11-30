// Test sketch: cycles the onboard WS2812 (GPIO8) through colours and prints to USB serial.
// Set EXTERNAL_LEDS > 0 and EXTERNAL_PIN to also drive an external NeoPixel strip.
#include <Adafruit_NeoPixel.h>

constexpr uint8_t ONBOARD_PIN = 8;
constexpr uint8_t EXTERNAL_PIN = 4;
constexpr uint16_t EXTERNAL_LEDS = 0;
constexpr uint8_t BRIGHTNESS = 32;

Adafruit_NeoPixel onboard(1, ONBOARD_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel external(EXTERNAL_LEDS, EXTERNAL_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  onboard.begin();
  onboard.setBrightness(BRIGHTNESS);
  if (EXTERNAL_LEDS > 0) {
    external.begin();
    external.setBrightness(BRIGHTNESS);
  }
}

void loop() {
  static uint16_t hue = 0;
  uint32_t colour = Adafruit_NeoPixel::gamma32(Adafruit_NeoPixel::ColorHSV(hue));

  onboard.setPixelColor(0, colour);
  onboard.show();
  if (EXTERNAL_LEDS > 0) {
    external.fill(colour);
    external.show();
  }

  Serial.printf("hue=%u\n", hue);
  hue += 2048;
  delay(100);
}
