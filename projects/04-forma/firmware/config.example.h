// Forma settings. Copy this file to src/config.h and edit the copy.
// Any line you leave out uses the default in src/forma.cpp.
#pragma once

// Measure this: power your strip straight from 5 V (strip on its aluminum channel,
// cut to its final length) and multiply volts by amps from a USB meter.
// 0 means "not measured yet" and keeps the light off, because the 5 W cap needs it.
#define STRIP_FULL_WATTS 0.0f

// Everything except the strip: ESP32 board, encoder, losses.
// UNCONFIRMED allowance. Measure yours with the light off.
#define ELECTRONICS_WATTS 0.5f

// Whole-lamp limit. Lower it if the 4-hour heat test runs hot. Values above 5 act as 5.
#define POWER_LIMIT_WATTS 5.0f

// Encoder signal changes per click. 2 suits 30 detents / 15 pulses (Alps EC11E15244G1).
// Use 4 if your encoder has as many pulses as detents and one click moves two steps.
#define EDGES_PER_DETENT 2

// Set true if turning clockwise dims the light.
#define REVERSE_KNOB false
