#include "util/layout.h"

#include "util/code_entry.h"

#define COMPACT_BELOW_W 180  // emery is 200 wide, flint 144
#define MARGIN 6
#define ROUND_INSET 20       // clear of the curve for rows near the middle
#define TIME_COLUMNS 3

bool layout_compact(LayoutScreen screen) {
  return screen.w < COMPACT_BELOW_W;
}

int16_t layout_side_inset(LayoutScreen screen) {
  return screen.round ? ROUND_INSET : MARGIN;
}

BusRowLayout layout_bus_row(LayoutScreen screen, int16_t cell_w) {
  const int16_t inset = layout_side_inset(screen);
  BusRowLayout r;
  r.service_x = inset;
  // Wide enough for "CT18" or "960e" in GOTHIC_24_BOLD.
  r.service_w = layout_compact(screen) ? 46 : 70;
  r.times_x = (int16_t)(r.service_x + r.service_w);
  r.column_w = (int16_t)((cell_w - r.times_x - inset) / TIME_COLUMNS);
  return r;
}

CodeEntryLayout layout_code_entry(LayoutScreen screen, int16_t canvas_w, int16_t canvas_h) {
  CodeEntryLayout c;
  c.hint_h = 22;
  if (layout_compact(screen)) {
    c.small_fonts = true;
    c.title_y = 2;
    c.box_w = 24;
    c.box_h = 38;
    c.box_gap = 4;
    c.box_y = 48;
    c.digit_y = 3;
    // The two hints at the bottom of the shorter canvas.
    c.hint_y = (int16_t)(canvas_h - 2 * c.hint_h - 2);
  } else {
    c.small_fonts = false;
    c.title_y = 18;
    c.box_w = 32;
    c.box_h = 46;
    c.box_gap = 6;
    c.box_y = 82;
    c.digit_y = 5;
    c.hint_y = 152;
  }
  const int16_t row_w = (int16_t)(CODE_DIGITS * c.box_w + (CODE_DIGITS - 1) * c.box_gap);
  c.left = (int16_t)((canvas_w - row_w) / 2);
  return c;
}
