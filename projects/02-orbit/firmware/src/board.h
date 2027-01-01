#pragma once
// Every pin and address of the Waveshare ESP32-S3-Knob-Touch-LCD-1.8, once. -1 = not used.
// The cited page is a third party's. It did not run these pins on a board: test yours first.
// The pins belong to the ESP32-S3. If an upload finds a plain ESP32, flip the USB-C plug.

constexpr int PIN_LCD_SCK = 13;        // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_LCD_CS = 14;         // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_LCD_D0 = 15;         // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_LCD_D1 = 16;         // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_LCD_D2 = 17;         // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_LCD_D3 = 18;         // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_LCD_RESET = 21;      // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_LCD_BACKLIGHT = 47;  // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18

constexpr int PIN_KNOB_CW = 8;   // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_KNOB_CCW = 7;  // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18

constexpr int PIN_I2C_SDA = 11;     // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_I2C_SCL = 12;     // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int PIN_TOUCH_RESET = -1;  // UNCONFIRMED: the same page says both GPIO 10 and "not connected"; check the schematic
constexpr int I2C_TOUCH = 0x15;     // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
constexpr int I2C_HAPTIC = 0x5A;    // https://lcdwizard.com/boards/waveshare-s3-knob-touch-lcd-18
