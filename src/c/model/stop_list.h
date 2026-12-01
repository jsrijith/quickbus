// A list of stops to pick from: Nearby (with distances) and Bookmarks. While
// it's being filled, or if it can't be, its note says why ("Finding your
// location...", "Location is off for Pebble").
// Pure: no <pebble.h>, so it is tested on the PC (tests/c/test_stop_list.c).
//
// The phone sends it as bytes (the Stops message key): see
// tests/fixtures/nearby_golden.hex for the layout. The phone's side is
// packStops() in src/pkjs/nearby.js.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAX_LIST_STOPS 10
#define STOP_LIST_ENTRY_MAX_BYTES (5 + 2 + 1 + 31)
#define STOP_LIST_MAX_BYTES (1 + MAX_LIST_STOPS * STOP_LIST_ENTRY_MAX_BYTES)

typedef struct {
  char code[6];
  char name[32];
  uint16_t meters;  // DISTANCE_UNKNOWN (util/distance_fmt.h) when not known
} StopListEntry;

typedef struct {
  StopListEntry entries[MAX_LIST_STOPS];
  int count;
  char note[48];  // shown when there are no entries; "" for none
} StopList;

// Empty, with no note.
void stop_list_init(StopList *list);

// Adds a stop; false when the list is full. Strings are cut to fit.
bool stop_list_add(StopList *list, const char *code, const char *name, uint16_t meters);

// NULL or "" for none; cut to fit.
void stop_list_set_note(StopList *list, const char *note);

// Replaces the entries with those in `data`, keeping the note. Returns false,
// leaving no entries, if `data` is malformed.
bool stop_list_unpack(StopList *list, const uint8_t *data, size_t len);
