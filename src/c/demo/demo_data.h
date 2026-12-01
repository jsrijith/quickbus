// Made-up data for every screen of the mockup, so the look and flow can be
// approved before any real API calls. Only Bookmarks still uses it, until M9.

#pragma once

#include <time.h>

#include "model/stop_group.h"
#include "model/stop_list.h"

// One stop with all its buses, as Search, Nearby or a bookmark would show it.
void demo_stop_fill(StopGroup *g, const char *code, const char *name, time_t now);

// Made-up bookmarks, until M9 keeps real ones.
void demo_bookmarks_fill(StopList *list);
