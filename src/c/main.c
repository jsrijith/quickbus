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
#include "model/stop_group.h"
#include "model/stop_list.h"
#include "storage/home_cache.h"
#include "ui/arrivals_window.h"
#include "ui/code_entry_window.h"
#include "ui/more_menu_window.h"
#include "ui/stop_list_window.h"
#include "util/time_fmt.h"

// LTA updates every 20 seconds; asking more often than this only costs battery.
#define AUTO_REFRESH_MS (30 * 1000)

// static, so they live for the whole app without taking heap. The windows
// only read them.
static StopGroup s_home_stops;  // the favourite slots, filled by the phone
static StopGroup s_one_stop;    // the stop a search, nearby or bookmark opens
static ArrivalsWindow *s_home;
static ArrivalsWindow *s_stop_window;  // while the stop screen is open
static StopList s_nearby;              // the stops around the phone
static StopList s_bookmarks;           // the saved stops, from the phone
static StopListWindow *s_nearby_window;     // while the Nearby list is open
static StopListWindow *s_bookmarks_window;  // while the Bookmarks list is open

// The arrivals screen on show, or NULL in a menu: the one auto-refresh fetches.
static const StopGroup *s_visible;

static AppTimer *s_auto_refresh;
static time_t s_home_data_at;  // when the home times are from: live, or the saved ones
static time_t s_home_live_at;  // when live home times last arrived; 0 if not yet
static time_t s_launch_s;
static uint16_t s_launch_ms;

// --- Small helpers --------------------------------------------------------------

static int32_t ms_since_launch(void) {
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  return (int32_t)(s - s_launch_s) * 1000 + (int32_t)ms - (int32_t)s_launch_ms;
}

// "Updated 20:41" (or another word before the time), in the watch's 12- or
// 24-hour style.
static void set_time_status(StopGroup *g, const char *word, time_t when) {
  char clock[8];
  char status[24];
  strftime(clock, sizeof clock, clock_is_24h_style() ? "%H:%M" : "%I:%M", localtime(&when));
  const bool drop_zero = clock[0] == '0' && !clock_is_24h_style();  // "8:41", not "08:41"
  snprintf(status, sizeof status, "%s %s", word, drop_zero ? clock + 1 : clock);
  stop_group_set_status(g, status);
}

static void set_updated_status(StopGroup *g, time_t when) {
  set_time_status(g, "Updated", when);
}

static void schedule_auto_refresh(void);

// --- The stop screen --------------------------------------------------------------

// Asks the phone for every bus at the searched stop. The times on screen stay
// until the new ones arrive.
static void fetch_searched_stop(bool first) {
  StopArrivals *stop = &s_one_stop.stops[0];
  if (!comms_request_search(stop->stop_code)) {
    if (first) {
      arrivals_set_note(stop, connection_service_peek_pebble_app_connection()
                                  ? "Couldn't ask the phone" : "No phone connection");
      stop_group_set_status(&s_one_stop, NULL);
    }
    return;
  }
  stop->loading = true;
  stop_group_set_status(&s_one_stop, first ? "Loading..." : "Updating...");
}

// Select on the stop screen.
static void refresh_stop_screen(void) {
  fetch_searched_stop(false);
  arrivals_window_refresh(s_stop_window);
  schedule_auto_refresh();
}

// Holding Select on the stop screen: save it, or remove it if saved. The
// phone answers with the new state (on_bookmark_changed).
static void toggle_bookmark(void) {
  const StopArrivals *stop = &s_one_stop.stops[0];
  if (!comms_toggle_bookmark(stop->stop_code, stop->stop_name)) {
    stop_group_set_status(&s_one_stop, "Couldn't reach the phone");
    arrivals_window_refresh(s_stop_window);
  }
}

static void on_arrivals_shown(const StopGroup *stops, bool shown) {
  if (shown) {
    s_visible = stops;
  } else if (s_visible == stops) {
    s_visible = NULL;
  }
  if (!shown && stops == &s_one_stop) {
    s_stop_window = NULL;  // it only leaves the screen by closing
  }
}

static void open_stop_screen(void) {
  s_stop_window = arrivals_window_push(&s_one_stop, (ArrivalsHandlers){
    .refresh = refresh_stop_screen,
    .hold = toggle_bookmark,
    .shown = on_arrivals_shown,
  });
}

// Every bus at `code`, live. The phone fills in the name from LTA's stop
// list when `name` isn't known yet; the code shows on the right meanwhile.
static void open_live_stop(const char *code, const char *name) {
  stop_group_init(&s_one_stop);
  stop_group_add(&s_one_stop, code, name);
  fetch_searched_stop(true);
  open_stop_screen();
  schedule_auto_refresh();
}

static void on_code_entered(const char *code) {
  open_live_stop(code, "Bus stop");
}

static void on_nearby_picked(const StopListEntry *entry) {
  open_live_stop(entry->code, entry->name[0] ? entry->name : "Bus stop");
}

static void on_nearby_closed(void) {
  s_nearby_window = NULL;
}

static void on_bookmarks_closed(void) {
  s_bookmarks_window = NULL;
}

// --- The More menu ------------------------------------------------------------

// The list says what it's doing until the phone answers.
static void open_nearby(void) {
  stop_list_init(&s_nearby);
  stop_list_set_note(&s_nearby, comms_request_nearby() ? "Finding nearby stops..."
                                                      : "No phone connection");
  s_nearby_window = stop_list_window_push("Nearby", &s_nearby, (StopListHandlers){
    .select = on_nearby_picked,
    .closed = on_nearby_closed,
  });
}

static void open_bookmarks(void) {
  stop_list_init(&s_bookmarks);
  stop_list_set_note(&s_bookmarks, comms_request_bookmarks() ? "Loading..." : "No phone connection");
  s_bookmarks_window = stop_list_window_push("Bookmarks", &s_bookmarks, (StopListHandlers){
    .select = on_nearby_picked,  // a stop from either list opens the same way
    .closed = on_bookmarks_closed,
  });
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

// --- The home screen ------------------------------------------------------------

// Select on a bus: ask the phone again. The times stay on screen, and the
// status line says they're being updated until every stop has new ones.
static void refresh_home(void) {
  if (!comms_request_refresh()) {
    return;  // a message is already on its way; nothing changes
  }
  stop_group_set_loading(&s_home_stops, true);
  stop_group_set_status(&s_home_stops,
                        stop_group_count(&s_home_stops) ? "Updating..." : "Loading...");
  arrivals_window_refresh(s_home);
  schedule_auto_refresh();
}

// What the home screen says while waiting for the phone. With stops to show,
// the status line says it; with none and no phone, the whole screen does.
static void show_waiting(bool phone_connected) {
  const bool have_stops = stop_group_count(&s_home_stops) > 0;
  if (phone_connected) {
    stop_group_set_note(&s_home_stops, NULL);
    stop_group_set_loading(&s_home_stops, true);
    stop_group_set_status(&s_home_stops, have_stops ? "Updating..." : "Loading...");
  } else if (have_stops) {
    char age[16];
    char status[32];
    time_fmt_age(s_home_data_at, time(NULL), age, sizeof age);
    snprintf(status, sizeof status, "No phone. Saved %s", age);
    stop_group_set_loading(&s_home_stops, false);
    stop_group_set_status(&s_home_stops, status);
  } else {
    stop_group_set_status(&s_home_stops, NULL);
    stop_group_set_note(&s_home_stops, "No phone connection");
  }
}

// The phone connected or disconnected. When it comes back, its side of the
// app starts again and sends the slots by itself.
static void on_phone_connection(bool connected) {
  show_waiting(connected);
  arrivals_window_refresh(s_home);
}

// --- Messages from the phone ------------------------------------------------------

static void on_list_changed(StopList *list) {
  stop_list_window_refresh(list == &s_nearby ? s_nearby_window : s_bookmarks_window);
}

// The phone saved or removed the stop on the stop screen: a short buzz, and
// the status line says which (until the next update).
static void on_bookmark_changed(bool saved, const char *note) {
  vibes_short_pulse();
  stop_group_set_status(&s_one_stop, note[0] ? note : saved ? "Bookmarked" : "Bookmark removed");
  arrivals_window_refresh(s_stop_window);
  // The Bookmarks list underneath, if open, catches up.
  if (s_bookmarks_window != NULL) {
    comms_request_bookmarks();
  }
}

static void on_data_changed(StopGroup *group, bool live) {
  if (group == &s_one_stop) {
    if (live) {
      // "Updated" when buses came back; otherwise "Checked", and the stop's
      // note says why. The line always stays, so the screen never jumps.
      if (arrivals_count(&s_one_stop.stops[0]) > 0) {
        set_updated_status(&s_one_stop, time(NULL));
      } else {
        set_time_status(&s_one_stop, "Checked", time(NULL));
      }
    }
    arrivals_window_refresh(s_stop_window);
    return;
  }

  if (live) {
    if (s_home_live_at == 0) {
      APP_LOG(APP_LOG_LEVEL_INFO, "First live times %d ms after launch", (int)ms_since_launch());
    }
    s_home_live_at = s_home_data_at = time(NULL);
    // "Updating..." stays until every stop has its new times.
    if (!stop_group_any_loading(&s_home_stops)) {
      set_updated_status(&s_home_stops, s_home_data_at);
    }
  } else if (stop_group_count(&s_home_stops) == 0) {
    // The phone says why there's nothing to show; that fills the screen.
    stop_group_set_status(&s_home_stops, NULL);
  }
  arrivals_window_refresh(s_home);
}

// --- Refreshing by itself ---------------------------------------------------------

static void auto_refresh(void *context);

// (Re)starts the 30-second countdown to the next quiet refresh.
static void schedule_auto_refresh(void) {
  if (s_auto_refresh == NULL || !app_timer_reschedule(s_auto_refresh, AUTO_REFRESH_MS)) {
    s_auto_refresh = app_timer_register(AUTO_REFRESH_MS, auto_refresh, NULL);
  }
}

// Every 30 seconds, the arrivals screen on show is fetched again. Quiet: no
// "Updating...", so the screen doesn't flicker; the times just change. In a
// menu, nothing is fetched.
static void auto_refresh(void *context) {
  s_auto_refresh = NULL;
  if (connection_service_peek_pebble_app_connection()) {
    if (s_visible == &s_home_stops) {
      comms_request_refresh();
    } else if (s_visible == &s_one_stop) {
      comms_request_search(s_one_stop.stops[0].stop_code);
    }
  }
  schedule_auto_refresh();
}

// --- App lifecycle --------------------------------------------------------------

static void prv_init(void) {
  time_ms(&s_launch_s, &s_launch_ms);

  // The last saved home screen shows at once; the phone's times replace it.
  if (!home_cache_load(&s_home_stops, &s_home_data_at)) {
    s_home_data_at = 0;
  }
  show_waiting(connection_service_peek_pebble_app_connection());

  s_home = arrivals_window_push(&s_home_stops, (ArrivalsHandlers){
    .more = open_more,
    .refresh = refresh_home,
    .shown = on_arrivals_shown,
  });
  comms_init((CommsConfig){
    .home = &s_home_stops,
    .searched = &s_one_stop,
    .nearby = &s_nearby,
    .bookmarks = &s_bookmarks,
    .stops_changed = on_data_changed,
    .list_changed = on_list_changed,
    .bookmark_changed = on_bookmark_changed,
  });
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
  if (s_home_live_at != 0) {
    home_cache_save(&s_home_stops, s_home_live_at);
  }
  // Every window frees itself when it closes.
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
