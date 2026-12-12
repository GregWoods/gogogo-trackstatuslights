// Wi-Fi provisioning over Improv Serial (USB). Use https://www.improv-wifi.com in Chrome or Edge.
// Credentials are saved to flash and reused at boot. Hold BOOT for 3 s to forget them.
//
// Once on Wi-Fi it serves a small settings page (MQTT broker etc.) at http://trackstatuslights.local/
// or the device IP shown on the serial console. Settings are saved to flash.
// It also subscribes to the lapcounter-server `race_state` topic and follows start_lights (0-5).
//
// LED: blue = waiting for credentials, yellow = connecting, green = connected, red = connect failed
//      Race: red = start sequence, green = go / racing, orange = yellow flag
// Strips: two 5-NeoPixel bars, one each side of the bridge, always showing the same pattern.
//         Strip 1 on GPIO20, strip 2 on GPIO19 by default; both changeable on the settings page,
//         along with per-strip invert and an Identify toggle (30% white, first light full red).
//         White/red/green/blue/yellow test pattern at boot, then race patterns (see updateRaceStrip).
#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <mqtt_client.h>

#include <improv.h>

constexpr char FIRMWARE_NAME[] = "TrackStatusLights";
constexpr char FIRMWARE_VERSION[] = "0.1.0";
constexpr char CHIP_NAME[] = "ESP32-C6";
constexpr char DEVICE_NAME[] = "Track Status Lights";

constexpr uint8_t LED_PIN = 8;
constexpr uint8_t FORGET_BUTTON_PIN = 9;
constexpr uint8_t BRIGHTNESS = 32;
constexpr uint8_t STRIP_COUNT = 2;
constexpr uint8_t STRIP_DEFAULT_PINS[STRIP_COUNT] = {20, 19};
constexpr uint8_t IDENTIFY_WHITE_LEVEL = 77;  // 30% of 255, drawn at full strip brightness
constexpr uint16_t STRIP_LENGTH = 5;
constexpr uint8_t STRIP_BRIGHTNESS = 255;  // 0-255 scale; full. Worst case (finish chequer) ~300 mA for both strips
constexpr uint32_t TEST_PATTERN_MS = 3000;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t FORGET_HOLD_MS = 3000;
constexpr size_t RX_BUFFER_SIZE = 270;  // header (9) + max payload (255) + checksum (1) + margin

constexpr char HOSTNAME[] = "trackstatuslights";
constexpr uint32_t FLASH_HALF_PERIOD_MS = 400;
constexpr uint32_t FINISHED_FLASH_MS = 20000;

Adafruit_NeoPixel led(1, LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strips[STRIP_COUNT] = {
    Adafruit_NeoPixel(STRIP_LENGTH, STRIP_DEFAULT_PINS[0], NEO_GRB + NEO_KHZ800),
    Adafruit_NeoPixel(STRIP_LENGTH, STRIP_DEFAULT_PINS[1], NEO_GRB + NEO_KHZ800),
};

// Strip settings, loaded from flash in setup() and changed from the settings page.
// Written by loop() (web), read by ledTask; stripConfigChanged makes ledTask re-pin and redraw.
volatile uint8_t stripPins[STRIP_COUNT] = {STRIP_DEFAULT_PINS[0], STRIP_DEFAULT_PINS[1]};
volatile bool stripInvert[STRIP_COUNT] = {false, false};
volatile bool stripConfigChanged = false;
// Identify: toggled per strip by the web page, read by ledTask
volatile bool identifyOn[STRIP_COUNT] = {false, false};
Preferences prefs;     // namespace "wifi": credentials, cleared by the BOOT button
Preferences settings;  // namespace "config": app settings, kept when Wi-Fi is forgotten
WebServer server(80);
bool serverStarted = false;

// Written by the MQTT task, read by loop()
enum RaceState : uint8_t {
  RACE_OTHER, RACE_ARMED, RACE_RUNNING, RACE_YELLOW, RACE_YELLOW_EXPIRED, RACE_PAUSED, RACE_FINISHED
};
volatile int startLights = 0;
volatile int yellowSecondsLeft = -1;  // race_state.yellow_seconds_left, -1 when null
volatile RaceState raceState = RACE_OTHER;
volatile bool raceChanged = false;
volatile bool mqttUp = false;
esp_mqtt_client_handle_t mqttClient = nullptr;
String mqttTopic;

improv::State improvState = improv::STATE_AUTHORIZED;
uint8_t rxBuffer[RX_BUFFER_SIZE];
size_t rxPosition = 0;

// Animations run in their own task (ledTask) so a slow loop() -- web requests, Wi-Fi, serial --
// can't stall them. The onboard LED is also set from loop() (Improv, BOOT button), so it is
// guarded by a mutex, and only rewritten when the colour actually changes.
constexpr uint32_t FRAME_MS = 20;  // 50 fps
SemaphoreHandle_t ledMutex = nullptr;
volatile bool ledStatusOverride = false;  // loop() is showing a status colour; ledTask leaves the onboard LED alone

void showColour(uint8_t r, uint8_t g, uint8_t b) {
  static uint32_t current = 0xFFFFFFFF;
  uint32_t colour = led.Color(r, g, b);
  if (ledMutex) xSemaphoreTake(ledMutex, portMAX_DELAY);
  if (colour != current) {
    current = colour;
    led.setPixelColor(0, colour);
    sendPixels(led);
  }
  if (ledMutex) xSemaphoreGive(ledMutex);
}

// GPIOs a strip may not use: 8 onboard LED, 9 BOOT, 12/13 USB, 24+ SPI flash, 20 is strip 1
bool isValidStripPin(long pin) {
  return pin >= 0 && pin <= 23 && pin != 8 && pin != 9 && pin != 12 && pin != 13;
}

// Writes one logical frame (pixel 0 = first light of the start sequence) to one strip,
// reversing the order if it is inverted
// Sends an Adafruit_NeoPixel buffer, replacing its show(). On the ESP32-C6 the library shares one
// RMT channel between all pins and releases the old pin whenever it switches, leaving it a weakly
// pulled-up input. A floating strip data line then picks up the other strip's signal as garbage
// (e.g. a whole strip turning red). Here every pin is driven low again after each transmission.
SemaphoreHandle_t pixelMutex = nullptr;  // created at the start of setup(); one transmission at a time

void sendPixels(Adafruit_NeoPixel &pixels) {
  static rmt_data_t symbols[STRIP_LENGTH * 3 * 8];
  uint8_t pin = pixels.getPin();
  const uint8_t *data = pixels.getPixels();  // already brightness-scaled, in wire (GRB) order
  size_t bits = min<size_t>(pixels.numPixels() * 3 * 8, sizeof(symbols) / sizeof(symbols[0]));

  xSemaphoreTake(pixelMutex, portMAX_DELAY);
  for (size_t i = 0; i < bits; i++) {
    bool one = data[i / 8] & (0x80 >> (i % 8));
    // 10 MHz ticks: 0 = 0.4 us high / 0.8 us low, 1 = 0.8 us high / 0.4 us low (WS2812)
    symbols[i].level0 = 1;
    symbols[i].duration0 = one ? 8 : 4;
    symbols[i].level1 = 0;
    symbols[i].duration1 = one ? 4 : 8;
  }
  if (rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000)) {
    rmtWrite(pin, symbols, bits, RMT_WAIT_FOR_EVER);
    rmtDeinit(pin);
  } else {
    log_e("Failed to init RMT on GPIO%u", pin);
  }
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);  // hold the data line low: idle, and latches the frame
  xSemaphoreGive(pixelMutex);
}

void showFrameOn(uint8_t s, const uint32_t *frame) {
  bool invert = stripInvert[s];
  for (uint16_t i = 0; i < STRIP_LENGTH; i++) strips[s].setPixelColor(invert ? STRIP_LENGTH - 1 - i : i, frame[i]);
  sendPixels(strips[s]);
}

void showStripFrame(const uint32_t *frame) {
  for (uint8_t s = 0; s < STRIP_COUNT; s++) showFrameOn(s, frame);
}

// Identify: every pixel 30% white, the first light (after invert) full red. Drawn at full strip
// brightness so the red really is 100%; the white level is set in the colour instead.
void showIdentifyOn(uint8_t s) {
  uint32_t frame[STRIP_LENGTH];
  frame[0] = Adafruit_NeoPixel::Color(255, 0, 0);
  for (uint16_t i = 1; i < STRIP_LENGTH; i++)
    frame[i] = Adafruit_NeoPixel::Color(IDENTIFY_WHITE_LEVEL, IDENTIFY_WHITE_LEVEL, IDENTIFY_WHITE_LEVEL);
  strips[s].setBrightness(255);
  showFrameOn(s, frame);
}

// Boot check of the strips: one colour per pixel, so a dead pixel, swapped colour order or
// wrong invert setting is obvious (white should be the first light of the start sequence)
void showStripTestPattern() {
  const uint32_t colours[STRIP_LENGTH] = {
      Adafruit_NeoPixel::Color(255, 255, 255),  // white
      Adafruit_NeoPixel::Color(255, 0, 0),      // red
      Adafruit_NeoPixel::Color(0, 255, 0),      // green
      Adafruit_NeoPixel::Color(0, 0, 255),      // blue
      Adafruit_NeoPixel::Color(255, 160, 0),    // yellow
  };
  showStripFrame(colours);
  Serial.printf("Strips: test pattern white, red, green, blue, yellow on GPIO%u%s and GPIO%u%s\n", stripPins[0],
                stripInvert[0] ? " (inverted)" : "", stripPins[1], stripInvert[1] ? " (inverted)" : "");
  delay(TEST_PATTERN_MS);
  const uint32_t blank[STRIP_LENGTH] = {};
  showStripFrame(blank);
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

// Low Wi-Fi TX power: on the battery the 3.3V regulator has little headroom, and full-power TX bursts
// (~300 mA) sag the supply, dropping packets or browning out. The signal at the track is strong.
constexpr wifi_power_t WIFI_TX_POWER = WIFI_POWER_8_5dBm;

const char *resetReasonText(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_SW: return "software restart";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "watchdog";
    case ESP_RST_BROWNOUT: return "brownout (supply voltage dipped)";
    case ESP_RST_USB: return "USB reset (flashing)";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    case ESP_RST_EXT: return "reset pin";
    default: return "other";
  }
}

bool connectWifi(const char *ssid, const char *password) {
  WiFi.disconnect();
  WiFi.begin(ssid, password);
  WiFi.setTxPower(WIFI_TX_POWER);  // after begin(): the driver resets it when it starts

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
  ledStatusOverride = true;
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
  ledStatusOverride = false;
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

// race_state is a large JSON document, but "state", "start_lights" and "yellow_seconds_left" come
// before the drivers list, so only the first chunk of each message is parsed and the rest is ignored.
void parseRaceState(const char *data, int length) {
  char head[513];
  length = min(length, 512);
  memcpy(head, data, length);
  head[length] = '\0';

  RaceState newState = RACE_OTHER;
  const char *state = strstr(head, "\"state\":");
  if (state) {
    state += 8;
    while (*state == ' ' || *state == '"') state++;
    if (strncmp(state, "ArmedForStart", 13) == 0) newState = RACE_ARMED;
    else if (strncmp(state, "Running", 7) == 0) newState = RACE_RUNNING;
    else if (strncmp(state, "Yellow", 6) == 0) newState = RACE_YELLOW;
    else if (strncmp(state, "Finished", 8) == 0) newState = RACE_FINISHED;
    else if (strncmp(state, "Paused", 6) == 0) {
      // race_state doesn't say why the race is paused. Yellow -> Paused is the Dash Window ending
      // (a manual pause during yellow looks the same), and it stays that way until the state changes.
      // Any other Paused is a manual pause.
      bool afterYellow = raceState == RACE_YELLOW || raceState == RACE_YELLOW_EXPIRED;
      newState = afterYellow ? RACE_YELLOW_EXPIRED : RACE_PAUSED;
    }
  }

  int lights = 0;
  const char *lightsField = strstr(head, "\"start_lights\":");
  if (lightsField) lights = constrain(atoi(lightsField + 15), 0, 5);

  // Set before raceState, so ledTask sees the Dash Window length when it sees the Yellow edge
  const char *leftField = strstr(head, "\"yellow_seconds_left\":");
  int left = -1;
  if (leftField) {
    leftField += 22;
    while (*leftField == ' ') leftField++;
    if (*leftField >= '0' && *leftField <= '9') left = atoi(leftField);
  }
  yellowSecondsLeft = left;

  if (lights != startLights || newState != raceState) {
    startLights = lights;
    raceState = newState;
    raceChanged = true;
  }
}

void mqttEventHandler(void *, esp_event_base_t, int32_t eventId, void *eventData) {
  auto *event = static_cast<esp_mqtt_event_handle_t>(eventData);
  switch (eventId) {
    case MQTT_EVENT_CONNECTED:
      mqttUp = true;
      Serial.printf("MQTT: connected, subscribing to %s\n", mqttTopic.c_str());
      esp_mqtt_client_subscribe(mqttClient, mqttTopic.c_str(), 0);
      break;
    case MQTT_EVENT_DISCONNECTED:
      mqttUp = false;
      Serial.println("MQTT: disconnected (will retry)");
      break;
    case MQTT_EVENT_DATA:
      if (event->current_data_offset == 0) parseRaceState(event->data, event->data_len);
      break;
    default:
      break;
  }
}

// (Re)starts the client from the saved settings; the library reconnects by itself after drops
void startMqtt() {
  if (mqttClient) {
    esp_mqtt_client_stop(mqttClient);
    esp_mqtt_client_destroy(mqttClient);
    mqttClient = nullptr;
    mqttUp = false;
  }

  String host = settings.getString("mqtt_host", "10.0.1.10");
  String user = settings.getString("mqtt_user", "");
  String pass = settings.getString("mqtt_pass", "");
  mqttTopic = settings.getString("mqtt_topic", "race_state");

  esp_mqtt_client_config_t config = {};
  config.broker.address.hostname = host.c_str();
  config.broker.address.transport = MQTT_TRANSPORT_OVER_TCP;
  config.broker.address.port = settings.getUShort("mqtt_port", 1883);
  config.credentials.client_id = HOSTNAME;
  if (user.length() > 0) {
    config.credentials.username = user.c_str();
    config.credentials.authentication.password = pass.c_str();
  }
  config.buffer.size = 1024;  // larger messages arrive in chunks, see parseRaceState

  // esp-mqtt copies the strings during init, so the locals above are safe to drop
  mqttClient = esp_mqtt_client_init(&config);
  esp_mqtt_client_register_event(mqttClient, MQTT_EVENT_ANY, mqttEventHandler, nullptr);
  esp_mqtt_client_start(mqttClient);
  Serial.printf("MQTT: connecting to %s:%u\n", host.c_str(), config.broker.address.port);
}

// One NeoPixel, so one colour per race state: red = start sequence, green = go / racing,
// solid orange = yellow flag Dash Window, flashing orange = Dash Window over and cars stopped.
// white flashing for FINISHED_FLASH_MS after the race ends, then off until the race state changes.
// Idle (not started, paused) shows Wi-Fi status until MQTT connects, then stays dark.
void updateRaceLed() {
  static uint32_t finishedAt = 0;

  if (raceChanged) {
    raceChanged = false;
    if (raceState == RACE_FINISHED) finishedAt = millis();
    Serial.printf("Race: state %d, start lights %d\n", raceState, startLights);
  }

  if (ledStatusOverride) return;
  bool flashOn = (millis() / FLASH_HALF_PERIOD_MS) % 2 == 0;

  switch (raceState) {
    case RACE_ARMED: showColour(255, 0, 0); break;
    case RACE_RUNNING: showColour(0, 255, 0); break;
    case RACE_YELLOW: showColour(255, 100, 0); break;
    case RACE_YELLOW_EXPIRED:
      if (flashOn) showColour(255, 100, 0);
      else showColour(0, 0, 0);
      break;
    case RACE_FINISHED:
      if (flashOn && millis() - finishedAt < FINISHED_FLASH_MS) showColour(255, 255, 255);
      else showColour(0, 0, 0);
      break;
    default: {
      static uint32_t lastStatusCheck = 0;
      if (millis() - lastStatusCheck > 1000) {
        lastStatusCheck = millis();
        if (mqttUp) showColour(0, 0, 0);
        else showWifiStatus();
      }
    }
  }
}

// Strip patterns:
//   start sequence = red pixels build up 1..5 with start_lights, F1 style
//   running        = lights out, then pixels 1 and 5 green for the rest of the race
//   yellow         = counts up the Dash Window: pixel 1 at 0 s, then one more every window/5,
//                    so all 5 are lit for the last step; all flashing once the window ends
//   manual pause   = all flashing orange straight away, no Dash Window
//   finished       = chequered: alternating white pixels swapping, for FINISHED_FLASH_MS
//   anything else  = off
// Only redraws the strips when the frame or the strip settings change.
void updateRaceStrip() {
  static uint32_t lastFrame[STRIP_LENGTH] = {};
  static bool firstFrame = true;
  static RaceState lastState = RACE_OTHER;
  static uint32_t finishedAt = 0;
  static uint32_t yellowAt = 0;
  static uint32_t yellowStepMs = 1000;

  RaceState state = raceState;
  if (state != lastState) {
    if (state == RACE_FINISHED) finishedAt = millis();
    if (state == RACE_YELLOW) {
      // lapdata sets yellow_seconds_left to the whole Dash Window at the yellow edge. Timed
      // locally from there: millis() is fine for an interval, unlike a wall-clock deadline.
      int window = yellowSecondsLeft > 0 ? yellowSecondsLeft : 5;
      yellowAt = millis();
      yellowStepMs = window * 1000UL / STRIP_LENGTH;
      Serial.printf("Strip: yellow, Dash Window %d s, one light every %lu ms\n", window, yellowStepMs);
    }
    lastState = state;
  }
  uint16_t yellowLit = min<uint32_t>(STRIP_LENGTH, 1 + (millis() - yellowAt) / yellowStepMs);

  const uint32_t off = 0;
  const uint32_t red = Adafruit_NeoPixel::Color(255, 0, 0);
  const uint32_t green = Adafruit_NeoPixel::Color(0, 255, 0);
  const uint32_t orange = Adafruit_NeoPixel::Color(255, 100, 0);
  const uint32_t white = Adafruit_NeoPixel::Color(255, 255, 255);
  bool flashOn = (millis() / FLASH_HALF_PERIOD_MS) % 2 == 0;

  uint32_t frame[STRIP_LENGTH];
  for (uint16_t i = 0; i < STRIP_LENGTH; i++) {
    switch (state) {
      case RACE_ARMED: frame[i] = i < startLights ? red : off; break;
      case RACE_RUNNING: frame[i] = (i == 0 || i == STRIP_LENGTH - 1) ? green : off; break;
      case RACE_YELLOW: frame[i] = i < yellowLit ? orange : off; break;
      case RACE_YELLOW_EXPIRED:
      case RACE_PAUSED: frame[i] = flashOn ? orange : off; break;
      case RACE_FINISHED:
        if (millis() - finishedAt < FINISHED_FLASH_MS) frame[i] = ((i % 2 == 0) == flashOn) ? white : off;
        else frame[i] = off;
        break;
      default: frame[i] = off;
    }
  }

  // A settings change (strip 2 pin, invert) forces a redraw even if the frame is unchanged
  bool forceRedraw = firstFrame || stripConfigChanged;
  if (stripConfigChanged) {
    stripConfigChanged = false;
    for (uint8_t s = 0; s < STRIP_COUNT; s++) {
      uint8_t pin = stripPins[s];
      if (strips[s].getPin() != pin) {
        strips[s].clear();
        sendPixels(strips[s]);  // blank the old pin before leaving it
        strips[s].setPin(pin);
      }
    }
  }

  // Identify is a per-strip toggle. While any strip is identifying, the race display is suspended
  // on both strips (MQTT updates are still tracked, just not drawn): identifying strips show the
  // identify pattern, the rest are off. The race display comes back when the last one is turned off.
  static uint8_t lastIdentifyMask = 0;
  uint8_t identifyMask = 0;
  for (uint8_t s = 0; s < STRIP_COUNT; s++)
    if (identifyOn[s]) identifyMask |= 1 << s;
  if (identifyMask != lastIdentifyMask) {
    for (uint8_t s = 0; s < STRIP_COUNT; s++)
      if (!(identifyMask & (1 << s))) strips[s].setBrightness(STRIP_BRIGHTNESS);
    lastIdentifyMask = identifyMask;
    forceRedraw = true;
  }

  if (identifyMask) {
    if (forceRedraw) {
      const uint32_t blank[STRIP_LENGTH] = {};
      for (uint8_t s = 0; s < STRIP_COUNT; s++) {
        if (identifyMask & (1 << s)) showIdentifyOn(s);
        else showFrameOn(s, blank);
      }
      firstFrame = true;  // so the race frame is redrawn in full when identify ends
    }
    return;
  }

  if (!forceRedraw && memcmp(frame, lastFrame, sizeof(frame)) == 0) return;
  firstFrame = false;
  memcpy(lastFrame, frame, sizeof(frame));
  showStripFrame(frame);
}

const char PAGE_HEAD[] PROGMEM =
    "<!doctype html><html><head><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Track Status Lights</title>"
    "<style>body{font-family:sans-serif;max-width:26em;margin:1em auto;padding:0 1em}"
    "label{display:block;margin-top:.8em}input{width:100%;box-sizing:border-box;padding:.4em}"
    "input[type=checkbox]{width:auto;margin-right:.5em}"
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

void addCheckbox(String &page, const char *label, const char *name, bool checked) {
  page += "<label><input type=checkbox name=";
  page += name;
  page += " value=1";
  if (checked) page += " checked";
  page += ">";
  page += label;
  page += "</label>";
}

void handleRoot() {
  bool saved = server.hasArg("saved");

  String page;
  page.reserve(2048);
  page += FPSTR(PAGE_HEAD);
  if (saved) page += "<p class=ok>Settings saved.</p>";
  uint32_t up = millis() / 1000;
  char status[200];
  snprintf(status, sizeof(status),
           "<p>Up %luh %02lum %02lus, last reset: %s<br>Wi-Fi %d dBm, MQTT %s</p>", up / 3600, up / 60 % 60,
           up % 60, resetReasonText(esp_reset_reason()), WiFi.RSSI(), mqttUp ? "up" : "down");
  page += status;
  page += "<form method=post action=/save><h2>MQTT</h2>";
  addField(page, "Broker host / IP", "mqtt_host", settings.getString("mqtt_host", "10.0.1.10"), "text", "required maxlength=63");
  addField(page, "Port", "mqtt_port", String(settings.getUShort("mqtt_port", 1883)), "number",
           "min=1 max=65535 required");
  addField(page, "Username (optional)", "mqtt_user", settings.getString("mqtt_user", ""), "text",
           "maxlength=63 autocomplete=off");
  // Password is never sent back to the browser; leave blank to keep the stored one
  addField(page, "Password (blank = keep current)", "mqtt_pass", "", "password", "maxlength=63 autocomplete=new-password");
  addField(page, "Race state topic", "mqtt_topic", settings.getString("mqtt_topic", "race_state"), "text",
           "required maxlength=127");
  page += "<h2>Light strips</h2><p>Both strips always show the same pattern. "
          "Invert reverses a strip's pixel order. Identify lights the strip white with its first "
          "light red until you press it again; race updates are paused meanwhile and other strips "
          "go dark (save first to identify with changed settings).</p>";
  for (uint8_t s = 0; s < STRIP_COUNT; s++) {
    String n(s + 1);
    page += "<h3>Strip " + n + "</h3>";
    addField(page, "GPIO", ("strip" + n + "_pin").c_str(), String(stripPins[s]), "number", "min=0 max=23 required");
    addCheckbox(page, "Invert", ("strip" + n + "_inv").c_str(), stripInvert[s]);
    // The handler replies with the new state, so the label stays right without a page reload
    page += "<button type=button onclick=\"let b=this;fetch('/identify?strip=" + n +
            "',{method:'POST'}).then(r=>r.text()).then(t=>b.textContent=(t=='1'?'Stop identifying':'Identify')+' strip " +
            n + "')\">" + (identifyOn[s] ? "Stop identifying" : "Identify") + " strip " + n + "</button>";
  }
  page += "<p><button>Save</button></p></form></body></html>";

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

  long pins[STRIP_COUNT];
  for (uint8_t s = 0; s < STRIP_COUNT; s++) {
    String pinText = server.arg("strip" + String(s + 1) + "_pin");
    pinText.trim();
    pins[s] = pinText.toInt();
    if (pinText.length() == 0 || !isValidStripPin(pins[s])) {
      server.send(400, "text/plain", "Invalid strip GPIO: use 0-23, but not 8, 9, 12 or 13");
      return;
    }
  }
  if (pins[0] == pins[1]) {
    server.send(400, "text/plain", "The two strips need different GPIOs");
    return;
  }

  // Strip settings apply straight away, without touching MQTT
  for (uint8_t s = 0; s < STRIP_COUNT; s++) {
    String n(s + 1);
    bool invert = server.hasArg("strip" + n + "_inv");
    settings.putUChar(("strip" + n + "_pin").c_str(), pins[s]);
    settings.putBool(("strip" + n + "_inv").c_str(), invert);
    stripPins[s] = pins[s];
    stripInvert[s] = invert;
    Serial.printf("Settings: strip %u GPIO%ld%s\n", s + 1, pins[s], invert ? " inverted" : "");
  }
  stripConfigChanged = true;

  bool mqttChanged = host != settings.getString("mqtt_host", "10.0.1.10") ||
                     port != settings.getUShort("mqtt_port", 1883) ||
                     server.arg("mqtt_user").substring(0, 63) != settings.getString("mqtt_user", "") ||
                     server.arg("mqtt_pass").length() > 0 || topic != settings.getString("mqtt_topic", "race_state");
  if (!mqttChanged) {
    server.sendHeader("Location", "/?saved=1");
    server.send(303);
    return;
  }

  settings.putString("mqtt_host", host);
  settings.putUShort("mqtt_port", port);
  settings.putString("mqtt_user", server.arg("mqtt_user").substring(0, 63));
  if (server.arg("mqtt_pass").length() > 0) settings.putString("mqtt_pass", server.arg("mqtt_pass").substring(0, 63));
  settings.putString("mqtt_topic", topic);
  Serial.printf("Settings: MQTT %s:%ld, topic %s\n", host.c_str(), port, topic.c_str());

  startMqtt();

  // Redirect so a browser refresh does not resubmit the form
  server.sendHeader("Location", "/?saved=1");
  server.send(303);
}

// POST /identify?strip=1|2 toggles identify on that strip and replies "1" (on) or "0" (off)
void handleIdentify() {
  long n = server.arg("strip").toInt();
  if (n < 1 || n > STRIP_COUNT) {
    server.send(400, "text/plain", "Invalid strip");
    return;
  }
  bool on = !identifyOn[n - 1];
  identifyOn[n - 1] = on;
  Serial.printf("Identify: strip %ld on GPIO%u %s\n", n, stripPins[n - 1], on ? "on" : "off");
  server.send(200, "text/plain", on ? "1" : "0");
}

// Starts the web server once Wi-Fi is up, whether from saved credentials or Improv
void startServerIfConnected() {
  if (serverStarted || WiFi.status() != WL_CONNECTED) return;

  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/identify", HTTP_POST, handleIdentify);
  server.begin();
  serverStarted = true;
  startMqtt();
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
    ledStatusOverride = true;
    showColour(255, 0, 0);
    delay(1000);
    ESP.restart();
  }
}

void ledTask(void *) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    updateRaceLed();
    updateRaceStrip();
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(FRAME_MS));
  }
}

void setup() {
  pixelMutex = xSemaphoreCreateMutex();  // before anything is shown
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  // Native USB: never wait for the PC to read serial output, or every print stalls the
  // caller while USB is plugged in with no terminal open
  Serial.setTxTimeoutMs(0);
#endif
  pinMode(FORGET_BUTTON_PIN, INPUT_PULLUP);

  led.begin();
  led.setBrightness(BRIGHTNESS);
  showColour(0, 0, 255);

  settings.begin("config", false);
  for (uint8_t s = 0; s < STRIP_COUNT; s++) {
    String n(s + 1);
    uint8_t pin = settings.getUChar(("strip" + n + "_pin").c_str(), STRIP_DEFAULT_PINS[s]);
    stripPins[s] = isValidStripPin(pin) ? pin : STRIP_DEFAULT_PINS[s];
    stripInvert[s] = settings.getBool(("strip" + n + "_inv").c_str(), false);
  }
  if (stripPins[0] == stripPins[1]) {  // can't be saved that way, but don't drive one pin twice
    stripPins[0] = STRIP_DEFAULT_PINS[0];
    stripPins[1] = STRIP_DEFAULT_PINS[1];
  }
  for (uint8_t s = 0; s < STRIP_COUNT; s++) {
    strips[s].setPin(stripPins[s]);
    strips[s].begin();
    strips[s].setBrightness(STRIP_BRIGHTNESS);
  }
  showStripTestPattern();

  WiFi.mode(WIFI_STA);
  // No modem sleep (on by default): the radio naps between beacons, so the router holds back MQTT
  // messages and the start lights lag the browser by up to ~0.9 s. Costs some battery life.
  WiFi.setSleep(false);
  prefs.begin("wifi", false);
  WiFi.setHostname(HOSTNAME);

  String ssid = prefs.getString("ssid", "");
  Serial.printf("\nBoot: %s %s, reset reason: %s\n", FIRMWARE_NAME, FIRMWARE_VERSION,
                resetReasonText(esp_reset_reason()));
  Serial.printf("Boot: saved network: %s\n",
                ssid.length() > 0 ? ssid.c_str() : "(none)");
  if (ssid.length() > 0) {
    showColour(255, 160, 0);
    if (connectWifi(ssid.c_str(), prefs.getString("password", "").c_str())) {
      improvState = improv::STATE_PROVISIONED;
    }
  }
  showWifiStatus();

  ledMutex = xSemaphoreCreateMutex();
  // Above loop() (priority 1), so animation timing doesn't depend on what loop() is doing
  xTaskCreate(ledTask, "leds", 4096, nullptr, 2, nullptr);
}

void loop() {
  readImprovSerial();
  forgetCredentialsIfBootHeld();
  startServerIfConnected();
  if (serverStarted) server.handleClient();

  static uint32_t lastHeartbeat = 0;
  if (millis() - lastHeartbeat > 5000) {
    lastHeartbeat = millis();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("[%lus] Wi-Fi connected, IP %s, RSSI %d dBm, MQTT %s\n", millis() / 1000,
                    WiFi.localIP().toString().c_str(), WiFi.RSSI(), mqttUp ? "up" : "down");
    } else {
      Serial.printf("[%lus] Wi-Fi not connected, waiting for Improv\n", millis() / 1000);
    }
  }
}
