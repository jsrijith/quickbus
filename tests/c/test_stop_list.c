// A list of stops to pick from (Nearby, Bookmarks), unpacked from the bytes
// the phone sends. tests/fixtures/nearby_golden.hex is shared with
// tests/pkjs/nearby.test.js.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "model/stop_list.h"
#include "test.h"
#include "util/distance_fmt.h"

static size_t read_hex_fixture(const char *name, uint8_t *out, size_t max) {
  char path[512];
  snprintf(path, sizeof path, "%s/%s", FIXTURES_DIR, name);
  FILE *f = fopen(path, "r");
  if (f == NULL) {
    fprintf(stderr, "can't open %s\n", path);
    exit(1);
  }
  size_t n = 0;
  int high = -1;
  char line[256];
  while (fgets(line, sizeof line, f) != NULL) {
    if (line[0] == '#') continue;
    for (char *p = line; *p != '\0'; p++) {
      int v;
      if (*p >= '0' && *p <= '9') v = *p - '0';
      else if (*p >= 'a' && *p <= 'f') v = *p - 'a' + 10;
      else continue;
      if (high < 0) {
        high = v;
      } else if (n < max) {
        out[n++] = (uint8_t)(high << 4 | v);
        high = -1;
      }
    }
  }
  fclose(f);
  return n;
}

static void test_golden_bytes(void) {
  uint8_t data[STOP_LIST_MAX_BYTES];
  const size_t len = read_hex_fixture("nearby_golden.hex", data, sizeof data);
  StopList list;
  stop_list_init(&list);
  stop_list_set_note(&list, "Finding your location...");
  CHECK(stop_list_unpack(&list, data, len));
  CHECK_INT(list.count, 2);
  CHECK_STR(list.entries[0].code, "83139");
  CHECK_STR(list.entries[0].name, "Opp Blk 1");
  CHECK_INT(list.entries[0].meters, 80);
  CHECK_STR(list.entries[1].code, "01012");
  CHECK_STR(list.entries[1].name, "Hotel Grand Pacific");
  CHECK_INT(list.entries[1].meters, 1234);
  CHECK_STR(list.note, "Finding your location...");  // the note is set apart
}

static void test_refuses_bad_input(void) {
  uint8_t good[STOP_LIST_MAX_BYTES];
  const size_t len = read_hex_fixture("nearby_golden.hex", good, sizeof good);
  StopList list;
  stop_list_init(&list);

  CHECK(!stop_list_unpack(&list, NULL, 0));
  CHECK(!stop_list_unpack(&list, good, len - 1));  // cut short
  CHECK_INT(list.count, 0);

  uint8_t longer[STOP_LIST_MAX_BYTES + 1];
  memcpy(longer, good, len);
  longer[len] = 0;
  CHECK(!stop_list_unpack(&list, longer, len + 1));  // extra byte

  uint8_t too_many[1] = {MAX_LIST_STOPS + 1};
  CHECK(!stop_list_unpack(&list, too_many, 1));

  uint8_t long_name[1 + 5 + 2 + 1 + 40] = {1, '1', '2', '3', '4', '5', 0, 0, 40};
  CHECK(!stop_list_unpack(&list, long_name, sizeof long_name));
  CHECK_INT(list.count, 0);

  const uint8_t empty[1] = {0};
  CHECK(stop_list_unpack(&list, empty, 1));
  CHECK_INT(list.count, 0);
}

static void test_add_and_note(void) {
  StopList list;
  stop_list_init(&list);
  CHECK_STR(list.note, "");
  CHECK(stop_list_add(&list, "20011", "Home stop", DISTANCE_UNKNOWN));
  CHECK_INT(list.count, 1);
  CHECK_INT(list.entries[0].meters, DISTANCE_UNKNOWN);
  for (int i = 1; i < MAX_LIST_STOPS; i++) {
    CHECK(stop_list_add(&list, "20012", "Stop", 5));
  }
  CHECK(!stop_list_add(&list, "20013", "One too many", 5));
  stop_list_set_note(&list, "A note for the list that goes on far longer than it may");
  CHECK_INT(strlen(list.note), sizeof list.note - 1);
}

static void test_distance_text(void) {
  char text[12];
  distance_fmt(0, text, sizeof text);
  CHECK_STR(text, "0 m");
  distance_fmt(80, text, sizeof text);
  CHECK_STR(text, "80 m");
  distance_fmt(999, text, sizeof text);
  CHECK_STR(text, "999 m");
  distance_fmt(1000, text, sizeof text);
  CHECK_STR(text, "1.0 km");
  distance_fmt(1234, text, sizeof text);
  CHECK_STR(text, "1.2 km");
  distance_fmt(1250, text, sizeof text);
  CHECK_STR(text, "1.2 km");  // rounded down, like the minutes
  distance_fmt(65534, text, sizeof text);
  CHECK_STR(text, "65.5 km");
  distance_fmt(DISTANCE_UNKNOWN, text, sizeof text);
  CHECK_STR(text, "");
}

int main(void) {
  test_golden_bytes();
  test_refuses_bad_input();
  test_add_and_note();
  test_distance_text();
  return test_report();
}
