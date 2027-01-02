// Every pin, once. Candidate board: Seeed XIAO ESP32C3. Check yours before wiring.
//
// Wiring notes:
// - The strip's 5 V comes from the USB-C input board, not through the XIAO.
// - Put a diode between that 5 V and the XIAO's 5V pin (Seeed's page requires it).
// - Power an encoder module from 3V3, never 5 V: its pull-ups would reach the GPIOs.
// - Fit a pull-down (about 10k) from the MOSFET signal to GND, if the board has none,
//   so the light stays off while the ESP32 resets.
// - GPIO2, GPIO8 and GPIO9 are strapping pins, so they are left free.
#pragma once

namespace board {

constexpr int PIN_LED_PWM = 3;   // D1, MOSFET signal: https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/
constexpr int PIN_KNOB_A = 4;    // D2, encoder A: https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/
constexpr int PIN_KNOB_B = 5;    // D3, encoder B: https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/
constexpr int PIN_KNOB_SW = 6;   // D4, switch to GND: https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/

}  // namespace board
