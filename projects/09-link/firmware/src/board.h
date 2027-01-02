// Every pin and bus address, once. Wired for the Adafruit QT Py ESP32-S3 (PID 5426).
#pragma once
#include <cstdint>

namespace board {

// Pins on the brain.
// The paddle presses the board's own button. That button also picks the boot
// mode, so don't hold the paddle down while plugging in USB.
constexpr int TEACH_PADDLE = 0;  // https://www.adafruit.com/product/5426
constexpr int I2C_SDA = 41;      // UNCONFIRMED: search excerpt only, check https://learn.adafruit.com/adafruit-terminal-block-bff/pinouts (SDA1)
constexpr int I2C_SCL = 40;      // UNCONFIRMED: search excerpt only, check https://learn.adafruit.com/adafruit-terminal-block-bff/pinouts (SCL1)

// Pins on the block boards' own chips.
constexpr int BUTTON_KEY_1 = 4;  // UNCONFIRMED: NeoKey keys 1-4 on chip pins 4-7, from memory. Inputs only. Check the PID 4980 guide
constexpr int LIGHT_DATA = -1;   // UNCONFIRMED: lead is 15, from memory. It's an output, so lights stay off until you check the PID 5766 guide

// Bus addresses. Each range belongs to one block type, and ranges never overlap.
constexpr uint8_t BUTTON_FIRST = 0x30;    // UNCONFIRMED: reseller excerpt for NeoKey 1x4 (PID 4980)
constexpr uint8_t BUTTON_LAST = 0x35;     // UNCONFIRMED: our limit, to stop before the knob range. Check the PID 4980 jumpers
constexpr uint8_t KNOB_FIRST = 0x36;      // https://www.adafruit.com/product/4991
constexpr uint8_t KNOB_LAST = 0x3D;       // https://www.adafruit.com/product/4991
constexpr uint8_t LIGHT_FIRST = 0x60;     // UNCONFIRMED: search excerpt for NeoDriver (PID 5766); another page says 0x40
constexpr uint8_t LIGHT_LAST = 0x67;      // UNCONFIRMED: same excerpt
constexpr uint8_t TEMPERATURE_FIRST = 0x18;  // UNCONFIRMED: MCP9808 board, from memory
constexpr uint8_t TEMPERATURE_LAST = 0x1F;   // UNCONFIRMED: MCP9808 board, from memory
constexpr uint8_t DISTANCE = 0x29;        // UNCONFIRMED: third-party excerpt for VL53L4CD (PID 5396)

}  // namespace board
