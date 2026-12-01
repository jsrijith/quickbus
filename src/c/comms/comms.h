// Messages from the phone (AppMessage). The phone sends each favourite slot
// as its own message; this fills the home StopGroup from them and says when
// it changed. It never touches the screen: the caller redraws.
//
// The phone's side is src/pkjs/protocol.js. Message keys are named in
// package.json's messageKeys.

#pragma once

#include <stdbool.h>

#include "model/stop_group.h"
#include "model/stop_list.h"

typedef struct {
  StopGroup *home;      // filled from the phone's slots
  StopGroup *searched;  // its one stop is the code last searched or picked
  StopList *nearby;     // the stops around the phone
  StopList *bookmarks;  // the saved stops
  // `group` changed; `live` when the message brought times from LTA, rather
  // than a placeholder or a note.
  void (*stops_changed)(StopGroup *group, bool live);
  // The Nearby or Bookmarks list changed.
  void (*list_changed)(StopList *list);
  // Holding Select saved or unsaved the searched stop. `note` says why it
  // couldn't be saved ("Bookmarks are full"), or is "".
  void (*bookmark_changed)(bool saved, const char *note);
} CommsConfig;

// Opens AppMessage and starts filling what `config` points to, which the
// caller owns and keeps alive.
void comms_init(CommsConfig config);

// Asks the phone to fetch the slots again. Returns false if the message
// couldn't be started, such as when one is already on its way.
bool comms_request_refresh(void);

// Asks the phone for every bus at `stop_code`; the answer fills `searched`.
// Returns false if the message couldn't be started.
bool comms_request_search(const char *stop_code);

// Asks the phone for the stops around it; the answer fills `nearby`.
bool comms_request_nearby(void);

// Asks the phone for the saved stops; the answer fills `bookmarks`.
bool comms_request_bookmarks(void);

// Asks the phone to save the stop, or remove it if saved.
bool comms_toggle_bookmark(const char *stop_code, const char *stop_name);

void comms_deinit(void);
