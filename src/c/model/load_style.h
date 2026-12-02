// How a bus's load is drawn on black-and-white watches, which can't show
// LTA's green, amber and red.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_load_style.c).

#pragma once

#include <stdint.h>

#include "model/arrivals.h"

typedef enum {
  LOAD_STYLE_NONE = 0,  // seats available, or unknown: no bar
  LOAD_STYLE_OUTLINE,   // standing available: an outlined bar
  LOAD_STYLE_SOLID,     // limited standing: a solid bar
} LoadStyle;

// The bar for a BusLoad value.
LoadStyle load_style(uint8_t load);
