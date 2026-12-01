// Turning a distance into the text a stop list shows.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_stop_list.c).

#pragma once

#include <stddef.h>
#include <stdint.h>

#define DISTANCE_UNKNOWN 65535

// "80 m" under a kilometre, "1.2 km" (rounded down) from one; "" when
// unknown. Cut to fit `size`, always ending in a NUL.
void distance_fmt(uint16_t meters, char *buf, size_t size);
