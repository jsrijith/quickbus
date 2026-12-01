// QuickBus: the watch side. main() sets up the data and the home screen, then
// app_event_loop() waits for events until the user leaves.
//
// This file also decides what opens when: each screen only reports what was
// picked, so screens never know about each other.
//
//   Home ── More ──► More menu ──► Nearby ─────────► stop list ──► Stop screen
//                                ├─► Bookmarks ─────► stop list ──► Stop screen
//                                └─► Search by code ► digit picker ► Stop screen

#include <pebble.h>

#include "comms/comms.h"
#include "demo/demo_data.h"
#include "model/stop_group.h"
#include "ui/arrivals_window.h"
#include "ui/code_entry_window.h"
#include "ui/more_menu_window.h"
#include "ui/stop_list_window.h"

// static, so they live for the whole app without taking heap. The windows
// only read them.
static StopGroup s_home_stops;  // the favourite slots, filled by the phone
static StopGroup s_one_stop;    // the stop a search, nearby or bookmark opens
static ArrivalsWindow *s_home;

// --- Opening a single stop ------------------------------------------------------

static void open_stop(const char *code, const char *name) {
  demo_stop_fill(&s_one_stop, code, name, time(NULL));
  arrivals_window_push(&s_one_stop, NULL, NULL);
}

static void on_nearby_picked(int index) {
  open_stop(DEMO_NEARBY[index].code, DEMO_NEARBY[index].name);
}

static void on_bookmark_picked(int index) {
  open_stop(DEMO_BOOKMARKS[index].code, DEMO_BOOKMARKS[index].name);
}

static void on_code_entered(const char *code) {
  // The stop's real name comes with LTA's stop list (M8).
  open_stop(code, "Searched stop");
}

// --- The More menu ------------------------------------------------------------

static void open_nearby(void) {
  stop_list_window_push("Nearby", DEMO_NEARBY, DEMO_NEARBY_COUNT, on_nearby_picked);
}

static void open_bookmarks(void) {
  stop_list_window_push("Bookmarks", DEMO_BOOKMARKS, DEMO_BOOKMARKS_COUNT, on_bookmark_picked);
}

static void open_search(void) {
  code_entry_window_push(on_code_entered);
}

static void open_more(void) {
  more_menu_window_push((MoreMenuHandlers){
    .nearby = open_nearby,
    .bookmarks = open_bookmarks,
    .search = open_search,
  });
}

// --- App lifecycle --------------------------------------------------------------

static void on_home_changed(void) {
  arrivals_window_refresh(s_home);
}

// Select on a bus: ask the phone again, keeping the times on screen marked as
// being updated until the new ones arrive.
static void refresh_home(void) {
  if (!comms_request_refresh()) {
    return;  // a message is already on its way; nothing changes
  }
  stop_group_set_stop_notes(&s_home_stops, "Updating...");
  if (stop_group_count(&s_home_stops) == 0) {
    stop_group_set_note(&s_home_stops, "Loading...");
  }
  arrivals_window_refresh(s_home);
}

// The line shown before the phone has sent anything.
static void set_waiting_note(bool phone_connected) {
  if (stop_group_count(&s_home_stops) == 0) {
    stop_group_set_note(&s_home_stops, phone_connected ? "Loading..." : "No phone connection");
  }
}

// The phone connected or disconnected. When it comes back, its side of the
// app starts again and sends the slots by itself.
static void on_phone_connection(bool connected) {
  set_waiting_note(connected);
  arrivals_window_refresh(s_home);
}

static void prv_init(void) {
  // Empty until the phone sends the slots, which it does as soon as it starts.
  stop_group_init(&s_home_stops);
  set_waiting_note(connection_service_peek_pebble_app_connection());
  s_home = arrivals_window_push(&s_home_stops, open_more, refresh_home);
  comms_init(&s_home_stops, on_home_changed);
  connection_service_subscribe((ConnectionHandlers){
    .pebble_app_connection_handler = on_phone_connection,
  });
}

static void prv_deinit(void) {
  connection_service_unsubscribe();
  comms_deinit();
  // Every window frees itself when it closes.
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
