// Made-up data for every screen of the mockup, so the look and flow can be
// approved before any real API calls. Temporary: the phone's data replaces it
// from M2 on.

#pragma once

#include <time.h>

#include "model/stop_group.h"
#include "ui/stop_list_window.h"

// The home screen's favourite slots: two stops, each with only its chosen buses.
void demo_home_fill(StopGroup *g, time_t now);

// One stop with all its buses, as Search, Nearby or a bookmark would show it.
void demo_stop_fill(StopGroup *g, const char *code, const char *name, time_t now);

extern const StopListEntry DEMO_NEARBY[];
extern const int DEMO_NEARBY_COUNT;

extern const StopListEntry DEMO_BOOKMARKS[];
extern const int DEMO_BOOKMARKS_COUNT;
