// Messages from the phone (AppMessage). The phone sends each favourite slot
// as its own message; this fills the home StopGroup from them and says when
// it changed. It never touches the screen: the caller redraws.
//
// The phone's side is src/pkjs/protocol.js. Message keys are named in
// package.json's messageKeys.

#pragma once

#include <stdbool.h>

#include "model/stop_group.h"

// `group` is the one that changed: the home screen's or the searched stop's.
// `live` is true when the message brought times from LTA, rather than a
// placeholder or a note.
typedef void (*CommsChangedHandler)(StopGroup *group, bool live);

// Opens AppMessage and starts filling `home` from the phone's slots, and
// `searched` (whose one stop is the code last searched) from search results.
// The caller owns both and keeps them alive. `on_change` runs after each
// message that changed one.
void comms_init(StopGroup *home, StopGroup *searched, CommsChangedHandler on_change);

// Asks the phone to fetch the slots again. Returns false if the message
// couldn't be started, such as when one is already on its way.
bool comms_request_refresh(void);

// Asks the phone for every bus at `stop_code`; the answer fills `searched`.
// Returns false if the message couldn't be started.
bool comms_request_search(const char *stop_code);

void comms_deinit(void);
