// Messages from the phone (AppMessage). The phone sends each favourite slot
// as its own message; this fills the home StopGroup from them and says when
// it changed. It never touches the screen: the caller redraws.
//
// The phone's side is src/pkjs/protocol.js. Message keys are named in
// package.json's messageKeys.

#pragma once

#include "model/stop_group.h"

typedef void (*CommsChangedHandler)(void);

// Opens AppMessage and starts filling `home`, which the caller owns and keeps
// alive. `on_change` runs after each message that changed it.
void comms_init(StopGroup *home, CommsChangedHandler on_change);

void comms_deinit(void);
