// Copy to src/bloom_config.h, then edit. No passwords: Bloom uses no network.
// Night hours and light on/off changed over USB are stored and override these.
#pragma once

#define NIGHT_START_HOUR 21  // light off from this hour, 0-23
#define NIGHT_END_HOUR 7     // light allowed again from this hour
#define SOON_BELOW 45        // soil percent between your dry and wet calibration
#define WATER_BELOW 25       // must be lower than SOON_BELOW
#define HYSTERESIS 5         // extra percent needed to leave a drier state
#define LED_PERCENT 20       // brightness, 0-100. Test it in a dark bedroom.
