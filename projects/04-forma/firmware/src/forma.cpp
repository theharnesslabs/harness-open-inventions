// Forma desk lamp, Arduino side. Behavior lives in forma.h, pins in board.h.
#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include "board.h"
#include "forma.h"
#if __has_include("config.h")
#include "config.h"
#endif

// Defaults. Change them in src/config.h, which starts as a copy of config.example.h.
#ifndef STRIP_FULL_WATTS
#define STRIP_FULL_WATTS 0.0f  // not measured: the light stays dark
#endif
#ifndef ELECTRONICS_WATTS
#define ELECTRONICS_WATTS 0.5f
#endif
#ifndef POWER_LIMIT_WATTS
#define POWER_LIMIT_WATTS 5.0f
#endif
#ifndef EDGES_PER_DETENT
#define EDGES_PER_DETENT 2
#endif
#ifndef REVERSE_KNOB
#define REVERSE_KNOB false
#endif

static_assert(forma::kPwmHz > 1000, "FORMA-F1: PWM must stay above 1 kHz");

constexpr uint8_t PWM_CHANNEL = 0;
constexpr uint32_t WATCHDOG_S = 3;

static forma::Lamp lamp({STRIP_FULL_WATTS, ELECTRONICS_WATTS, POWER_LIMIT_WATTS},
                        EDGES_PER_DETENT);
static Preferences store;
static bool pwmReady = false;

static bool knobA() {
  return digitalRead(REVERSE_KNOB ? board::PIN_KNOB_B : board::PIN_KNOB_A);
}
static bool knobB() {
  return digitalRead(REVERSE_KNOB ? board::PIN_KNOB_A : board::PIN_KNOB_B);
}

static bool wasWatchdog() {
  const esp_reset_reason_t why = esp_reset_reason();
  return why == ESP_RST_TASK_WDT || why == ESP_RST_INT_WDT || why == ESP_RST_WDT;
}

void setup() {
  // Light off before anything else.
  pinMode(board::PIN_LED_PWM, OUTPUT);
  digitalWrite(board::PIN_LED_PWM, LOW);

  esp_task_wdt_init(WATCHDOG_S, true);  // a hung loop resets the lamp, which starts dark
  esp_task_wdt_add(nullptr);

  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // don't stall the lamp when no computer is listening
#endif

  pwmReady = ledcSetup(PWM_CHANNEL, forma::kPwmHz, forma::kPwmBits) > 1000;
  if (pwmReady) {
    ledcWrite(PWM_CHANNEL, 0);
    ledcAttachPin(board::PIN_LED_PWM, PWM_CHANNEL);
  }

  pinMode(board::PIN_KNOB_A, INPUT_PULLUP);
  pinMode(board::PIN_KNOB_B, INPUT_PULLUP);
  pinMode(board::PIN_KNOB_SW, INPUT_PULLUP);

  const bool stored = store.begin("forma", false);
  lamp.begin(stored ? store.getUChar("step", 0) : 0, knobA(), knobB());

  Serial.printf("Forma: light off%s, brightness %d of %d\n",
                wasWatchdog() ? " after a watchdog reset" : "", lamp.step(), forma::kSteps);
}

void loop() {
  static uint32_t shownDuty = 0;
  static bool wasOn = false;

  const uint32_t now = millis();
  const bool pressed = digitalRead(board::PIN_KNOB_SW) == LOW;
  const uint32_t duty = lamp.tick(now, knobA(), knobB(), pressed);
  if (pwmReady && duty != shownDuty) {
    ledcWrite(PWM_CHANNEL, duty);
    shownDuty = duty;
  }

  if (lamp.on() != wasOn) {
    wasOn = lamp.on();
    Serial.println(wasOn ? "On" : "Off");
    if (wasOn && lamp.cap() == 0) {
      Serial.println("Staying dark: set STRIP_FULL_WATTS and check the other watts in src/config.h");
    }
    if (wasOn && !pwmReady) Serial.println("Staying dark: PWM setup failed");
  }

  if (const int step = lamp.takeSave(now)) {
    if (store.putUChar("step", step) == 0) Serial.println("Could not save brightness");
  }

  esp_task_wdt_reset();
  delay(1);
}
