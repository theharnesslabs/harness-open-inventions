#pragma once
// Copy this file to src/tempo_config.h, then change the numbers.
// Flash the same settings to both boards. Nothing here is secret.

inline Settings ownerSettings() {
  Settings s;

  // The dial
  s.start_minutes = 25;      // 1-90, shown when you plug it in
  s.vibration = 2;           // 0 off, 1 low, 2 medium, 3 high. Used until you swipe to change it
  s.screen_percent = 70;     // 5-100
  s.reverse_knob = false;    // true if clockwise takes minutes away
  s.arc_color = 0xFFD060;    // 0xRRGGBB. Dark colors are refused, so the arc stays readable

  // The light
  s.light_pair = 1;          // 1-65535, the same on both boards. Two Tempos need two numbers. 0 = no radio
  s.light_color = 0xFFB060;  // 0xRRGGBB
  s.tide_halvings = 6;       // 2-8. More = the glow sinks further. Tune it with your printed wall
  s.ring_leds = 24;          // 1-60. PLACEHOLDER: count the LEDs on your ring
  s.led_channel_ma = 20;     // PLACEHOLDER: current of one color at full, from your LED's datasheet
  s.ring_limit_ma = 300;     // 100-500. The fuse or limiter in the 5 V wire is still needed

  return s;
}
