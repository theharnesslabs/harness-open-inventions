// Copy this file to src/config.h and edit the copy. Without one, these defaults apply.
// Link has no Wi-Fi, accounts or keys, so there are no secrets here.
#pragma once

// How the light replies while you teach: "calm" (slow fade) or "lively" (blink).
#define TEACH_MOOD "calm"

// LEDs wired to each light block, 1 to 8. More LEDs means each one is dimmer,
// because all lights share one current budget (LIGHT_BUDGET_MA in src/link.h).
#define LIGHT_PIXELS 4
