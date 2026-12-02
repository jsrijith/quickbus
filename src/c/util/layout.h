// Where things go on each watch's screen, worked out from its size and shape
// instead of fixed for one watch. Emery (200x228) keeps the numbers it has
// always had; the 144x168 screens (flint) get smaller ones that fit; round
// screens (gabbro) keep clear of the curved edge.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_layout.c).
// The UI passes in its window's bounds and PBL_IF_ROUND_ELSE(true, false).

#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  int16_t w;
  int16_t h;
  bool round;
} LayoutScreen;

// True for the small screens, which need smaller fonts and boxes.
bool layout_compact(LayoutScreen screen);

// The margin to keep at the left and right of the screen.
int16_t layout_side_inset(LayoutScreen screen);

// A bus row: the service number, then three equal columns for the times.
typedef struct {
  int16_t service_x;
  int16_t service_w;
  int16_t times_x;   // where the first time column starts
  int16_t column_w;  // each of the three
} BusRowLayout;

BusRowLayout layout_bus_row(LayoutScreen screen, int16_t cell_w);

// The stop-code picker, in its canvas below the status bar.
typedef struct {
  int16_t title_y;
  int16_t box_w;
  int16_t box_h;
  int16_t box_gap;
  int16_t left;     // x of the first box, so the row is centred
  int16_t box_y;
  int16_t digit_y;  // the digit's offset inside its box
  int16_t hint_y;   // the first of the two hint lines
  int16_t hint_h;
  bool small_fonts;  // GOTHIC_18_BOLD title and GOTHIC_24_BOLD digits
} CodeEntryLayout;

CodeEntryLayout layout_code_entry(LayoutScreen screen, int16_t canvas_w, int16_t canvas_h);
