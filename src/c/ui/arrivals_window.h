// The main screen: one stop's buses, one row per service.
//
// It reads a StopArrivals that the caller owns and keeps alive. It never
// fetches or changes data: call arrivals_window_refresh() after the data
// changes.

#pragma once

#include "model/arrivals.h"

// Creates the window and shows it. Back on this window closes the app.
void arrivals_window_push(const StopArrivals *arrivals);

// Redraws the rows from the current data.
void arrivals_window_refresh(void);
