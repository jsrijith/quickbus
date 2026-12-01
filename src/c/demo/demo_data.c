#include "demo/demo_data.h"

#include <stddef.h>

#include "util/distance_fmt.h"

#define MIN(m) ((m) * 60 + 30)  // m minutes and a bit, so it shows as "m"
#define ARR 30                  // under a minute: "Arr"
#define NONE (-1)               // no bus in this slot

typedef struct {
  const char *service;
  int seconds[ARRIVALS_PER_BUS];  // from now, or NONE
  uint8_t load[ARRIVALS_PER_BUS];
} DemoBus;

enum { S = BUS_LOAD_SEATS, D = BUS_LOAD_STANDING, L = BUS_LOAD_LIMITED, U = BUS_LOAD_UNKNOWN };

static void add_buses(StopArrivals *stop, const DemoBus *buses, size_t count, time_t now) {
  if (stop == NULL) {
    return;
  }
  for (size_t b = 0; b < count; b++) {
    BusRow *row = arrivals_add(stop, buses[b].service);
    if (row == NULL) {
      return;
    }
    for (int i = 0; i < ARRIVALS_PER_BUS; i++) {
      const int s = buses[b].seconds[i];
      row->next[i] = (s == NONE) ? 0 : now + s;
      row->load[i] = buses[b].load[i];
      row->type[i] = (s == NONE) ? BUS_TYPE_UNKNOWN : BUS_TYPE_SINGLE;
    }
  }
}

// Every bus at a stop, covering each case a row can show.
static const DemoBus ALL_BUSES[] = {
  {"10", {ARR, MIN(7), MIN(15)}, {S, S, S}},
  {"14", {MIN(3), MIN(12), MIN(24)}, {D, S, S}},
  {"16", {MIN(9), MIN(21), NONE}, {L, D, U}},
  {"32", {MIN(18), MIN(34), MIN(61)}, {S, S, S}},
  {"155", {MIN(1), MIN(25), MIN(48)}, {S, D, S}},
  {"960e", {NONE, NONE, NONE}, {U, U, U}},
};

void demo_stop_fill(StopGroup *g, const char *code, const char *name, time_t now) {
  stop_group_init(g);
  add_buses(stop_group_add(g, code, name), ALL_BUSES, sizeof ALL_BUSES / sizeof ALL_BUSES[0],
            now);
}

void demo_bookmarks_fill(StopList *list) {
  stop_list_init(list);
  stop_list_add(list, "20011", "Home stop", DISTANCE_UNKNOWN);
  stop_list_add(list, "20021", "Office", DISTANCE_UNKNOWN);
  stop_list_add(list, "20031", "Gym", DISTANCE_UNKNOWN);
}
