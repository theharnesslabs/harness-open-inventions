// Every pin and bus address for the Waveshare ESP32-S3-ePaper-1.54, once.
// The vendor page has one pin table and doesn't say whether V1 and V2 differ.
#pragma once

#define PIN_EPD_POWER 6  // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_EPD_BUSY 8   // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_EPD_RST 9    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_EPD_DC 10    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_EPD_CS 11    // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_EPD_SCLK 12  // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_EPD_MOSI 13  // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_I2C_SDA 47   // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_I2C_SCL 48   // https://docs.waveshare.com/ESP32-S3-ePaper-1.54
#define PIN_BUTTON 0     // https://docs.waveshare.com/ESP32-S3-ePaper-1.54

// Exposed as IO1 with no onboard function. Wire it through the resistor to the LED, then GND.
// Set to -1 to build without the light.
#define PIN_LED 1  // https://docs.waveshare.com/ESP32-S3-ePaper-1.54

#define EPD_POWER_ON_LEVEL 0  // UNCONFIRMED: a third-party V1 project says active-low. Try 1 if the screen stays blank.

// Power the soil sensor from 3V3, not 5V: its I2C pull-ups may go to its supply pin.
#define ADDR_SOIL 0x36  // UNCONFIRMED: search excerpt of Adafruit's guide, default 0x36. Check the guide.
#define ADDR_AIR 0x70   // UNCONFIRMED: SHTC3 address from the page for the different 1.54G model. Run an I2C scan.
