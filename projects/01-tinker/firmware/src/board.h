// Every pin and bus address, once. None has been confirmed: the vendor page shows its pinout only as an image.
// Check each line against the schematic for your board version (see the label on the back).
#pragma once
#include <stdint.h>

#if defined(BOARD_V1) == defined(BOARD_V2)
#error "Build with exactly one of BOARD_V1=1 (SH8601, FT3168) or BOARD_V2=1 (CO5300, CST820)"
#endif

// Screen, QSPI
constexpr int PIN_LCD_D0 = 4;    // UNCONFIRMED: lead https://lcdwizard.com/boards/waveshare-s3-touch-amoled-18-v2
constexpr int PIN_LCD_D1 = 5;    // UNCONFIRMED: same lead as D0
constexpr int PIN_LCD_D2 = 6;    // UNCONFIRMED: same lead as D0
constexpr int PIN_LCD_D3 = 7;    // UNCONFIRMED: same lead as D0
constexpr int PIN_LCD_SCLK = 11; // UNCONFIRMED: same lead as D0
constexpr int PIN_LCD_CS = 12;   // UNCONFIRMED: same lead as D0

// I2C: touch, motion, codec, expander
constexpr int PIN_SDA = 15;      // UNCONFIRMED: same lead as D0
constexpr int PIN_SCL = 14;      // UNCONFIRMED: same lead as D0

// The paw presses the BOOT side button. Holding it at power-on enters download mode.
constexpr int PIN_PAW = 0;       // UNCONFIRMED: GPIO0 is the usual ESP32-S3 BOOT pin; check the schematic

// Audio. Voice stays off until DIN and DOUT are both set: swapped, the ESP32 would fight the codec's output.
constexpr int PIN_I2S_MCLK = 16; // UNCONFIRMED: lead is the forum pin_config.h; not driven while voice is off
constexpr int PIN_I2S_BCLK = 9;  // UNCONFIRMED: same forum lead; not driven while voice is off
constexpr int PIN_I2S_WS = 45;   // UNCONFIRMED: same forum lead; not driven while voice is off
constexpr int PIN_I2S_DIN = -1;  // UNCONFIRMED: microphone data into the ESP32, 8 or 10; the lead labels them both ways
constexpr int PIN_I2S_DOUT = -1; // UNCONFIRMED: speaker data out of the ESP32, the other of 8 or 10
constexpr int PIN_AMP = -1;      // UNCONFIRMED: speaker amplifier enable, lead says 46

// Reset lines on the TCA9554 expander. Leads disagree, so they are left alone by default.
constexpr int EXIO_LCD_RST = -1;   // UNCONFIRMED: lcdwizard says 0, chayuto says not in the display path
constexpr int EXIO_TOUCH_RST = -1; // UNCONFIRMED: lcdwizard says 2, chayuto says not in the touch path

constexpr uint8_t ADDR_EXPANDER = 0x20; // UNCONFIRMED: lead https://github.com/chayuto/ws-ESP32-S3-Touch-AMOLED-1.8
constexpr uint8_t ADDR_IMU = 0x6B;      // UNCONFIRMED: same lead as the expander
constexpr uint8_t ADDR_CODEC = 0x18;    // UNCONFIRMED: same lead as the expander
#ifdef BOARD_V1
constexpr uint8_t ADDR_TOUCH = 0x38;    // UNCONFIRMED: FT3168, same lead as the expander
constexpr int LCD_COL_OFFSET = 0;       // UNCONFIRMED: lead https://github.com/rsms/esp32-dot/blob/main/docs/hardware.md
#else
constexpr uint8_t ADDR_TOUCH = 0x15;    // UNCONFIRMED: CST820, same lead as the expander
constexpr int LCD_COL_OFFSET = 16;      // UNCONFIRMED: lead https://github.com/rsms/esp32-dot/blob/main/docs/hardware.md
#endif
