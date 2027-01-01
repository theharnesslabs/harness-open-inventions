// Orbit: reads the ring and touch screen, asks orbit.h what to do, sends it and draws it.
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <Wire.h>
#include <esp_timer.h>
#include <atomic>
#include "board.h"
#include "orbit.h"
#if __has_include("orbit_config.h")
#include "orbit_config.h"  // your copy of config.example.h
#else
static const Settings kSettings;  // the defaults in settings.h
#endif

// ---- Bluetooth ----
// One 16-bit media key per report. 0 means released.
static const uint8_t kReportMap[] = {
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01,  // Consumer Control
    0x85, 0x01,                          // report 1
    0x15, 0x00, 0x26, 0xFF, 0x03, 0x19, 0x00, 0x2A, 0xFF, 0x03,  // usages 0 to 0x3FF
    0x75, 0x10, 0x95, 0x01, 0x81, 0x00, 0xC0};

struct AppMessage {
  size_t length;
  uint8_t data[4];
};
static QueueHandle_t app_messages;  // from the Bluetooth task to loop()
static std::atomic<bool> connected{false}, secure{false};
static std::atomic<uint16_t> connection{0};
static NimBLEServer* server = nullptr;
static NimBLECharacteristic* media_keys = nullptr;
static NimBLECharacteristic* app_actions = nullptr;

class ServerEvents : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo& info) override {
    connection = info.getConnHandle();
    connected = true;
    NimBLEDevice::startSecurity(info.getConnHandle());
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    secure = false;
    connected = false;
  }
  void onAuthenticationComplete(NimBLEConnInfo& info) override {
    secure = info.isEncrypted();
    // Ask for a quick link (11-15 ms) that notices a sleeping computer after 3 s.
    if (secure) server->updateConnParams(info.getConnHandle(), 9, 12, 0, 300);
  }
};

class AppEvents : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo&) override {
    const NimBLEAttValue value = characteristic->getValue();
    AppMessage m{value.size(), {}};
    memcpy(m.data, value.data(), std::min(sizeof m.data, m.length));
    xQueueSend(app_messages, &m, 0);
  }
};

struct BluetoothLink : Link {
  bool ready() const override { return secure; }
  bool sendKey(uint16_t usage) override {
    const uint8_t report[2] = {uint8_t(usage), uint8_t(usage >> 8)};
    return media_keys->notify(report, sizeof report);
  }
  bool sendApp(const Packet& packet) override {
    return app_actions->notify(packet.data(), packet.size());
  }
};

static void startBluetooth() {
  app_messages = xQueueCreate(8, sizeof(AppMessage));
  NimBLEDevice::init(kSettings.device_name);
  NimBLEDevice::setSecurityAuth(true, false, true);  // remember the computer, encrypt, no code
  server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerEvents);
  server->advertiseOnDisconnect(false);  // Reconnect in inputs.h does this

  auto* hid = new NimBLEHIDDevice(server);
  media_keys = hid->getInputReport(1);
  hid->setManufacturer("Tinker");
  hid->setPnp(0x02, 0x1209, 0x0001, 0x0100);  // pid.codes test ID: get your own before selling
  hid->setHidInfo(0x00, 0x02);
  hid->setReportMap(const_cast<uint8_t*>(kReportMap), sizeof kReportMap);
  hid->setBatteryLevel(100);  // the HID profile wants a battery level; Orbit runs from USB
  hid->startServices();

  auto* service = server->createService(kAppService);
  app_actions = service->createCharacteristic(
      kAppActions, NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC);
  service->createCharacteristic(kAppReplies, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC)
      ->setCallbacks(new AppEvents);
  service->start();

  auto* advert = NimBLEDevice::getAdvertising();
  advert->setAppearance(0x03C0);  // a generic HID device
  advert->addServiceUUID(hid->getHidService()->getUUID());
  advert->setName(kSettings.device_name);
  advert->setMinInterval(32);  // 20-30 ms: found quickly, and USB power is plentiful
  advert->setMaxInterval(48);
}

// ---- Ring: sampled by a timer, so nothing else can make it miss a click ----
static Knob knob;
static std::atomic<int> clicks{0};

static void startKnob() {
  pinMode(PIN_KNOB_CW, INPUT_PULLUP);
  pinMode(PIN_KNOB_CCW, INPUT_PULLUP);
  esp_timer_create_args_t args = {};
  args.callback = [](void*) {
    clicks += knob.sample(digitalRead(PIN_KNOB_CW), digitalRead(PIN_KNOB_CCW));
  };
  args.name = "knob";
  esp_timer_handle_t timer;
  if (esp_timer_create(&args, &timer) == ESP_OK) esp_timer_start_periodic(timer, 1000);
}

// ---- Touch and vibration, on one I2C bus ----
static bool writeI2c(int address, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static void startI2c() {
  if (PIN_TOUCH_RESET >= 0) {
    pinMode(PIN_TOUCH_RESET, OUTPUT);
    digitalWrite(PIN_TOUCH_RESET, LOW);
    delay(10);
    digitalWrite(PIN_TOUCH_RESET, HIGH);
    delay(60);
  }
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 300000);
  Wire.setTimeOut(10);
  writeI2c(I2C_TOUCH, 0xFE, 1);  // CST816: stay awake. Check this register on your chip.
  // DRV2605: wake it, effect library 1, ERM motor, open loop, as the vendor demo is said to.
  const bool haptic = writeI2c(I2C_HAPTIC, 0x01, 0x00) && writeI2c(I2C_HAPTIC, 0x03, 1) &&
                      writeI2c(I2C_HAPTIC, 0x1A, 0x36) && writeI2c(I2C_HAPTIC, 0x1D, 0xA0);
  if (!haptic) Serial.println("Vibration chip did not answer. Orbit works without it.");
}

static Read readTouch(int& x, int& y) {
  uint8_t bytes[5];
  Wire.beginTransmission(I2C_TOUCH);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return Read::Failed;
  if (Wire.requestFrom(uint8_t(I2C_TOUCH), uint8_t(5)) != 5) return Read::Failed;
  for (uint8_t& b : bytes) b = Wire.read();
  return decodeTouch(bytes, x, y);
}

static void playBuzz(const Buzz& pattern) {
  writeI2c(I2C_HAPTIC, 0x0C, 0);  // stop the last one
  for (int i = 0; i < kBuzzSteps; i++) writeI2c(I2C_HAPTIC, 0x04 + i, pattern[i]);
  writeI2c(I2C_HAPTIC, 0x04 + kBuzzSteps, 0);
  writeI2c(I2C_HAPTIC, 0x0C, 1);
}

// ---- Screen: its own task, so a slow redraw never delays a key ----
static Arduino_ESP32QSPI lcd_bus(PIN_LCD_CS, PIN_LCD_SCK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2,
                                 PIN_LCD_D3);
static Arduino_ST77916 lcd(&lcd_bus, PIN_LCD_RESET, 0, true, kScreen, kScreen);
static Arduino_Canvas canvas(kScreen, kScreen, &lcd);
static View shared_view;
static portMUX_TYPE view_lock = portMUX_INITIALIZER_UNLOCKED;

static uint16_t shade(uint32_t rgb, int percent) {
  return canvas.color565((rgb >> 16 & 255) * percent / 100, (rgb >> 8 & 255) * percent / 100,
                         (rgb & 255) * percent / 100);
}

static void drawCentered(const char* text, int y, int size, uint16_t color) {
  canvas.setTextSize(size);
  canvas.setTextColor(color);
  canvas.setCursor((kScreen - int(strlen(text)) * 6 * size) / 2, y);
  canvas.print(text);
}

static void draw(const View& v) {
  const int mid = kScreen / 2;
  canvas.fillScreen(0);
  for (int i = 0; i < kMaxZones; i++) {  // one arc beside each landmark
    const Zone& z = kSettings.zones[i];
    if (z.width_deg == 0) continue;
    const bool lit = v.lit_zone == i;
    const float start = z.center_deg - z.width_deg / 2.0f - 90;  // the library's 0 is at 3 o'clock
    canvas.fillArc(mid, mid, 178, lit ? 145 : 166, start, start + z.width_deg,
                   shade(v.color, lit ? 100 : 40));
  }
  if (v.lit_zone == kCenterZone) canvas.fillCircle(mid, mid, kCenterRadius, shade(v.color, 30));
  const float turn = v.dot_deg * DEG_TO_RAD;
  canvas.fillCircle(mid + 125 * sinf(turn), mid - 125 * cosf(turn), 8, shade(v.color, 100));
  drawCentered(v.mode, mid - 30, 5, shade(v.color, 100));
  drawCentered(v.status, mid + 25, 2, shade(0xFFFFFF, 80));
  if (v.level <= 100) {
    char text[8];
    snprintf(text, sizeof text, "%d%%", v.level);
    drawCentered(text, mid + 55, 3, shade(0xFFFFFF, 100));
  }
  canvas.flush();
}

static void screenTask(void*) {
  View shown;
  bool first = true;
  for (;;) {
    portENTER_CRITICAL(&view_lock);
    const View next = shared_view;
    portEXIT_CRITICAL(&view_lock);
    if (first || !(next == shown)) draw(shown = next);
    if (first) {  // light up only once there is a picture
      ledcSetup(0, 5000, 8);
      ledcAttachPin(PIN_LCD_BACKLIGHT, 0);
      ledcWrite(0, constrain(kSettings.screen_percent, 5, 100) * 255 / 100);
      first = false;
    }
    vTaskDelay(pdMS_TO_TICKS(33));
  }
}

// ---- Main ----
static BluetoothLink bluetooth;
static Orbit orbit(kSettings, bluetooth);
static Touch touch;
static Reconnect reconnect;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LCD_BACKLIGHT, OUTPUT);
  digitalWrite(PIN_LCD_BACKLIGHT, LOW);
  shared_view = orbit.view();
  if (canvas.begin()) xTaskCreatePinnedToCore(screenTask, "screen", 8192, nullptr, 1, nullptr, 0);
  else Serial.println("Screen did not start. Is PSRAM set to octal (OPI)?");
  if (!orbit.error().empty()) return;
  startI2c();
  startKnob();
  startBluetooth();
}

void loop() {
  if (!orbit.error().empty()) {
    Serial.printf("orbit_config.h: %s\n", orbit.error().c_str());
    delay(2000);
    return;
  }
  const uint32_t now = millis();

  AppMessage m;
  while (xQueueReceive(app_messages, &m, 0)) orbit.heard(m.data, m.length, now);
  orbit.turn(clicks.exchange(0));

  static uint32_t touched_at = 0;
  if (now - touched_at >= 10) {
    touched_at = now;
    int x = 0, y = 0;
    const Read read = readTouch(x, y);
    const Gesture g = touch.update(read, x, y, now);
    orbit.gesture(g, touch.x(), touch.y(), now);
  }

  orbit.tick(now);
  Buzz pattern;
  if (orbit.takeBuzz(pattern)) playBuzz(pattern);

  auto* advert = NimBLEDevice::getAdvertising();
  switch (reconnect.tick(now, connected, secure, advert->isAdvertising())) {
    case LinkStep::Advertise: advert->start(); break;
    case LinkStep::Drop: server->disconnect(connection.load()); break;
    case LinkStep::None: break;
  }

  const View view = orbit.view();
  portENTER_CRITICAL(&view_lock);
  shared_view = view;
  portEXIT_CRITICAL(&view_lock);
  delay(1);
}
