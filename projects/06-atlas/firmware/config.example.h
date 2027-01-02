// Copy to src/rover_config.h and edit. Measure your own parts; zeros keep the rover still.
#pragma once

#define WHEEL_DIAMETER_MM 40   // over the tire
#define TRACK_WIDTH_MM 100     // between tire centers
#define SENSOR_HEIGHT_MM 55    // depth sensor above the floor
#define CRUISE_MM_S 200        // the code never asks for more than 270

// Turn one wheel exactly once by hand and read the change in "counts" on the serial monitor.
#define COUNTS_PER_WHEEL_REV 0

// Read "edge" on the serial monitor over the floor and over a drop.
// Set a range that holds every floor reading and no drop reading.
// Don't trust edge sensing on black, glass, glossy, patterned or sunlit surfaces.
// The depth sensor can miss glass, mirrors, black cloth, thin legs and low objects.
#define EDGE_FLOOR_MIN 0
#define EDGE_FLOOR_MAX 0

// The sensor's lens flips the picture. Hold a hand at the rover's left: "left" must drop.
// With open floor ahead, all three must read 4000. If not, change these.
#define GRID_FLIP_COLUMNS true
#define GRID_FLIP_ROWS true
