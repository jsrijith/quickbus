// A list of stops to pick from: Nearby (with distances) and Bookmarks share
// it. Each row is the stop's name, with its code and an optional detail such
// as "120 m" underneath.
//
// It reads entries that the caller owns and keeps alive, and calls `on_select`
// with the picked row's index.

#pragma once

typedef struct {
  const char *name;
  const char *code;
  const char *detail;  // NULL for none
} StopListEntry;

typedef void (*StopListSelectHandler)(int index);

void stop_list_window_push(const char *title, const StopListEntry *entries, int count,
                           StopListSelectHandler on_select);
