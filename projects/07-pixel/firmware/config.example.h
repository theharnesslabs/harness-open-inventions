// Copy this file to src/handheld_config.h, then change what you like.
// The console has no Wi-Fi, accounts or keys, so nothing here is secret.
#pragma once

// Cell voltage divided by the voltage at BATTERY_ADC. Two equal resistors give 2.0.
// Used only after you set BATTERY_ADC in src/board.h.
#define BATTERY_DIVIDER 2.0f

// Seconds between frame-time reports on the serial port (115200 baud).
#define REPORT_SECONDS 10
