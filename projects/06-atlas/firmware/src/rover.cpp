// Desktop Rover "Side-Eye": reads hardware, calls rover.h, drives motors, draws the eye.
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <SparkFun_VL53L5CX_Library.h>
#include <Wire.h>
#include <esp_task_wdt.h>
#include <esp_timer.h>

#include "board.h"
#include "rover.h"
#if __has_include("rover_config.h")
#include "rover_config.h"
#else  // no settings file yet: builds and shows its face, but the zeros keep it still
#define WHEEL_DIAMETER_MM 40
#define TRACK_WIDTH_MM 100
#define SENSOR_HEIGHT_MM 55
#define CRUISE_MM_S 200
#define COUNTS_PER_WHEEL_REV 0
#define EDGE_FLOOR_MIN 0
#define EDGE_FLOOR_MAX 0
#define GRID_FLIP_COLUMNS true
#define GRID_FLIP_ROWS true
#endif

constexpr bool kMotorsFitted = PIN_PWMA >= 0 && PIN_AIN1 >= 0 && PIN_AIN2 >= 0 && PIN_PWMB >= 0 &&
                               PIN_BIN1 >= 0 && PIN_BIN2 >= 0 && PIN_STBY >= 0;
constexpr bool kEncodersFitted = PIN_ENC_LEFT_A >= 0 && PIN_ENC_LEFT_B >= 0 &&
                                 PIN_ENC_RIGHT_A >= 0 && PIN_ENC_RIGHT_B >= 0;
constexpr bool kEdgesFitted = PIN_EDGE_LEFT >= 0 && PIN_EDGE_RIGHT >= 0;
constexpr bool kReady = kMotorsFitted && kEncodersFitted && kEdgesFitted;
constexpr int kPwmLeft = 2, kPwmRight = 3;  // tone() uses channel 0

const rover::Settings settings = [] {
  rover::Settings s;
  s.wheelDiameterMm = WHEEL_DIAMETER_MM;
  s.trackWidthMm = TRACK_WIDTH_MM;
  s.countsPerWheelRev = COUNTS_PER_WHEEL_REV;
  s.cruiseMmS = CRUISE_MM_S;
  s.sensorHeightMm = SENSOR_HEIGHT_MM;
  s.flipColumns = GRID_FLIP_COLUMNS;
  s.flipRows = GRID_FLIP_ROWS;
  return s;
}();

// Shared between the control task and loop(), guarded by `lock`.
struct View {
  rover::State state = rover::State::Wait;
  rover::Eye eye{0, 10, 0.6f};
  const char* label = "";
  int edgeLeft = -1, edgeRight = -1;
};
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
View sharedView;
rover::Sectors sharedDepth;
uint32_t sharedDepthAt = 0;

volatile int32_t leftCount = 0, rightCount = 0;
rover::Watchdog controlDog(rover::kLateMs);
SparkFun_VL53L5CX depthSensor;
VL53L5CX_ResultsData depthFrame;
Adafruit_SSD1306 oled(128, 64, &Wire, -1, 400000, 400000);  // keep the shared bus fast
bool depthFound = false, oledFound = false;

// If a wheel counts down when rolled forward, swap its A and B wires.
void IRAM_ATTR onLeft() {
  leftCount = leftCount + (digitalRead(PIN_ENC_LEFT_A) == digitalRead(PIN_ENC_LEFT_B) ? 1 : -1);
}
void IRAM_ATTR onRight() {
  rightCount = rightCount + (digitalRead(PIN_ENC_RIGHT_A) == digitalRead(PIN_ENC_RIGHT_B) ? 1 : -1);
}

void writeWheel(int channel, int in1, int in2, float duty) {
  digitalWrite(in1, duty >= 0);  // both high = brake
  digitalWrite(in2, duty <= 0);
  ledcWrite(channel, static_cast<uint32_t>(fabsf(duty) * 1023));
}

void writeMotors(const rover::Output& out) {
  if (!kMotorsFitted) return;
  if (!out.enable) digitalWrite(PIN_STBY, LOW);
  writeWheel(kPwmLeft, PIN_AIN1, PIN_AIN2, out.left);
  writeWheel(kPwmRight, PIN_BIN1, PIN_BIN2, out.right);
  if (out.enable) digitalWrite(PIN_STBY, HIGH);
}

// Runs apart from the control task and cuts the motors if that task hangs.
void backstop(void*) {
  if (kMotorsFitted && controlDog.expired(millis())) digitalWrite(PIN_STBY, LOW);
}

// Highest-priority user task: edges, encoders, decisions, motors. No I2C here.
void controlTask(void*) {
  rover::Rover brain(settings);
  esp_task_wdt_add(nullptr);
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    rover::Inputs in;
    const int edgeL = kEdgesFitted ? analogRead(PIN_EDGE_LEFT) : -1;
    const int edgeR = kEdgesFitted ? analogRead(PIN_EDGE_RIGHT) : -1;
    in.edgeLeft = rover::edgeSeen(edgeL, EDGE_FLOOR_MIN, EDGE_FLOOR_MAX);
    in.edgeRight = rover::edgeSeen(edgeR, EDGE_FLOOR_MIN, EDGE_FLOOR_MAX);
    in.startDown = digitalRead(PIN_START) == LOW;
    in.hardwareReady = kReady;
    in.leftCount = leftCount;
    in.rightCount = rightCount;
    portENTER_CRITICAL(&lock);
    in.depth = sharedDepth;
    in.depthAtMs = sharedDepthAt;
    portEXIT_CRITICAL(&lock);
    in.nowMs = millis();

    writeMotors(brain.step(in));
    controlDog.feed(in.nowMs);
    esp_task_wdt_reset();

    View view;
    view.state = brain.state();
    view.eye = brain.eye();
    view.label = kReady ? brain.label() : "SET PINS IN BOARD.H";
    view.edgeLeft = edgeL;
    view.edgeRight = edgeR;
    portENTER_CRITICAL(&lock);
    sharedView = view;
    portEXIT_CRITICAL(&lock);
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(5));
  }
}

void drawEye(const View& v) {
  if (!oledFound) return;
  oled.clearDisplay();
  oled.fillRoundRect(14, 0, 100, 50, 24, SSD1306_WHITE);
  // The rover's left is on the right of its own screen.
  oled.fillCircle(64 + static_cast<int>(v.eye.gaze * 28), 25, v.eye.pupil, SSD1306_BLACK);
  oled.fillRect(0, 0, 128, static_cast<int>(v.eye.lid * 50), SSD1306_BLACK);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(4, 56);
  oled.print(v.label);
  oled.display();
}

void setup() {
  if (kMotorsFitted) {  // motors off before anything else
    for (int pin : {PIN_STBY, PIN_PWMA, PIN_AIN1, PIN_AIN2, PIN_PWMB, PIN_BIN1, PIN_BIN2}) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, LOW);
    }
    ledcSetup(kPwmLeft, 20000, 10);
    ledcSetup(kPwmRight, 20000, 10);
    ledcAttachPin(PIN_PWMA, kPwmLeft);
    ledcAttachPin(PIN_PWMB, kPwmRight);
  }
  Serial.begin(115200);
  const esp_reset_reason_t why = esp_reset_reason();
  if (why == ESP_RST_TASK_WDT || why == ESP_RST_INT_WDT || why == ESP_RST_WDT)
    Serial.println("Restarted by the watchdog. Motors stay off until Start.");
  pinMode(PIN_START, INPUT_PULLUP);
  if (kEncodersFitted) {
    for (int pin : {PIN_ENC_LEFT_A, PIN_ENC_LEFT_B, PIN_ENC_RIGHT_A, PIN_ENC_RIGHT_B})
      pinMode(pin, INPUT_PULLUP);
    attachInterrupt(PIN_ENC_LEFT_A, onLeft, CHANGE);
    attachInterrupt(PIN_ENC_RIGHT_A, onRight, CHANGE);
  }

  esp_task_wdt_init(1, true);  // restart the chip if the control task stops for 1 s
  xTaskCreatePinnedToCore(controlTask, "control", 4096, nullptr, configMAX_PRIORITIES - 2, nullptr, 1);
  esp_timer_create_args_t args = {};
  args.callback = backstop;
  args.name = "backstop";
  esp_timer_handle_t timer;
  ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
  ESP_ERROR_CHECK(esp_timer_start_periodic(timer, 20000));

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.beginTransmission(ADDR_OLED);
  oledFound = Wire.endTransmission() == 0 && oled.begin(SSD1306_SWITCHCAPVCC, ADDR_OLED, false, false);
  depthFound = depthSensor.begin(ADDR_DEPTH, Wire) && depthSensor.setResolution(64) &&
               depthSensor.setRangingFrequency(15) && depthSensor.startRanging();
  if (!depthFound) Serial.println("Depth sensor not found. The rover will not start.");
}

void loop() {
  static uint32_t drawnAt = 0, printedAt = 0;
  static rover::Sectors depth;
  static rover::State lastState = rover::State::Wait;

  if (depthFound && depthSensor.isDataReady() && depthSensor.getRangingData(&depthFrame)) {
    depth = rover::reduceGrid(depthFrame.distance_mm, depthFrame.target_status, settings);
    portENTER_CRITICAL(&lock);
    sharedDepth = depth;
    sharedDepthAt = millis();
    portEXIT_CRITICAL(&lock);
  }
  portENTER_CRITICAL(&lock);
  const View view = sharedView;
  portEXIT_CRITICAL(&lock);

  if (view.state != lastState) {
    lastState = view.state;
    const bool alarm = view.state == rover::State::Edge || view.state == rover::State::Fault;
    if (PIN_BUZZER >= 0) tone(PIN_BUZZER, alarm ? 440 : 1200, alarm ? 250 : 40);
  }
  if (millis() - drawnAt >= 100) {
    drawnAt = millis();
    drawEye(view);
  }
  if (millis() - printedAt >= 500) {
    printedAt = millis();
    Serial.printf("%s | left %d center %d right %d mm | edge %d %d | counts %ld %ld\n", view.label,
                  depth.left, depth.center, depth.right, view.edgeLeft, view.edgeRight,
                  static_cast<long>(leftCount), static_cast<long>(rightCount));
  }
  delay(2);
}
