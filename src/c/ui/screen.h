// The watch's screen, as util/layout.h wants it: a window's size, and
// whether the screen is round.

#pragma once

#include <pebble.h>

#include "util/layout.h"

static inline LayoutScreen screen_of(Window *window) {
  const GRect bounds = layer_get_bounds(window_get_root_layer(window));
  return (LayoutScreen){
    .w = bounds.size.w,
    .h = bounds.size.h,
    .round = PBL_IF_ROUND_ELSE(true, false),
  };
}
