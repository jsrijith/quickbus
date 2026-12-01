// QuickBus: the watch side. main() sets up the data and the first screen,
// then app_event_loop() waits for events until the user leaves.

#include <pebble.h>

#include "demo/demo_arrivals.h"
#include "model/arrivals.h"
#include "ui/arrivals_window.h"

// The one copy of the data the screen shows. static, so it lives for the
// whole app without taking heap, and the window only reads it.
static StopArrivals s_arrivals;

static void prv_init(void) {
  demo_arrivals_fill(&s_arrivals, time(NULL));
  arrivals_window_push(&s_arrivals);
}

static void prv_deinit(void) {
  // The window frees itself when it closes. Nothing else to free yet.
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
