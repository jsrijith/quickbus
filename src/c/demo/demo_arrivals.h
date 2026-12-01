// Made-up arrivals for building the screen before the phone sends real ones.
// Temporary: removed once M2 brings data from the phone.

#pragma once

#include <time.h>

#include "model/arrivals.h"

// Fills `a` with a pretend stop whose buses are due relative to `now`.
void demo_arrivals_fill(StopArrivals *a, time_t now);
