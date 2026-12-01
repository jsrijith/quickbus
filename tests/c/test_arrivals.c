// The arrivals model: one stop and its bus rows.

#include <string.h>

#include "model/arrivals.h"
#include "test.h"

static void test_init(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Opp Blk 1");
  CHECK_STR(a.stop_code, "83139");
  CHECK_STR(a.stop_name, "Opp Blk 1");
  CHECK_INT(arrivals_count(&a), 0);

  // NULL strings become empty.
  arrivals_init(&a, NULL, NULL);
  CHECK_STR(a.stop_code, "");
  CHECK_STR(a.stop_name, "");
}

static void test_add_and_read(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Opp Blk 1");

  BusRow *row = arrivals_add(&a, "960e");
  CHECK(row != NULL);
  CHECK_STR(row->service, "960e");
  CHECK_INT(arrivals_count(&a), 1);

  // A new row has no buses yet.
  for (int i = 0; i < ARRIVALS_PER_BUS; i++) {
    CHECK_INT(row->next[i], 0);
    CHECK_INT(row->load[i], BUS_LOAD_UNKNOWN);
    CHECK_INT(row->type[i], BUS_TYPE_UNKNOWN);
  }

  CHECK(arrivals_row(&a, 0) == row);
  CHECK(arrivals_row(&a, 1) == NULL);
  CHECK(arrivals_row(&a, -1) == NULL);
}

static void test_long_strings_are_cut(void) {
  StopArrivals a;
  arrivals_init(&a, "1234567890",
                "A stop name far longer than anything the screen could show");
  CHECK_INT(strlen(a.stop_code), sizeof a.stop_code - 1);
  CHECK_INT(strlen(a.stop_name), sizeof a.stop_name - 1);

  BusRow *row = arrivals_add(&a, "ABCDEFGHIJ");
  CHECK_INT(strlen(row->service), sizeof row->service - 1);
}

static void test_full(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Opp Blk 1");
  for (int i = 0; i < MAX_BUS_ROWS; i++) {
    CHECK(arrivals_add(&a, "10") != NULL);
  }
  CHECK(arrivals_add(&a, "11") == NULL);
  CHECK_INT(arrivals_count(&a), MAX_BUS_ROWS);
}

static void test_init_clears_old_rows(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Opp Blk 1");
  BusRow *row = arrivals_add(&a, "10");
  row->next[0] = 12345;

  arrivals_init(&a, "83149", "Blk 2");
  CHECK_INT(arrivals_count(&a), 0);
  row = arrivals_add(&a, "14");
  CHECK_INT(row->next[0], 0);
}

static void test_clear_rows_keeps_the_stop(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Opp Blk 1");
  arrivals_add(&a, "10");
  arrivals_add(&a, "14");
  arrivals_clear_rows(&a);
  CHECK_INT(arrivals_count(&a), 0);
  CHECK_STR(a.stop_code, "83139");
  CHECK_STR(a.stop_name, "Opp Blk 1");
  CHECK_INT(arrivals_add(&a, "16")->next[0], 0);
}

// A short line shown above a stop's buses, such as "Loading..." or an error.
static void test_note(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Opp Blk 1");
  CHECK_STR(a.note, "");

  arrivals_set_note(&a, "Loading...");
  CHECK_STR(a.note, "Loading...");
  arrivals_add(&a, "10");
  arrivals_clear_rows(&a);
  CHECK_STR(a.note, "Loading...");  // clearing rows keeps the note

  arrivals_set_note(&a, "A note far too long to fit in the space a note has");
  CHECK_INT(strlen(a.note), sizeof a.note - 1);

  arrivals_set_note(&a, NULL);
  CHECK_STR(a.note, "");

  arrivals_set_note(&a, "LTA didn't answer");
  arrivals_init(&a, "83149", "Blk 2");
  CHECK_STR(a.note, "");  // a new stop starts with no note
}

// Buses more than a minute past have gone: the later ones move up.
static void test_upcoming_skips_gone_buses(void) {
  const time_t now = 1764590400;
  BusRow row = {.service = "10", .next = {now - 200, now - 30, now + 300}};
  int index[ARRIVALS_PER_BUS];

  CHECK_INT(arrivals_upcoming(&row, now, index), 2);
  CHECK_INT(index[0], 1);  // 30 s past: still "Arr"
  CHECK_INT(index[1], 2);

  BusRow all_gone = {.service = "10", .next = {now - 600, now - 120, 0}};
  CHECK_INT(arrivals_upcoming(&all_gone, now, index), 0);

  BusRow none = {.service = "10"};
  CHECK_INT(arrivals_upcoming(&none, now, index), 0);

  BusRow fine = {.service = "10", .next = {now + 60, now + 600, now + 900}};
  CHECK_INT(arrivals_upcoming(&fine, now, index), 3);
  CHECK_INT(index[0], 0);
  CHECK_INT(index[2], 2);

  // Exactly a minute past still counts.
  BusRow edge = {.service = "10", .next = {now - 60, 0, 0}};
  CHECK_INT(arrivals_upcoming(&edge, now, index), 1);
}

static void test_set_name(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Bus stop");
  arrivals_add(&a, "10");
  arrivals_set_name(&a, "Opp Blk 1");
  CHECK_STR(a.stop_name, "Opp Blk 1");
  CHECK_INT(arrivals_count(&a), 1);  // rows kept
  arrivals_set_name(&a, "A name far too long to fit in the space a name has");
  CHECK_INT(strlen(a.stop_name), sizeof a.stop_name - 1);
}

static void test_bookmarked(void) {
  StopArrivals a;
  arrivals_init(&a, "83139", "Opp Blk 1");
  CHECK(!a.bookmarked);  // a new stop isn't
  a.bookmarked = true;
  arrivals_add(&a, "10");
  arrivals_clear_rows(&a);
  CHECK(a.bookmarked);  // new times don't change it
  arrivals_init(&a, "83149", "Blk 2");
  CHECK(!a.bookmarked);
}

int main(void) {
  test_bookmarked();
  test_set_name();
  test_upcoming_skips_gone_buses();
  test_note();
  test_clear_rows_keeps_the_stop();
  test_init();
  test_add_and_read();
  test_long_strings_are_cut();
  test_full();
  test_init_clears_old_rows();
  return test_report();
}
