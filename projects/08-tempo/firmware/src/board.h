#pragma once
// Every pin and bus address, once. -1 = not used.
// No vendor page for these pins could be opened. Check each one against the Waveshare
// schematic before you trust it. Orbit uses the same dial and the same numbers.

// --- The dial: Waveshare ESP32-S3-Knob-Touch-LCD-1.8 (the ESP32-S3 side) ---
// If an upload finds a plain ESP32, flip the USB-C plug.
constexpr int PIN_LCD_SCK = 13;        // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree
constexpr int PIN_LCD_CS = 14;         // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree
constexpr int PIN_LCD_D0 = 15;         // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree
constexpr int PIN_LCD_D1 = 16;         // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree
constexpr int PIN_LCD_D2 = 17;         // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree
constexpr int PIN_LCD_D3 = 18;         // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree
constexpr int PIN_LCD_RESET = 21;      // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree
constexpr int PIN_LCD_BACKLIGHT = 47;  // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com, which agree

constexpr int PIN_KNOB_CW = 8;   // UNCONFIRMED: lead is lcdultrapro.com; if turning is backwards, set reverse_knob
constexpr int PIN_KNOB_CCW = 7;  // UNCONFIRMED: lead is lcdultrapro.com

constexpr int PIN_I2C_SDA = 11;      // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com
constexpr int PIN_I2C_SCL = 12;      // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com
constexpr int PIN_TOUCH_RESET = -1;  // UNCONFIRMED: one lead says GPIO 10, the other says not connected
constexpr int I2C_TOUCH = 0x15;      // UNCONFIRMED: lead is lcdwizard.com and lcdultrapro.com
constexpr int I2C_HAPTIC = 0x5A;     // UNCONFIRMED: from Orbit's board.h; check the DRV2605 datasheet

// --- The light: a small ESP32-C3 board in the base ---
constexpr int PIN_RING_DATA = 4;  // UNCONFIRMED: our wiring choice, no board is named; use any free pin on yours
