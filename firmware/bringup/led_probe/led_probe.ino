// Test sketch: finds which GPIO (if any) controls an unidentified LED.
// Drives each candidate pin HIGH for 2 s, then LOW for 2 s, printing the pin number.
// Skipped: 8 (NeoPixel), 9 (BOOT), 12/13 (USB), 24-30 (SPI flash).
constexpr uint8_t PINS[] = {0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23};
constexpr uint32_t STEP_MS = 2000;

void setup() {
  Serial.begin(115200);
  neopixelWrite(8, 0, 0, 0);  // onboard NeoPixel off
}

void loop() {
  for (uint8_t pin : PINS) {
    pinMode(pin, OUTPUT);

    digitalWrite(pin, HIGH);
    Serial.printf("GPIO%u HIGH\n", pin);
    delay(STEP_MS);

    digitalWrite(pin, LOW);
    Serial.printf("GPIO%u LOW\n", pin);
    delay(STEP_MS);

    pinMode(pin, INPUT);
  }
  Serial.println("--- sweep done, restarting ---");
}
