// Every pin, once. Board assumed: ESP32-S3 with 16 MB flash and 8 MB octal PSRAM.
// No vendor page for the board, amplifier, card reader or charger has been checked,
// so every GPIO below is a proposal. Check each against your board's pinout first.
// Avoided on purpose: 0/3/45/46 (boot), 19/20 (USB), 26-37 (flash and PSRAM), 43/44 (serial).
// -1 means "not connected": the firmware runs without that feature.
#pragma once
#include <stdint.h>

// LCD module, candidate MSP2807 (ILI9341). Power it from 3.3 V.
constexpr int8_t LCD_CS = 10;    // UNCONFIRMED: GPIO choice; module pin 3, active low
constexpr int8_t LCD_DC = 9;     // UNCONFIRMED: GPIO choice; module pin 5. Vendor page says high = register; ILI9341 drivers use low = command
constexpr int8_t LCD_MOSI = 11;  // UNCONFIRMED: GPIO choice; module pin 6, SDI(MOSI)
constexpr int8_t LCD_SCK = 12;   // UNCONFIRMED: GPIO choice; module pin 7, SCK
constexpr int8_t LCD_RST = -1;   // UNCONFIRMED: no spare GPIO; wire module pin 4 to 3.3 V, the driver resets by command
constexpr int8_t LCD_LED = -1;   // UNCONFIRMED: LED current unknown, could overload a GPIO; wire module pin 8 to 3.3 V (always bright)

// microSD reader, one-bit SDMMC mode. DAT3/CS needs a pull-up to 3.3 V.
constexpr int8_t SD_CLK = 39;  // UNCONFIRMED: check the reader and board pinouts
constexpr int8_t SD_CMD = 38;  // UNCONFIRMED: also the RGB LED on some ESP32-S3 boards
constexpr int8_t SD_D0 = 40;   // UNCONFIRMED: check the reader and board pinouts

// MAX98357A amplifier.
constexpr int8_t AMP_BCLK = 15;  // UNCONFIRMED: amplifier page not opened; its BCLK input
constexpr int8_t AMP_LRC = 16;   // UNCONFIRMED: amplifier page not opened; its LRC input
constexpr int8_t AMP_DIN = 17;   // UNCONFIRMED: amplifier page not opened; its DIN input

// Switches connect the pin to GND when pressed. Wire by name, not by side:
// then right- and left-handed shells use the same firmware. Order matches hh::Btn.
constexpr int8_t BUTTON_PINS[] = {
    4,   // Up. UNCONFIRMED: GPIO choice, check board pinout
    5,   // Down. UNCONFIRMED: GPIO choice, check board pinout
    6,   // Left. UNCONFIRMED: GPIO choice, check board pinout
    7,   // Right. UNCONFIRMED: GPIO choice, check board pinout
    8,   // A. UNCONFIRMED: GPIO choice, check board pinout
    13,  // B. UNCONFIRMED: GPIO choice, check board pinout
    14,  // X. UNCONFIRMED: GPIO choice, check board pinout
    18,  // Y. UNCONFIRMED: GPIO choice, check board pinout
    21,  // L. UNCONFIRMED: GPIO choice, check board pinout
    47,  // R. UNCONFIRMED: GPIO choice, check board pinout
    41,  // Start. UNCONFIRMED: GPIO choice, check board pinout
    42,  // Select. UNCONFIRMED: GPIO choice, check board pinout
    2,   // Mask switch 0. UNCONFIRMED: GPIO choice, check board pinout
    48,  // Mask switch 1. UNCONFIRMED: also the RGB LED on some ESP32-S3 boards
};

// A cell reaches 4.2 V, more than a GPIO may see. Fit a divider and measure it first.
constexpr int8_t BATTERY_ADC = -1;  // UNCONFIRMED: could damage the chip; lead: GPIO 1 through two equal resistors
