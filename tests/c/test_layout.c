// Where things go on each watch's screen. Emery's numbers are the ones the
// app has always used, so its screens look the same; the 144x168 and round
// screens get layouts that fit.

#include "test.h"
#include "util/layout.h"

// The three watches, as their windows' root layers see them.
static const LayoutScreen EMERY = {.w = 200, .h = 228, .round = false};
static const LayoutScreen FLINT = {.w = 144, .h = 168, .round = false};
static const LayoutScreen GABBRO = {.w = 260, .h = 260, .round = true};

#define STATUS_BAR_EMERY 20
#define STATUS_BAR_FLINT 16
#define STATUS_BAR_GABBRO 20

// The three times must fit "Arr" and "60+" in GOTHIC_24_BOLD, about 26 px.
#define MIN_TIME_COLUMN 26

static void check_bus_row_fits(int cell_w, BusRowLayout r) {
  CHECK(r.service_x >= 0);
  CHECK(r.times_x >= r.service_x + r.service_w);
  CHECK(r.column_w >= MIN_TIME_COLUMN);
  CHECK(r.times_x + 3 * r.column_w <= cell_w);
}

static void check_code_entry_fits(int canvas_w, int canvas_h, CodeEntryLayout c) {
  const int row_w = 5 * c.box_w + 4 * c.box_gap;
  CHECK_INT(c.left, (canvas_w - row_w) / 2);
  CHECK(c.left >= 0);
  // The arrows above and below the selected box (10 px away), then the hints.
  CHECK(c.box_y - 10 - 6 >= c.title_y + 20);
  CHECK(c.hint_y >= c.box_y + c.box_h + 10);
  CHECK(c.hint_y + 2 * c.hint_h <= canvas_h);
}

int main(void) {
  // --- Emery: exactly the numbers it has always used ---------------------
  CHECK(!layout_compact(EMERY));

  BusRowLayout r = layout_bus_row(EMERY, EMERY.w);
  CHECK_INT(r.service_x, 6);
  CHECK_INT(r.service_w, 70);
  CHECK_INT(r.times_x, 76);
  CHECK_INT(r.column_w, 39);  // (200 - 76 - 6) / 3
  check_bus_row_fits(EMERY.w, r);

  CodeEntryLayout c = layout_code_entry(EMERY, EMERY.w, EMERY.h - STATUS_BAR_EMERY);
  CHECK_INT(c.box_w, 32);
  CHECK_INT(c.box_h, 46);
  CHECK_INT(c.box_gap, 6);
  CHECK_INT(c.left, 8);
  CHECK_INT(c.box_y, 82);
  CHECK_INT(c.title_y, 18);
  CHECK_INT(c.digit_y, 5);
  CHECK_INT(c.hint_y, 152);
  CHECK_INT(c.hint_h, 22);
  CHECK(!c.small_fonts);
  check_code_entry_fits(EMERY.w, EMERY.h - STATUS_BAR_EMERY, c);

  // --- Pebble 2 Duo: everything fits in 144x168 ---------------------------
  CHECK(layout_compact(FLINT));

  r = layout_bus_row(FLINT, FLINT.w);
  CHECK_INT(r.service_w, 46);  // "CT18" or "960e" in GOTHIC_24_BOLD
  check_bus_row_fits(FLINT.w, r);

  c = layout_code_entry(FLINT, FLINT.w, FLINT.h - STATUS_BAR_FLINT);
  CHECK(c.small_fonts);
  check_code_entry_fits(FLINT.w, FLINT.h - STATUS_BAR_FLINT, c);

  // --- Round 2: fits, and keeps clear of the curved edge ----------------
  CHECK(!layout_compact(GABBRO));

  r = layout_bus_row(GABBRO, GABBRO.w);
  CHECK(r.service_x >= 18);
  CHECK(r.times_x + 3 * r.column_w <= GABBRO.w - 18);
  check_bus_row_fits(GABBRO.w, r);

  c = layout_code_entry(GABBRO, GABBRO.w, GABBRO.h - STATUS_BAR_GABBRO);
  check_code_entry_fits(GABBRO.w, GABBRO.h - STATUS_BAR_GABBRO, c);

  // The margin to keep at each side.
  CHECK_INT(layout_side_inset(EMERY), 6);
  CHECK_INT(layout_side_inset(FLINT), 6);
  CHECK(layout_side_inset(GABBRO) >= 18);

  return test_report();
}
