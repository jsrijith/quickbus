// The stops one arrivals screen shows, in order: the home screen's favourite
// slots (up to 4), or the single stop that Search, Nearby or a bookmark opens.
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_stop_group.c).

#pragma once

#include <stdbool.h>

#include "model/arrivals.h"

#define MAX_STOPS 4  // favourite slots on the home screen

typedef struct {
  StopArrivals stops[MAX_STOPS];
  int count;
  char note[48];    // for the whole screen when there are no stops; "" for none
  char status[32];  // the thin line under the time, such as "Updated 20:41"
} StopGroup;

// Empties `g`, with no note.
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

// Whether slot `index` holds the stop with this code.
bool stop_group_same_stop(const StopGroup *g, int index, const char *stop_code);

// The line for the whole screen, such as "No phone connection". NULL or ""
// for none; cut to fit.
void stop_group_set_note(StopGroup *g, const char *note);
const char *stop_group_note(const StopGroup *g);

// The thin line under the time: "Loading...", "Updated 20:41". NULL or ""
// for none; cut to fit.
void stop_group_set_status(StopGroup *g, const char *status);
const char *stop_group_status(const StopGroup *g);

// Marks every stop as being fetched again (or not), keeping their buses.
void stop_group_set_loading(StopGroup *g, bool loading);

// Whether any stop is still waiting for its new times.
bool stop_group_any_loading(const StopGroup *g);

// The stop at `index`, or NULL when there is none.
const StopArrivals *stop_group_stop(const StopGroup *g, int index);
