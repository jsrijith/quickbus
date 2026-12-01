// Unpacking a stop's buses from the bytes the phone sends.
// tests/fixtures/rows_golden.hex is shared with tests/pkjs/protocol.test.js,
// so the phone's packing and the watch's unpacking must agree.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "model/rows_codec.h"
#include "test.h"

// Reads the hex digits of a fixture file, skipping '#' comment lines and
// spaces. Returns the number of bytes read.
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
    if (line[0] == '#') {
      continue;
    }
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
  uint8_t data[ROWS_MAX_BYTES];
  const size_t len = read_hex_fixture("rows_golden.hex", data, sizeof data);
  CHECK_INT(len, 1 + 2 * ROW_BYTES);

  StopArrivals stop;
  arrivals_init(&stop, "00001", "Stop");
  CHECK(rows_unpack(&stop, data, len));
  CHECK_INT(arrivals_count(&stop), 2);

  const BusRow *r = arrivals_row(&stop, 0);
  CHECK_STR(r->service, "10");
  CHECK_INT(r->next[0], 1764590430);
  CHECK_INT(r->next[1], 1764590880);
  CHECK_INT(r->next[2], 0);
  CHECK_INT(r->load[0], BUS_LOAD_SEATS);
  CHECK_INT(r->load[1], BUS_LOAD_STANDING);
  CHECK_INT(r->load[2], BUS_LOAD_UNKNOWN);
  CHECK_INT(r->type[0], BUS_TYPE_SINGLE);
  CHECK_INT(r->type[1], BUS_TYPE_DOUBLE);

  r = arrivals_row(&stop, 1);
  CHECK_STR(r->service, "960e");
  CHECK_INT(r->next[0], 0);

  // The stop's code and name are kept.
  CHECK_STR(stop.stop_code, "00001");
}

static void test_no_rows(void) {
  StopArrivals stop;
  arrivals_init(&stop, "00001", "Stop");
  const uint8_t data[] = {0};
  CHECK(rows_unpack(&stop, data, sizeof data));
  CHECK_INT(arrivals_count(&stop), 0);
}

static void test_replaces_old_rows(void) {
  StopArrivals stop;
  arrivals_init(&stop, "00001", "Stop");
  arrivals_add(&stop, "99");
  arrivals_add(&stop, "98");
  const uint8_t data[] = {0};
  CHECK(rows_unpack(&stop, data, sizeof data));
  CHECK_INT(arrivals_count(&stop), 0);
}

// Anything malformed is refused, and leaves the stop with no rows rather
// than half-filled.
static void test_refuses_bad_input(void) {
  uint8_t good[ROWS_MAX_BYTES];
  const size_t len = read_hex_fixture("rows_golden.hex", good, sizeof good);
  StopArrivals stop;
  arrivals_init(&stop, "00001", "Stop");

  CHECK(!rows_unpack(&stop, NULL, 0));
  CHECK(!rows_unpack(&stop, good, 0));
  CHECK(!rows_unpack(&stop, good, len - 1));  // cut short
  CHECK_INT(arrivals_count(&stop), 0);

  uint8_t longer[ROWS_MAX_BYTES + 1];
  memcpy(longer, good, len);
  longer[len] = 0;
  CHECK(!rows_unpack(&stop, longer, len + 1));  // extra byte

  uint8_t too_many[1] = {MAX_BUS_ROWS + 1};
  CHECK(!rows_unpack(&stop, too_many, sizeof too_many));

  uint8_t bad_load[ROWS_MAX_BYTES];
  memcpy(bad_load, good, len);
  bad_load[1 + 5 + 4] = 9;  // the first bus's load
  CHECK(!rows_unpack(&stop, bad_load, len));

  uint8_t bad_type[ROWS_MAX_BYTES];
  memcpy(bad_type, good, len);
  bad_type[1 + 5 + 5] = 9;  // the first bus's type
  CHECK(!rows_unpack(&stop, bad_type, len));

  CHECK_INT(arrivals_count(&stop), 0);
}

// A service with no zero byte in its 5 still ends in a NUL on the watch.
static void test_five_character_service(void) {
  uint8_t data[1 + ROW_BYTES] = {1, 'A', 'B', 'C', 'D', 'E'};
  StopArrivals stop;
  arrivals_init(&stop, "00001", "Stop");
  CHECK(rows_unpack(&stop, data, sizeof data));
  CHECK_STR(arrivals_row(&stop, 0)->service, "ABCDE");
}

// Packing gives back exactly the golden bytes, so saved stops use the same
// layout as the phone's messages.
static void test_pack_matches_golden(void) {
  uint8_t golden[ROWS_MAX_BYTES];
  const size_t len = read_hex_fixture("rows_golden.hex", golden, sizeof golden);
  StopArrivals stop;
  arrivals_init(&stop, "00001", "Stop");
  CHECK(rows_unpack(&stop, golden, len));

  uint8_t packed[ROWS_MAX_BYTES];
  CHECK_INT(rows_pack(&stop, packed, sizeof packed), len);
  CHECK(memcmp(packed, golden, len) == 0);

  // Too small a buffer packs nothing.
  CHECK_INT(rows_pack(&stop, packed, len - 1), 0);
}

int main(void) {
  test_pack_matches_golden();
  test_golden_bytes();
  test_no_rows();
  test_replaces_old_rows();
  test_refuses_bad_input();
  test_five_character_service();
  return test_report();
}
