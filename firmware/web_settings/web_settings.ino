// Wi-Fi provisioning over Improv Serial (USB). Use https://www.improv-wifi.com in Chrome or Edge.
// Credentials are saved to flash and reused at boot. Hold BOOT for 3 s to forget them.
//
// Once on Wi-Fi it serves a small settings page (MQTT broker etc.) at http://trackstatuslights.local/
// or the device IP shown on the serial console. Settings are saved to flash.
//
// LED: blue = waiting for credentials, yellow = connecting, green = connected, red = connect failed
#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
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

constexpr char HOSTNAME[] = "trackstatuslights";

Adafruit_NeoPixel led(1, LED_PIN, NEO_GRB + NEO_KHZ800);
Preferences prefs;     // namespace "wifi": credentials, cleared by the BOOT button
Preferences settings;  // namespace "config": app settings, kept when Wi-Fi is forgotten
WebServer server(80);
bool serverStarted = false;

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

const char PAGE_HEAD[] PROGMEM =
    "<!doctype html><html><head><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Track Status Lights</title>"
    "<style>body{font-family:sans-serif;max-width:26em;margin:1em auto;padding:0 1em}"
    "label{display:block;margin-top:.8em}input{width:100%;box-sizing:border-box;padding:.4em}"
    "button{margin-top:1.2em;padding:.5em 1.2em}.ok{color:#080}</style></head><body>"
    "<h1>Track Status Lights</h1>";

String htmlEscape(const String &text) {
  String out;
  out.reserve(text.length() + 8);
  for (char c : text) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

void addField(String &page, const char *label, const char *name, const String &value, const char *type = "text",
              const char *extra = "") {
  page += "<label>";
  page += label;
  page += "<input type=";
  page += type;
  page += " name=";
  page += name;
  page += " value=\"";
  page += htmlEscape(value);
  page += "\" ";
  page += extra;
  page += "></label>";
}

void handleRoot() {
  bool saved = server.hasArg("saved");

  String page;
  page.reserve(2048);
  page += FPSTR(PAGE_HEAD);
  if (saved) page += "<p class=ok>Settings saved.</p>";
  page += "<form method=post action=/save><h2>MQTT</h2>";
  addField(page, "Broker host / IP", "mqtt_host", settings.getString("mqtt_host", ""), "text", "required maxlength=63");
  addField(page, "Port", "mqtt_port", String(settings.getUShort("mqtt_port", 1883)), "number",
           "min=1 max=65535 required");
  addField(page, "Username (optional)", "mqtt_user", settings.getString("mqtt_user", ""), "text",
           "maxlength=63 autocomplete=off");
  // Password is never sent back to the browser; leave blank to keep the stored one
  addField(page, "Password (blank = keep current)", "mqtt_pass", "", "password", "maxlength=63 autocomplete=new-password");
  addField(page, "Start light topic", "mqtt_topic", settings.getString("mqtt_topic", "trackstatuslights/start"), "text",
           "required maxlength=127");
  page += "<button>Save</button></form></body></html>";

  server.send(200, "text/html", page);
}

void handleSave() {
  String host = server.arg("mqtt_host");
  String topic = server.arg("mqtt_topic");
  long port = server.arg("mqtt_port").toInt();
  host.trim();
  topic.trim();

  if (host.length() == 0 || host.length() > 63 || topic.length() == 0 || topic.length() > 127 || port < 1 ||
      port > 65535) {
    server.send(400, "text/plain", "Invalid settings");
    return;
  }

  settings.putString("mqtt_host", host);
  settings.putUShort("mqtt_port", port);
  settings.putString("mqtt_user", server.arg("mqtt_user").substring(0, 63));
  if (server.arg("mqtt_pass").length() > 0) settings.putString("mqtt_pass", server.arg("mqtt_pass").substring(0, 63));
  settings.putString("mqtt_topic", topic);
  Serial.printf("Settings: MQTT %s:%ld, topic %s\n", host.c_str(), port, topic.c_str());

  // Redirect so a browser refresh does not resubmit the form
  server.sendHeader("Location", "/?saved=1");
  server.send(303);
}

// Starts the web server once Wi-Fi is up, whether from saved credentials or Improv
void startServerIfConnected() {
  if (serverStarted || WiFi.status() != WL_CONNECTED) return;

  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.begin();
  serverStarted = true;
  Serial.printf("Web: settings at http://%s.local/ or http://%s/\n", HOSTNAME, WiFi.localIP().toString().c_str());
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
  settings.begin("config", false);
  WiFi.setHostname(HOSTNAME);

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
  startServerIfConnected();
  if (serverStarted) server.handleClient();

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
