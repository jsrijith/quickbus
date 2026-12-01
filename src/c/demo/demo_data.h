// Made-up data for every screen of the mockup, so the look and flow can be
// approved before any real API calls. The home screen's slots now come from
// the phone; the rest is replaced as each screen gets live data (M7 to M9).

#pragma once

#include <time.h>

#include "model/stop_group.h"
#include "ui/stop_list_window.h"

// One stop with all its buses, as Search, Nearby or a bookmark would show it.
void demo_stop_fill(StopGroup *g, const char *code, const char *name, time_t now);

extern const StopListEntry DEMO_NEARBY[];
extern const int DEMO_NEARBY_COUNT;

extern const StopListEntry DEMO_BOOKMARKS[];
extern const int DEMO_BOOKMARKS_COUNT;
