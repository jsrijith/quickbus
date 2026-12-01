// Turning arrival times into the text a bus row shows.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_time_fmt.c).

#pragma once

#include <stddef.h>
#include <time.h>

// Writes how long until `arrival`, as seen at `now`, into `buf`:
//   "-"    no bus (arrival is 0)
//   "Arr"  under a minute away, or already due
//   "3"    whole minutes, rounded down
//   "60+"  an hour or more
// The text is cut to fit `size` and always ends in a NUL. Nothing is written
// when `size` is 0.
void time_fmt_minutes(time_t arrival, time_t now, char *buf, size_t size);

// Writes how long before `now` something happened: "just now" (under a
// minute, or in the future), "3 min ago", "2 h ago", "1 day ago", "5 days ago".
// Cut to fit `size`, always ending in a NUL.
void time_fmt_age(time_t then, time_t now, char *buf, size_t size);
