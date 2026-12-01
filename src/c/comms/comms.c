#include "comms/comms.h"

#include <pebble.h>

#include "model/rows_codec.h"

// The Cmd values, as in CMD in src/pkjs/protocol.js.
#define CMD_REFRESH 1  // to the phone: fetch the slots again
#define CMD_STOP 2     // one slot's stop, its buses and its note
#define CMD_SLOTS 3    // no slots, and a note for the whole screen
#define CMD_LOADING 4  // like CMD_STOP, but a placeholder (see handle_stop)
#define CMD_SEARCH 5   // to the phone: every bus at StopCode
#define CMD_RESULT 6   // the answer to CMD_SEARCH, for the stop screen
#define CMD_NEARBY 7   // to the phone: the stops around it
#define CMD_NEARBY_LIST 8  // those stops, or a note saying why there are none
#define CMD_BOOKMARKS 9        // to the phone: the saved stops
#define CMD_BOOKMARK_LIST 10   // those stops, like CMD_NEARBY_LIST
#define CMD_BOOKMARK_TOGGLE 11 // to the phone: save or unsave a stop
#define CMD_BOOKMARK_STATE 12  // whether that stop is now saved

// Big enough for the largest message: one stop with 16 buses is about 450
// bytes. The watch only sends small requests.
#define INBOX_SIZE 1024
#define OUTBOX_SIZE 64

static CommsConfig s_config;
static StopGroup *s_home;
static StopGroup *s_searched;  // the stop screen's one stop

// The phone sends JS numbers as 4-byte ints, but read any int size safely.
static bool tuple_int(const Tuple *t, int32_t *out) {
  if (t == NULL || (t->type != TUPLE_INT && t->type != TUPLE_UINT)) {
    return false;
  }
  switch (t->length) {
    case 1: *out = (t->type == TUPLE_INT) ? t->value->int8 : t->value->uint8; return true;
    case 2: *out = (t->type == TUPLE_INT) ? t->value->int16 : t->value->uint16; return true;
    case 4: *out = (t->type == TUPLE_INT) ? t->value->int32 : (int32_t)t->value->uint32; return true;
    default: return false;
  }
}

static const char *tuple_text(const Tuple *t) {
  return (t != NULL && t->type == TUPLE_CSTRING) ? t->value->cstring : NULL;
}

// One slot: its stop and its buses. A placeholder (CMD_LOADING) marks the
// slot as loading; if that slot already holds the same stop, such as one
// restored from the saved home screen, it keeps its times. Real times clear
// the mark, and bring the slot's problem note if there is one.
static void handle_stop(DictionaryIterator *iter, bool placeholder) {
  int32_t slot;
  const char *code = tuple_text(dict_find(iter, MESSAGE_KEY_StopCode));
  const char *name = tuple_text(dict_find(iter, MESSAGE_KEY_StopName));
  const Tuple *rows = dict_find(iter, MESSAGE_KEY_Rows);
  if (!tuple_int(dict_find(iter, MESSAGE_KEY_Slot), &slot) || code == NULL || name == NULL ||
      rows == NULL || rows->type != TUPLE_BYTE_ARRAY) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Stop message is missing a field");
    return;
  }

  if (placeholder && stop_group_same_stop(s_home, (int)slot, code)) {
    s_home->stops[slot].loading = true;
    stop_group_set_note(s_home, NULL);
    return;
  }

  StopArrivals *stop = stop_group_set(s_home, (int)slot, code, name);
  if (stop == NULL) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Slot %d is out of range", (int)slot);
    return;
  }
  if (!rows_unpack(stop, rows->value->data, rows->length)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Slot %d: malformed rows (%d bytes)", (int)slot,
            (int)rows->length);
  }
  arrivals_set_note(stop, placeholder ? NULL : tuple_text(dict_find(iter, MESSAGE_KEY_Note)));
  stop->loading = placeholder;
  // There are stops now, so no note for the whole screen.
  stop_group_set_note(s_home, NULL);
}

// The answer to a search. Only taken if it is for the stop now on the stop
// screen: a late answer for an earlier code is dropped.
static void handle_result(DictionaryIterator *iter) {
  const char *code = tuple_text(dict_find(iter, MESSAGE_KEY_StopCode));
  const Tuple *rows = dict_find(iter, MESSAGE_KEY_Rows);
  if (code == NULL || rows == NULL || rows->type != TUPLE_BYTE_ARRAY) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Result message is missing a field");
    return;
  }
  if (!stop_group_same_stop(s_searched, 0, code)) {
    return;
  }
  StopArrivals *stop = &s_searched->stops[0];
  // The phone fills in the name from LTA's stop list when it has one.
  const char *name = tuple_text(dict_find(iter, MESSAGE_KEY_StopName));
  if (name != NULL && name[0] != '\0') {
    arrivals_set_name(stop, name);
  }
  if (!rows_unpack(stop, rows->value->data, rows->length)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Result: malformed rows (%d bytes)", (int)rows->length);
  }
  arrivals_set_note(stop, tuple_text(dict_find(iter, MESSAGE_KEY_Note)));
  int32_t saved;
  stop->bookmarked = tuple_int(dict_find(iter, MESSAGE_KEY_Saved), &saved) && saved;
  stop->loading = false;
  s_config.stops_changed(s_searched, true);
}

// Whether the stop just held is now saved. Only for the stop on the stop
// screen: an answer for one already left is dropped.
static void handle_bookmark_state(DictionaryIterator *iter) {
  const char *code = tuple_text(dict_find(iter, MESSAGE_KEY_StopCode));
  int32_t saved;
  if (code == NULL || !tuple_int(dict_find(iter, MESSAGE_KEY_Saved), &saved) ||
      !stop_group_same_stop(s_searched, 0, code)) {
    return;
  }
  s_searched->stops[0].bookmarked = saved;
  const char *note = tuple_text(dict_find(iter, MESSAGE_KEY_Note));
  s_config.bookmark_changed(saved, note ? note : "");
}

// The Nearby or Bookmarks list, or a note saying why it's empty.
static void handle_list(DictionaryIterator *iter, StopList *list) {
  const Tuple *stops = dict_find(iter, MESSAGE_KEY_Stops);
  if (stops == NULL || stops->type != TUPLE_BYTE_ARRAY) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "List message is missing its stops");
    return;
  }
  if (!stop_list_unpack(list, stops->value->data, stops->length)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "List: malformed stops (%d bytes)", (int)stops->length);
  }
  stop_list_set_note(list, tuple_text(dict_find(iter, MESSAGE_KEY_Note)));
  s_config.list_changed(list);
}

static void inbox_received(DictionaryIterator *iter, void *context) {
  int32_t cmd;
  if (!tuple_int(dict_find(iter, MESSAGE_KEY_Cmd), &cmd)) {
    return;
  }
  if (cmd == CMD_RESULT) {
    handle_result(iter);
    return;
  }
  if (cmd == CMD_NEARBY_LIST || cmd == CMD_BOOKMARK_LIST) {
    handle_list(iter, cmd == CMD_NEARBY_LIST ? s_config.nearby : s_config.bookmarks);
    return;
  }
  if (cmd == CMD_BOOKMARK_STATE) {
    handle_bookmark_state(iter);
    return;
  }
  if (cmd == CMD_STOP || cmd == CMD_LOADING) {
    handle_stop(iter, cmd == CMD_LOADING);
  } else if (cmd == CMD_SLOTS) {
    stop_group_set_note(s_home, tuple_text(dict_find(iter, MESSAGE_KEY_Note)));
  } else {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Unknown command %d", (int)cmd);
    return;
  }

  // Every message says how many slots there are now, so slots removed in
  // the phone's settings disappear.
  int32_t count;
  if (tuple_int(dict_find(iter, MESSAGE_KEY_SlotCount), &count)) {
    stop_group_truncate(s_home, (int)count);
  }
  s_config.stops_changed(s_home, cmd == CMD_STOP);
}

static void inbox_dropped(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_WARNING, "Message dropped: %d", (int)reason);
}

void comms_init(CommsConfig config) {
  s_config = config;
  s_home = config.home;
  s_searched = config.searched;
  app_message_register_inbox_received(inbox_received);
  app_message_register_inbox_dropped(inbox_dropped);
  app_message_open(INBOX_SIZE, OUTBOX_SIZE);
}

bool comms_request_refresh(void) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) {
    return false;
  }
  dict_write_int32(out, MESSAGE_KEY_Cmd, CMD_REFRESH);
  return app_message_outbox_send() == APP_MSG_OK;
}

bool comms_request_search(const char *stop_code) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) {
    return false;
  }
  dict_write_int32(out, MESSAGE_KEY_Cmd, CMD_SEARCH);
  dict_write_cstring(out, MESSAGE_KEY_StopCode, stop_code);
  return app_message_outbox_send() == APP_MSG_OK;
}

bool comms_request_nearby(void) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) {
    return false;
  }
  dict_write_int32(out, MESSAGE_KEY_Cmd, CMD_NEARBY);
  return app_message_outbox_send() == APP_MSG_OK;
}

bool comms_request_bookmarks(void) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) {
    return false;
  }
  dict_write_int32(out, MESSAGE_KEY_Cmd, CMD_BOOKMARKS);
  return app_message_outbox_send() == APP_MSG_OK;
}

bool comms_toggle_bookmark(const char *stop_code, const char *stop_name) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) {
    return false;
  }
  dict_write_int32(out, MESSAGE_KEY_Cmd, CMD_BOOKMARK_TOGGLE);
  dict_write_cstring(out, MESSAGE_KEY_StopCode, stop_code);
  dict_write_cstring(out, MESSAGE_KEY_StopName, stop_name);
  return app_message_outbox_send() == APP_MSG_OK;
}

void comms_deinit(void) {
  app_message_deregister_callbacks();
}
