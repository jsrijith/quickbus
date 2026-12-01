// A stop group: the stops one arrivals screen shows. The home screen's
// favourite slots, or the single stop a search opens.

#include <string.h>

#include "model/stop_group.h"
#include "test.h"

static void test_starts_empty(void) {
  StopGroup g;
  stop_group_init(&g);
  CHECK_INT(stop_group_count(&g), 0);
  CHECK(stop_group_stop(&g, 0) == NULL);
}

static void test_add_sets_up_the_stop(void) {
  StopGroup g;
  stop_group_init(&g);

  StopArrivals *stop = stop_group_add(&g, "00001", "Bus stop name 1");
  CHECK(stop != NULL);
  CHECK_STR(stop->stop_code, "00001");
  CHECK_STR(stop->stop_name, "Bus stop name 1");
  CHECK_INT(arrivals_count(stop), 0);
  CHECK_INT(stop_group_count(&g), 1);
  CHECK(stop_group_stop(&g, 0) == stop);
}

static void test_keeps_slot_order(void) {
  StopGroup g;
  stop_group_init(&g);
  stop_group_add(&g, "00001", "First");
  stop_group_add(&g, "00002", "Second");
  CHECK_STR(stop_group_stop(&g, 0)->stop_code, "00001");
  CHECK_STR(stop_group_stop(&g, 1)->stop_code, "00002");
}

static void test_stops_have_their_own_rows(void) {
  StopGroup g;
  stop_group_init(&g);
  StopArrivals *first = stop_group_add(&g, "00001", "First");
  StopArrivals *second = stop_group_add(&g, "00002", "Second");
  arrivals_add(first, "10");
  arrivals_add(first, "20");
  arrivals_add(second, "70");
  CHECK_INT(arrivals_count(first), 2);
  CHECK_INT(arrivals_count(second), 1);
  CHECK_STR(arrivals_row(second, 0)->service, "70");
}

static void test_holds_at_most_max_stops(void) {
  StopGroup g;
  stop_group_init(&g);
  for (int i = 0; i < MAX_STOPS; i++) {
    CHECK(stop_group_add(&g, "00001", "Stop") != NULL);
  }
  CHECK(stop_group_add(&g, "00005", "One too many") == NULL);
  CHECK_INT(stop_group_count(&g), MAX_STOPS);
}

static void test_out_of_range_is_null(void) {
  StopGroup g;
  stop_group_init(&g);
  stop_group_add(&g, "00001", "Stop");
  CHECK(stop_group_stop(&g, -1) == NULL);
  CHECK(stop_group_stop(&g, 1) == NULL);
}

static void test_init_empties_it(void) {
  StopGroup g;
  stop_group_init(&g);
  stop_group_add(&g, "00001", "Stop");
  stop_group_init(&g);
  CHECK_INT(stop_group_count(&g), 0);
}

// The phone sends each slot as its own message, in any order, saying how many
// slots there are now.
static void test_set_fills_a_slot_by_number(void) {
  StopGroup g;
  stop_group_init(&g);

  StopArrivals *second = stop_group_set(&g, 1, "00002", "Second");
  CHECK(second != NULL);
  CHECK_INT(stop_group_count(&g), 2);
  CHECK_STR(stop_group_stop(&g, 1)->stop_code, "00002");
  // The slot it skipped over is empty, not left over from before.
  CHECK_STR(stop_group_stop(&g, 0)->stop_code, "");
  CHECK_INT(arrivals_count(stop_group_stop(&g, 0)), 0);

  stop_group_set(&g, 0, "00001", "First");
  CHECK_INT(stop_group_count(&g), 2);
  CHECK_STR(stop_group_stop(&g, 0)->stop_code, "00001");

  // Setting a slot again replaces it.
  arrivals_add(second, "70");
  second = stop_group_set(&g, 1, "00003", "Third");
  CHECK_STR(second->stop_name, "Third");
  CHECK_INT(arrivals_count(second), 0);

  CHECK(stop_group_set(&g, MAX_STOPS, "00009", "Too far") == NULL);
  CHECK(stop_group_set(&g, -1, "00009", "Too far") == NULL);
  CHECK_INT(stop_group_count(&g), 2);
}

static void test_truncate(void) {
  StopGroup g;
  stop_group_init(&g);
  stop_group_add(&g, "00001", "First");
  stop_group_add(&g, "00002", "Second");
  stop_group_add(&g, "00003", "Third");

  stop_group_truncate(&g, 2);
  CHECK_INT(stop_group_count(&g), 2);
  CHECK(stop_group_stop(&g, 2) == NULL);

  // It never grows the group, and refuses nonsense.
  stop_group_truncate(&g, 4);
  CHECK_INT(stop_group_count(&g), 2);
  stop_group_truncate(&g, -1);
  CHECK_INT(stop_group_count(&g), 2);

  stop_group_truncate(&g, 0);
  CHECK_INT(stop_group_count(&g), 0);
}

// A line for the whole screen, shown when there are no stops, such as
// "No phone connection".
static void test_group_note(void) {
  StopGroup g;
  stop_group_init(&g);
  CHECK_STR(stop_group_note(&g), "");

  stop_group_set_note(&g, "Loading...");
  CHECK_STR(stop_group_note(&g), "Loading...");

  stop_group_set_note(&g, "A note for the whole screen that goes on and on, much longer than it can be");
  CHECK_INT(strlen(stop_group_note(&g)), sizeof g.note - 1);

  stop_group_set_note(&g, NULL);
  CHECK_STR(stop_group_note(&g), "");

  stop_group_set_note(&g, "Loading...");
  stop_group_init(&g);
  CHECK_STR(stop_group_note(&g), "");
}

// Stops being fetched again keep their times on screen; the status line says
// so, and clears once every stop has its new times.
static void test_loading(void) {
  StopGroup g;
  stop_group_init(&g);
  CHECK(!stop_group_any_loading(&g));
  StopArrivals *first = stop_group_add(&g, "00001", "First");
  arrivals_add(first, "10");
  StopArrivals *second = stop_group_add(&g, "00002", "Second");
  CHECK(!first->loading);  // a new stop isn't loading
  CHECK(!stop_group_any_loading(&g));

  stop_group_set_loading(&g, true);
  CHECK(first->loading && second->loading);
  CHECK(stop_group_any_loading(&g));
  CHECK_INT(arrivals_count(first), 1);  // rows kept

  first->loading = false;
  CHECK(stop_group_any_loading(&g));
  second->loading = false;
  CHECK(!stop_group_any_loading(&g));
}

// The thin line under the time: "Loading...", "Updated 20:41".
static void test_status_line(void) {
  StopGroup g;
  stop_group_init(&g);
  CHECK_STR(stop_group_status(&g), "");
  stop_group_set_status(&g, "Updated 20:41");
  CHECK_STR(stop_group_status(&g), "Updated 20:41");
  stop_group_set_status(&g, "A status line much too long for the line under the time");
  CHECK_INT(strlen(stop_group_status(&g)), sizeof g.status - 1);
  stop_group_set_status(&g, NULL);
  CHECK_STR(stop_group_status(&g), "");
  stop_group_set_status(&g, "Loading...");
  stop_group_init(&g);
  CHECK_STR(stop_group_status(&g), "");
}

static void test_same_stop(void) {
  StopGroup g;
  stop_group_init(&g);
  stop_group_add(&g, "00001", "Home");
  CHECK(stop_group_same_stop(&g, 0, "00001"));
  CHECK(!stop_group_same_stop(&g, 0, "00002"));
  CHECK(!stop_group_same_stop(&g, 1, "00001"));
  CHECK(!stop_group_same_stop(&g, -1, "00001"));
  CHECK(!stop_group_same_stop(&g, 0, NULL));
}

int main(void) {
  test_same_stop();
  test_group_note();
  test_loading();
  test_status_line();
  test_set_fills_a_slot_by_number();
  test_truncate();
  test_starts_empty();
  test_add_sets_up_the_stop();
  test_keeps_slot_order();
  test_stops_have_their_own_rows();
  test_holds_at_most_max_stops();
  test_out_of_range_is_null();
  test_init_empties_it();
  return test_report();
}
