// How an arrival time becomes the text in a bus row.

#include "test.h"
#include "util/time_fmt.h"

static const time_t NOW = 1764590400;  // 2025-12-01 12:00:00 UTC

static const char *fmt(time_t arrival) {
  static char buf[8];
  time_fmt_minutes(arrival, NOW, buf, sizeof buf);
  return buf;
}

int main(void) {
  // No bus in this slot.
  CHECK_STR(fmt(0), "-");

  // Under a minute away, or already due: arriving.
  CHECK_STR(fmt(NOW - 30), "Arr");
  CHECK_STR(fmt(NOW), "Arr");
  CHECK_STR(fmt(NOW + 59), "Arr");

  // Whole minutes, rounded down.
  CHECK_STR(fmt(NOW + 60), "1");
  CHECK_STR(fmt(NOW + 3 * 60 + 59), "3");
  CHECK_STR(fmt(NOW + 59 * 60 + 59), "59");

  // An hour or more.
  CHECK_STR(fmt(NOW + 60 * 60), "60+");
  CHECK_STR(fmt(NOW + 5 * 60 * 60), "60+");

  // A small buffer is cut short but always ends in a NUL.
  char tiny[3];
  time_fmt_minutes(NOW + 60 * 60, NOW, tiny, sizeof tiny);
  CHECK_STR(tiny, "60");

  // A zero-size buffer is never written.
  char untouched[2] = {'x', 'y'};
  time_fmt_minutes(NOW, NOW, untouched, 0);
  CHECK(untouched[0] == 'x');

  return test_report();
}
