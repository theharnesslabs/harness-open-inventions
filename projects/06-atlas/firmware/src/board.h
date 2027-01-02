// Every pin and bus address, once. -1 = not fitted; the rover won't drive until all
// motor, encoder and edge pins are set.
// The parts list names no exact boards. "try N" assumes an ESP32-S3-DevKitC-1 v1.1, whose header is at
// https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html
// Check your own board, and check that no signal exceeds 3.3 V, before changing a -1.
#pragma once
#include <cstdint>

// TB6612 motor driver: A = left wheel, B = right wheel
constexpr int PIN_PWMA = -1;  // UNCONFIRMED: driver and ESP32 boards not chosen; try 4
constexpr int PIN_AIN1 = -1;  // UNCONFIRMED: driver and ESP32 boards not chosen; try 5
constexpr int PIN_AIN2 = -1;  // UNCONFIRMED: driver and ESP32 boards not chosen; try 6
constexpr int PIN_PWMB = -1;  // UNCONFIRMED: driver and ESP32 boards not chosen; try 7
constexpr int PIN_BIN1 = -1;  // UNCONFIRMED: driver and ESP32 boards not chosen; try 15
constexpr int PIN_BIN2 = -1;  // UNCONFIRMED: driver and ESP32 boards not chosen; try 16
constexpr int PIN_STBY = -1;  // UNCONFIRMED: try 17; the driver must pull STBY low by itself, as Pololu 713 does

// Encoders
constexpr int PIN_ENC_LEFT_A = -1;   // UNCONFIRMED: output voltage unknown, 5 V can damage the ESP32; try 10
constexpr int PIN_ENC_LEFT_B = -1;   // UNCONFIRMED: output voltage unknown, 5 V can damage the ESP32; try 11
constexpr int PIN_ENC_RIGHT_A = -1;  // UNCONFIRMED: output voltage unknown, 5 V can damage the ESP32; try 12
constexpr int PIN_ENC_RIGHT_B = -1;  // UNCONFIRMED: output voltage unknown, 5 V can damage the ESP32; try 13

// Downward edge sensors, analog output
constexpr int PIN_EDGE_LEFT = -1;   // UNCONFIRMED: output type and voltage unknown; try 1
constexpr int PIN_EDGE_RIGHT = -1;  // UNCONFIRMED: output type and voltage unknown; try 2

constexpr int PIN_BUZZER = -1;  // UNCONFIRMED: type and current unknown, may need a transistor; try 14
constexpr int PIN_START = 18;   // UNCONFIRMED: ESP32 board not chosen; button from this pin to ground
constexpr int PIN_SDA = 8;      // UNCONFIRMED: ESP32 board not chosen; pull-ups must go to 3.3 V
constexpr int PIN_SCL = 9;      // UNCONFIRMED: ESP32 board not chosen; pull-ups must go to 3.3 V

constexpr uint8_t ADDR_DEPTH = 0x29;  // https://shop.pimoroni.com/en-us/products/vl53l5cx-time-of-flight-tof-sensor-breakout
constexpr uint8_t ADDR_OLED = 0x3C;   // UNCONFIRMED: OLED not chosen; common SSD1306 address, run an I2C scan
