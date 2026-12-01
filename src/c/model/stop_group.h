// The stops one arrivals screen shows, in order: the home screen's favourite
// slots (up to 4), or the single stop that Search, Nearby or a bookmark opens.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_stop_group.c).

#pragma once

#include "model/arrivals.h"

#define MAX_STOPS 4  // favourite slots on the home screen

typedef struct {
  StopArrivals stops[MAX_STOPS];
  int count;
} StopGroup;

// Empties `g`.
void stop_group_init(StopGroup *g);

// Adds a stop with no buses yet and returns it to fill in, or NULL when
// MAX_STOPS are used.
StopArrivals *stop_group_add(StopGroup *g, const char *stop_code, const char *stop_name);

// Sets slot `index` to a stop with no buses yet and returns it to fill in, or
// NULL when `index` is outside 0..MAX_STOPS-1. Slots up to `index` that didn't
// exist yet are added empty.
StopArrivals *stop_group_set(StopGroup *g, int index, const char *stop_code,
                             const char *stop_name);

// Drops the slots from `count` on. Never adds slots; ignores a negative count.
void stop_group_truncate(StopGroup *g, int count);

int stop_group_count(const StopGroup *g);

// The stop at `index`, or NULL when there is none.
const StopArrivals *stop_group_stop(const StopGroup *g, int index);
