// An arrivals screen: one section per stop, with a "Name - Code" header, an
// optional note ("Loading...", an error) and one row per bus. With no stops,
// the group's note fills the screen instead ("No phone connection"). The home
// screen ends with a "More" row; a stop screen has no More row.
//
// Several can be open at once (home, then a stop on top), so each window keeps
// its own state, freed when it closes. It reads a StopGroup that the caller
// owns and keeps alive, and never changes the data: call
// arrivals_window_refresh() after the data changes.

#pragma once

#include "model/stop_group.h"

typedef struct ArrivalsWindow ArrivalsWindow;

// Select on the More row.
typedef void (*ArrivalsMoreHandler)(void);

// Select on a bus, a note or the screen's message: fetch again.
typedef void (*ArrivalsRefreshHandler)(void);

// Creates the window and shows it. If `on_more` isn't NULL, the list ends with
// a More row that calls it. `on_refresh` may be NULL. The returned pointer is
// valid until the window closes.
ArrivalsWindow *arrivals_window_push(const StopGroup *stops, ArrivalsMoreHandler on_more,
                                     ArrivalsRefreshHandler on_refresh);

// Redraws the rows from the current data.
void arrivals_window_refresh(ArrivalsWindow *w);
