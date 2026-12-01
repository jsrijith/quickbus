#include "demo/demo_arrivals.h"

#include <stddef.h>

typedef struct {
  const char *service;
  int seconds[ARRIVALS_PER_BUS];  // from now; -1 = no bus
  uint8_t load[ARRIVALS_PER_BUS];
} DemoRow;

// Covers each case the screen has to draw: arriving, minutes, an hour or
// more, a missing bus, and each load colour.
static const DemoRow DEMO_ROWS[] = {
  {"10",   {30, 7 * 60 + 10, 15 * 60},  {BUS_LOAD_SEATS, BUS_LOAD_SEATS, BUS_LOAD_SEATS}},
  {"14",   {3 * 60 + 40, 12 * 60, 24 * 60}, {BUS_LOAD_STANDING, BUS_LOAD_SEATS, BUS_LOAD_SEATS}},
  {"16",   {9 * 60, 21 * 60, -1},       {BUS_LOAD_LIMITED, BUS_LOAD_STANDING, BUS_LOAD_UNKNOWN}},
  {"32",   {18 * 60, 34 * 60, 61 * 60}, {BUS_LOAD_SEATS, BUS_LOAD_SEATS, BUS_LOAD_SEATS}},
  {"155",  {1 * 60 + 5, 25 * 60, 48 * 60}, {BUS_LOAD_SEATS, BUS_LOAD_STANDING, BUS_LOAD_SEATS}},
  {"960e", {-1, -1, -1},                {BUS_LOAD_UNKNOWN, BUS_LOAD_UNKNOWN, BUS_LOAD_UNKNOWN}},
};

void demo_arrivals_fill(StopArrivals *a, time_t now) {
  arrivals_init(a, "00000", "Demo Stop");
  for (size_t r = 0; r < sizeof DEMO_ROWS / sizeof DEMO_ROWS[0]; r++) {
    BusRow *row = arrivals_add(a, DEMO_ROWS[r].service);
    if (row == NULL) {
      return;
    }
    for (int i = 0; i < ARRIVALS_PER_BUS; i++) {
      const int s = DEMO_ROWS[r].seconds[i];
      row->next[i] = (s < 0) ? 0 : now + s;
      row->load[i] = DEMO_ROWS[r].load[i];
      row->type[i] = (s < 0) ? BUS_TYPE_UNKNOWN : BUS_TYPE_SINGLE;
    }
  }
}
