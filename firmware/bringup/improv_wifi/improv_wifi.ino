// Wi-Fi provisioning over Improv Serial (USB). Use https://www.improv-wifi.com in Chrome or Edge.
// Credentials are saved to flash and reused at boot. Hold BOOT for 3 s to forget them.
//
// LED: blue = waiting for credentials, yellow = connecting, green = connected, red = connect failed
#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include <WiFi.h>

#include <improv.h>

constexpr char FIRMWARE_NAME[] = "TrackStatusLights";
constexpr char FIRMWARE_VERSION[] = "0.1.0";
constexpr char CHIP_NAME[] = "ESP32-C6";
constexpr char DEVICE_NAME[] = "Track Status Lights";

constexpr uint8_t LED_PIN = 8;
constexpr uint8_t FORGET_BUTTON_PIN = 9;
constexpr uint8_t BRIGHTNESS = 32;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t FORGET_HOLD_MS = 3000;
constexpr size_t RX_BUFFER_SIZE = 270;  // header (9) + max payload (255) + checksum (1) + margin

Adafruit_NeoPixel led(1, LED_PIN, NEO_GRB + NEO_KHZ800);
Preferences prefs;

improv::State improvState = improv::STATE_AUTHORIZED;
uint8_t rxBuffer[RX_BUFFER_SIZE];
size_t rxPosition = 0;

void showColour(uint8_t r, uint8_t g, uint8_t b) {
  led.setPixelColor(0, led.Color(r, g, b));
  led.show();
}

void showWifiStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    showColour(0, 255, 0);
  } else {
    showColour(0, 0, 255);
  }
}

// Improv Serial frame: "IMPROV", version, type, length, payload, checksum, newline
void sendFrame(uint8_t type, const uint8_t *payload, size_t length) {
  std::vector<uint8_t> frame = {'I', 'M', 'P', 'R', 'O', 'V', improv::IMPROV_SERIAL_VERSION, type,
                                static_cast<uint8_t>(length)};
  frame.insert(frame.end(), payload, payload + length);

  uint8_t checksum = 0;
  for (uint8_t byte : frame) checksum += byte;
  frame.push_back(checksum);
  frame.push_back('\n');

  Serial.write(frame.data(), frame.size());
}

void sendState(improv::State state) {
  improvState = state;
  uint8_t value = state;
  sendFrame(improv::TYPE_CURRENT_STATE, &value, 1);
}

void sendError(improv::Error error) {
  uint8_t value = error;
  sendFrame(improv::TYPE_ERROR_STATE, &value, 1);
}

void sendRpcResponse(improv::Command command, const std::vector<std::string> &strings) {
  // The serial frame has its own checksum, so drop the response's checksum byte
  std::vector<uint8_t> response = improv::build_rpc_response(command, strings, false);
  response.pop_back();
  sendFrame(improv::TYPE_RPC_RESPONSE, response.data(), response.size());
}

bool connectWifi(const char *ssid, const char *password) {
  WiFi.disconnect();
  WiFi.begin(ssid, password);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWi-Fi: connected to %s, IP %s\n", ssid, WiFi.localIP().toString().c_str());
    return true;
  }

  Serial.printf("\nWi-Fi: could not connect to %s\n", ssid);
  WiFi.disconnect();
  return false;
}

void provision(const improv::ImprovCommand &command) {
  sendState(improv::STATE_PROVISIONING);
  showColour(255, 160, 0);

  Serial.printf("\nImprov: provisioning request for %s\n", command.ssid.c_str());
  if (connectWifi(command.ssid.c_str(), command.password.c_str())) {
    Serial.println("Improv: credentials saved");
    prefs.putString("ssid", command.ssid.c_str());
    prefs.putString("password", command.password.c_str());
    sendState(improv::STATE_PROVISIONED);
    sendRpcResponse(improv::WIFI_SETTINGS, {});
  } else {
    showColour(255, 0, 0);
    sendError(improv::ERROR_UNABLE_TO_CONNECT);
    sendState(improv::STATE_AUTHORIZED);
    delay(1000);
  }
  showWifiStatus();
}

void sendWifiNetworks() {
  int count = WiFi.scanNetworks();
  for (int i = 0; i < count; i++) {
    sendRpcResponse(improv::GET_WIFI_NETWORKS,
                    {WiFi.SSID(i).c_str(), String(WiFi.RSSI(i)).c_str(),
                     WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "NO" : "YES"});
  }
  WiFi.scanDelete();
  sendRpcResponse(improv::GET_WIFI_NETWORKS, {});  // empty response ends the list
}

// Returns false so the parser resets and waits for the next frame
bool handleCommand(improv::ImprovCommand command) {
  switch (command.command) {
    case improv::WIFI_SETTINGS:
      provision(command);
      break;
    case improv::GET_CURRENT_STATE:
      sendState(improvState);
      if (improvState == improv::STATE_PROVISIONED) sendRpcResponse(improv::GET_CURRENT_STATE, {});
      break;
    case improv::GET_DEVICE_INFO:
      sendRpcResponse(improv::GET_DEVICE_INFO, {FIRMWARE_NAME, FIRMWARE_VERSION, CHIP_NAME, DEVICE_NAME});
      break;
    case improv::GET_WIFI_NETWORKS:
      sendWifiNetworks();
      break;
    default:
      sendError(improv::ERROR_UNKNOWN_RPC);
      break;
  }
  return false;
}

void readImprovSerial() {
  while (Serial.available() > 0) {
    uint8_t byte = Serial.read();
    bool keepParsing = improv::parse_improv_serial_byte(rxPosition, byte, rxBuffer, handleCommand,
                                                        [](improv::Error error) { sendError(error); });
    if (keepParsing && rxPosition < RX_BUFFER_SIZE - 1) {
      rxBuffer[rxPosition++] = byte;
    } else {
      rxPosition = 0;
    }
  }
}

void forgetCredentialsIfBootHeld() {
  static uint32_t pressedAt = 0;

  if (digitalRead(FORGET_BUTTON_PIN) == HIGH) {
    pressedAt = 0;
    return;
  }
  if (pressedAt == 0) pressedAt = millis();

  if (millis() - pressedAt >= FORGET_HOLD_MS) {
    prefs.clear();
    showColour(255, 0, 0);
    delay(1000);
    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(FORGET_BUTTON_PIN, INPUT_PULLUP);

  led.begin();
  led.setBrightness(BRIGHTNESS);
  showColour(0, 0, 255);

  WiFi.mode(WIFI_STA);
  prefs.begin("wifi", false);

  String ssid = prefs.getString("ssid", "");
  Serial.printf("\nBoot: %s %s, saved network: %s\n", FIRMWARE_NAME, FIRMWARE_VERSION,
                ssid.length() > 0 ? ssid.c_str() : "(none)");
  if (ssid.length() > 0) {
    showColour(255, 160, 0);
    if (connectWifi(ssid.c_str(), prefs.getString("password", "").c_str())) {
      improvState = improv::STATE_PROVISIONED;
    }
  }
  showWifiStatus();
}

void loop() {
  readImprovSerial();
  forgetCredentialsIfBootHeld();

  static uint32_t lastStatusCheck = 0;
  if (millis() - lastStatusCheck > 1000) {
    lastStatusCheck = millis();
    showWifiStatus();
  }

  static uint32_t lastHeartbeat = 0;
  if (millis() - lastHeartbeat > 5000) {
    lastHeartbeat = millis();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("[%lus] Wi-Fi connected, IP %s, RSSI %d dBm\n", millis() / 1000,
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
    } else {
      Serial.printf("[%lus] Wi-Fi not connected, waiting for Improv\n", millis() / 1000);
    }
  }
}
