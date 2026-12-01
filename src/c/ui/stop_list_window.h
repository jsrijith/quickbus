// A list of stops to pick from: Nearby (with distances) and Bookmarks share
// it. Each row is the stop's name, with its code and distance ("83139   80 m")
// underneath. While the list is empty, its note fills the screen instead
// ("Finding your location...").
//
// It reads a StopList that the caller owns and keeps alive, and never changes
// it: call stop_list_window_refresh() after the list changes.

#pragma once

#include "model/stop_list.h"

typedef struct StopListWindow StopListWindow;

typedef struct {
  // Select on a stop.
  void (*select)(const StopListEntry *entry);
  // The window closed; its pointer is no longer valid. May be NULL.
  void (*closed)(void);
} StopListHandlers;

StopListWindow *stop_list_window_push(const char *title, const StopList *list,
                                      StopListHandlers handlers);

void stop_list_window_refresh(StopListWindow *w);
