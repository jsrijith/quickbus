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
#include "storage/home_cache.h"
#include "ui/arrivals_window.h"
#include "ui/code_entry_window.h"
#include "ui/more_menu_window.h"
#include "ui/stop_list_window.h"
#include "util/time_fmt.h"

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

// --- Keeping the home screen fresh --------------------------------------------

// LTA updates every 20 seconds; asking more often than this only costs battery.
#define AUTO_REFRESH_MS (30 * 1000)

static AppTimer *s_auto_refresh;
static time_t s_live_at;  // when live times last arrived; 0 if not yet this launch
static time_t s_launch_s;
static uint16_t s_launch_ms;

static int32_t ms_since_launch(void) {
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  return (int32_t)(s - s_launch_s) * 1000 + (int32_t)ms - (int32_t)s_launch_ms;
}

static void auto_refresh(void *context);

// (Re)starts the 30-second countdown to the next quiet refresh.
static void schedule_auto_refresh(void) {
  if (s_auto_refresh == NULL || !app_timer_reschedule(s_auto_refresh, AUTO_REFRESH_MS)) {
    s_auto_refresh = app_timer_register(AUTO_REFRESH_MS, auto_refresh, NULL);
  }
}

// Every 30 seconds while the app is open. Quiet: no "Updating..." note, so
// the screen doesn't flicker; the times just change when new ones arrive.
static void auto_refresh(void *context) {
  s_auto_refresh = NULL;
  if (connection_service_peek_pebble_app_connection()) {
    comms_request_refresh();
  }
  schedule_auto_refresh();
}

static void on_home_changed(bool live) {
  if (live) {
    if (s_live_at == 0) {
      APP_LOG(APP_LOG_LEVEL_INFO, "First live times %d ms after launch", (int)ms_since_launch());
    }
    s_live_at = time(NULL);
  }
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
  schedule_auto_refresh();
}

// What the home screen says while waiting for the phone: on the whole screen
// when there are no stops, or on each stop when there are saved ones.
static void set_waiting_notes(bool phone_connected, time_t saved_at) {
  if (stop_group_count(&s_home_stops) == 0) {
    stop_group_set_note(&s_home_stops, phone_connected ? "Loading..." : "No phone connection");
    return;
  }
  if (phone_connected) {
    stop_group_set_stop_notes(&s_home_stops, "Updating...");
    return;
  }
  char age[16];
  char note[32];
  time_fmt_age(saved_at, time(NULL), age, sizeof age);
  snprintf(note, sizeof note, "No phone. Saved %s", age);
  stop_group_set_stop_notes(&s_home_stops, note);
}

// The phone connected or disconnected. When it comes back, its side of the
// app starts again and sends the slots by itself.
static void on_phone_connection(bool connected) {
  set_waiting_notes(connected, s_live_at);
  arrivals_window_refresh(s_home);
}

// --- App lifecycle --------------------------------------------------------------

static void prv_init(void) {
  time_ms(&s_launch_s, &s_launch_ms);

  // The last saved home screen shows at once; the phone's times replace it.
  time_t saved_at = 0;
  home_cache_load(&s_home_stops, &saved_at);
  set_waiting_notes(connection_service_peek_pebble_app_connection(), saved_at);

  s_home = arrivals_window_push(&s_home_stops, open_more, refresh_home);
  comms_init(&s_home_stops, on_home_changed);
  connection_service_subscribe((ConnectionHandlers){
    .pebble_app_connection_handler = on_phone_connection,
  });
  schedule_auto_refresh();
}

static void prv_deinit(void) {
  if (s_auto_refresh != NULL) {
    app_timer_cancel(s_auto_refresh);
  }
  connection_service_unsubscribe();
  comms_deinit();
  // Saved only if live times arrived, stamped with when they did.
  if (s_live_at != 0) {
    home_cache_save(&s_home_stops, s_live_at);
  }
  // Every window frees itself when it closes.
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
