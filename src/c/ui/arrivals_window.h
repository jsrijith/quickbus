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

typedef struct {
  // Select on the More row. If NULL, there is no More row.
  void (*more)(void);
  // Select on a bus: fetch again. Notes and messages can't be picked. May be NULL.
  void (*refresh)(void);
  // Holding Select anywhere on the screen. May be NULL.
  void (*hold)(void);
  // The window came on screen (true) or left it (false), such as when
  // another window opened on top. May be NULL.
  void (*shown)(const StopGroup *stops, bool shown);
} ArrivalsHandlers;

// Creates the window and shows it. The returned pointer is valid until the
// window closes.
ArrivalsWindow *arrivals_window_push(const StopGroup *stops, ArrivalsHandlers handlers);

// Redraws the rows from the current data.
void arrivals_window_refresh(ArrivalsWindow *w);
