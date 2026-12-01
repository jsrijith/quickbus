// The saved home screen: packed when the app closes, unpacked on the next
// launch so the last times show at once.

#include <string.h>

#include "model/snapshot.h"
#include "test.h"

static const time_t SAVED = 1764590400;

static void fill(StopGroup *g) {
  stop_group_init(g);
  StopArrivals *home = stop_group_add(g, "00001", "Home");
  BusRow *row = arrivals_add(home, "10");
  row->next[0] = SAVED + 90;
  row->next[1] = SAVED + 600;
  row->load[0] = BUS_LOAD_STANDING;
  row->type[1] = BUS_TYPE_DOUBLE;
  arrivals_add(home, "20");
  arrivals_set_note(home, "Updating...");
  stop_group_add(g, "00002", "A long name: the most a stop name can hold");
}

static void test_round_trip(void) {
  StopGroup g;
  fill(&g);
  uint8_t data[SNAPSHOT_MAX_BYTES];
  const size_t len = snapshot_pack(&g, SAVED, data, sizeof data);
  CHECK(len > 0);

  StopGroup back;
  time_t saved_at = 0;
  CHECK(snapshot_unpack(&back, &saved_at, data, len));
  CHECK_INT(saved_at, SAVED);
  CHECK_INT(stop_group_count(&back), 2);

  const StopArrivals *home = stop_group_stop(&back, 0);
  CHECK_STR(home->stop_code, "00001");
  CHECK_STR(home->stop_name, "Home");
  CHECK_STR(home->note, "");  // notes aren't saved
  CHECK_INT(arrivals_count(home), 2);
  CHECK_STR(arrivals_row(home, 0)->service, "10");
  CHECK_INT(arrivals_row(home, 0)->next[0], SAVED + 90);
  CHECK_INT(arrivals_row(home, 0)->next[1], SAVED + 600);
  CHECK_INT(arrivals_row(home, 0)->load[0], BUS_LOAD_STANDING);
  CHECK_INT(arrivals_row(home, 0)->type[1], BUS_TYPE_DOUBLE);

  const StopArrivals *second = stop_group_stop(&back, 1);
  CHECK_STR(second->stop_name, g.stops[1].stop_name);  // already cut to fit
  CHECK_INT(arrivals_count(second), 0);
  CHECK_STR(stop_group_note(&back), "");
}

static void test_empty_group(void) {
  StopGroup g;
  stop_group_init(&g);
  uint8_t data[SNAPSHOT_MAX_BYTES];
  const size_t len = snapshot_pack(&g, SAVED, data, sizeof data);
  StopGroup back;
  time_t saved_at;
  CHECK(snapshot_unpack(&back, &saved_at, data, len));
  CHECK_INT(stop_group_count(&back), 0);
}

static void test_the_fullest_group_fits(void) {
  StopGroup g;
  stop_group_init(&g);
  for (int s = 0; s < MAX_STOPS; s++) {
    StopArrivals *stop = stop_group_add(&g, "99999", "A stop name of thirty-one chars");
    for (int r = 0; r < MAX_BUS_ROWS; r++) {
      arrivals_add(stop, "960e");
    }
  }
  uint8_t data[SNAPSHOT_MAX_BYTES];
  CHECK(snapshot_pack(&g, SAVED, data, sizeof data) > 0);
}

static void test_refuses_bad_data(void) {
  StopGroup g;
  fill(&g);
  uint8_t data[SNAPSHOT_MAX_BYTES];
  const size_t len = snapshot_pack(&g, SAVED, data, sizeof data);
  StopGroup back;
  time_t saved_at;

  CHECK(!snapshot_unpack(&back, &saved_at, NULL, 0));
  CHECK(!snapshot_unpack(&back, &saved_at, data, len - 1));  // cut short
  CHECK_INT(stop_group_count(&back), 0);  // nothing half-restored

  uint8_t longer[SNAPSHOT_MAX_BYTES + 1];
  memcpy(longer, data, len);
  longer[len] = 0;
  CHECK(!snapshot_unpack(&back, &saved_at, longer, len + 1));  // extra byte

  uint8_t other_version[SNAPSHOT_MAX_BYTES];
  memcpy(other_version, data, len);
  other_version[0] = SNAPSHOT_VERSION + 1;
  CHECK(!snapshot_unpack(&back, &saved_at, other_version, len));

  uint8_t too_many[SNAPSHOT_MAX_BYTES];
  memcpy(too_many, data, len);
  too_many[5] = MAX_STOPS + 1;  // the stop count, after version and time
  CHECK(!snapshot_unpack(&back, &saved_at, too_many, len));

  // Too small a buffer packs nothing.
  CHECK_INT(snapshot_pack(&g, SAVED, data, 4), 0);
}

int main(void) {
  test_round_trip();
  test_empty_group();
  test_the_fullest_group_fits();
  test_refuses_bad_data();
  return test_report();
}
