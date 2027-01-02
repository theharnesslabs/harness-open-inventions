// Every pin and bus address, once. Board: Waveshare ESP32-S3-ePaper-1.54.
// The vendor page doesn't say if its pin table is for V1, V2 or both. Check yours.
#pragma once

// Parts you add. The header's pin order isn't confirmed, so find each pin with a meter.
// Button: from the pin to ground. LED: from the pin, through 330 ohm or more, to ground.
constexpr int PIN_RECORD = 1;       // spare IO1: https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_RECORD_LED = 2;   // spare IO2: https://docs.waveshare.com/ESP32-S3-ePaper-1.54

constexpr int PIN_SIDE = 0;         // BOOT button: https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_POWER = -1;       // UNCONFIRMED: PWR isn't in the vendor pin table; find it in the schematic

constexpr int PIN_EPD_POWER = 6;    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int EPD_POWER_ON = 0;     // UNCONFIRMED: a forum excerpt says GPIO6 is LOW = on; check the schematic
constexpr int PIN_EPD_BUSY = 8;     // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_EPD_RST = 9;      // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_EPD_DC = 10;      // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_EPD_CS = 11;      // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_EPD_SCLK = 12;    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_EPD_SDI = 13;     // https://docs.waveshare.com/ESP32-S3-ePaper-1.54

// The table names SPI signals but no chip select, so we use 1-bit SD mode on the same pins.
constexpr int PIN_SD_CLK = 39;      // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_SD_D0 = 40;       // SD_MISO: https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_SD_CMD = 41;      // SD_MOSI: https://docs.waveshare.com/ESP32-S3-ePaper-1.54

constexpr int PIN_I2S_MCLK = 14;    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_I2S_SCLK = 15;    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_I2S_FROM_MIC = 16;  // ASDOUT: https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_I2S_LRCK = 38;    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54

// -1 leaves audio power alone. If the screen says "Mic or light fault", check this first.
constexpr int PIN_AUDIO_POWER = -1;  // UNCONFIRMED: the vendor lists PA EN as both GPIO18 and GPIO42; check the schematic
constexpr int AUDIO_POWER_ON = 0;   // UNCONFIRMED: a forum excerpt says GPIO42 is LOW = on

constexpr int PIN_SDA = 47;         // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_SCL = 48;         // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int ADDR_RTC = 0x51;      // UNCONFIRMED: usual PCF85063 address; run an I2C scan
constexpr int ADDR_CODEC = 0x18;    // UNCONFIRMED: usual ES8311 address, assumed on the same bus; run an I2C scan

constexpr int PIN_BATTERY = 4;      // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
constexpr int PIN_BATTERY_HOLD = 17;  // BAT Control: https://docs.waveshare.com/ESP32-S3-ePaper-1.54
// -1 never drives the hold pin. Until this is set, the board may turn off on battery.
constexpr int BATTERY_HOLD_ON = -1;  // UNCONFIRMED: level (0 or 1) not stated; check the schematic

static_assert(PIN_RECORD_LED >= 0, "EchoNote never records without its light");
