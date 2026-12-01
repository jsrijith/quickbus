// An arrivals screen: one section per stop, with a "Name - Code" header and
// one row per bus. The home screen shows the favourite slots and ends with a
// "More" row; a stop screen shows one stop and has no More row.
//
// Several can be open at once (home, then a stop on top), so each window keeps
// its own state, freed when it closes. It reads a StopGroup that the caller
// owns and keeps alive, and never changes the data: call
// arrivals_window_refresh() after the data changes.

#pragma once

#include "model/stop_group.h"

typedef struct ArrivalsWindow ArrivalsWindow;

// Called when Select is pressed on the More row.
typedef void (*ArrivalsMoreHandler)(void);

// Creates the window and shows it. If `on_more` isn't NULL, the list ends with
// a More row that calls it. The returned pointer is valid until the window
// closes.
ArrivalsWindow *arrivals_window_push(const StopGroup *stops, ArrivalsMoreHandler on_more);

// Redraws the rows from the current data.
void arrivals_window_refresh(ArrivalsWindow *w);
