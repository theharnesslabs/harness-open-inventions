#pragma once
// Copy this file to src/orbit_config.h and change what you like.
// The dial checks it at start-up. If a value is wrong, the screen says "Check orbit_config.h"
// and the serial monitor says which one. There are no passwords or keys here.
#include "settings.h"

static const Settings kSettings = {
    "Orbit",  // device_name: what your computer shows, 1 to 18 letters
    70,       // screen_percent: brightness, 5 to 100
    false,    // reverse_knob: true if turning right lowers the volume
    {47},     // refused_buzz: felt when a tap can't do anything

    // One row per mode: color 0xRRGGBB, then up to 4 vibration effects (1 to 123).
    // The effects are numbered in the DRV2605 datasheet. Each mode needs its own.
    {
        {0x20C0FF, {1}},         // Music
        {0xFFB020, {10}},        // Light
        {0xB070FF, {7, 7, 7}},   // AI
    },

    // Touch zones. Match these to rim_landmarks on your printed collar.
    // Degrees clockwise from the top of the screen, width in degrees, what it does.
    // The middle of the screen is always Primary.
    {
        {0, 70, Slot::Primary},     // play/pause, light on/off, open the AI app
        {90, 70, Slot::Next},       // next track, next scene, accept
        {270, 70, Slot::Previous},  // previous track, previous scene, reject
    },
};
