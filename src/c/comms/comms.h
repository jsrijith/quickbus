// Messages from the phone (AppMessage). The phone sends each favourite slot
// as its own message; this fills the home StopGroup from them and says when
// it changed. It never touches the screen: the caller redraws.
//
// The phone's side is src/pkjs/protocol.js. Message keys are named in
// package.json's messageKeys.

#pragma once

#include <stdbool.h>

#include "model/stop_group.h"

// `live` is true when the message brought times from LTA, rather than a
// placeholder or a note.
typedef void (*CommsChangedHandler)(bool live);

// Opens AppMessage and starts filling `home`, which the caller owns and keeps
// alive. `on_change` runs after each message that changed it.
void comms_init(StopGroup *home, CommsChangedHandler on_change);

// Asks the phone to fetch the slots again. Returns false if the message
// couldn't be started, such as when one is already on its way.
bool comms_request_refresh(void);

void comms_deinit(void);
