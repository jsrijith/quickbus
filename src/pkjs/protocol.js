// What the phone sends the watch, as plain objects that
// Pebble.sendAppMessage() takes. Pure: no Pebble calls, so it is tested in
// Node (tests/pkjs/protocol.test.js).
//
// One message per stop. A stop's buses go in one byte array (Rows), whose
// layout is in tests/fixtures/rows_golden.hex. The watch unpacks it in
// src/c/model/rows_codec.c, and both sides are tested against that file.

var CMD = {
  STOP: 2,   // one slot's stop and its buses
  SLOTS: 3,  // no slots, and a note for the whole screen saying why
  REFRESH: 1,  // from the watch: fetch the slots again
  LOADING: 4,  // like STOP, but a placeholder: the watch keeps the times it has
  SEARCH: 5,   // from the watch: every bus at StopCode, for the stop screen
  RESULT: 6,   // to the watch: the answer to SEARCH
  NEARBY: 7,   // from the watch: the stops around the phone
  NEARBY_LIST: 8,  // to the watch: those stops (Stops), or why there are none (Note)
  BOOKMARKS: 9,        // from the watch: the saved stops
  BOOKMARK_LIST: 10,   // to the watch: those stops, like NEARBY_LIST
  BOOKMARK_TOGGLE: 11, // from the watch: save or unsave StopCode (StopName)
  BOOKMARK_STATE: 12,  // to the watch: whether StopCode is now saved (Saved)
};

var MAX_STOPS = 4;
var MAX_ROWS = 16;
var SERVICE_BYTES = 5;
var BUSES_PER_ROW = 3;
var ROW_BYTES = SERVICE_BYTES + BUSES_PER_ROW * 6;
var MAX_LOAD = 3;  // BUS_LOAD_LIMITED in src/c/model/arrivals.h
var MAX_TYPE = 3;  // BUS_TYPE_BENDY

function inRange(value, max) {
  return value >= 0 && value <= max ? value : 0;
}

function pushU32LE(bytes, value) {
  var v = value >>> 0;
  bytes.push(v & 0xff, (v >>> 8) & 0xff, (v >>> 16) & 0xff, (v >>> 24) & 0xff);
}

// rows: [{ service: '10', next: [epochSeconds or 0, ...], load: [...], type: [...] }]
// Returns an array of byte values. Missing buses are 0; unknown load and type
// values are sent as 0 (unknown).
function packRows(rows) {
  var count = Math.min(rows.length, MAX_ROWS);
  var bytes = [count];
  for (var r = 0; r < count; r++) {
    var row = rows[r];
    var service = String(row.service || '');
    for (var c = 0; c < SERVICE_BYTES; c++) {
      bytes.push(c < service.length ? service.charCodeAt(c) & 0xff : 0);
    }
    for (var i = 0; i < BUSES_PER_ROW; i++) {
      pushU32LE(bytes, (row.next && row.next[i]) || 0);
      bytes.push(inRange((row.load && row.load[i]) || 0, MAX_LOAD));
      bytes.push(inRange((row.type && row.type[i]) || 0, MAX_TYPE));
    }
  }
  return bytes;
}

// One slot's message. stop: { code, name, rows, note }, where note is the
// line shown above its buses ("Loading...", an error), or missing for none.
function stopMessage(slot, slotCount, stop) {
  return {
    Cmd: CMD.STOP,
    Slot: slot,
    SlotCount: slotCount,
    StopCode: stop.code,
    StopName: stop.name,
    Rows: packRows(stop.rows),
    Note: stop.note || '',
  };
}

// A slot that is still loading. The watch shows it like a stop message,
// unless it already shows that stop: then it keeps its times and only takes
// the note, so saved times aren't wiped.
function loadingMessage(slot, slotCount, stop) {
  var message = stopMessage(slot, slotCount, stop);
  message.Cmd = CMD.LOADING;
  return message;
}

// The answer to a search: one stop for the watch's stop screen.
function resultMessage(stop) {
  return {
    Cmd: CMD.RESULT,
    StopCode: stop.code,
    StopName: stop.name || '',
    Rows: packRows(stop.rows),
    Note: stop.note || '',
    Saved: stop.saved ? 1 : 0,
  };
}

// No slots to show, and why: the whole screen shows `note`.
function statusMessage(note) {
  return { Cmd: CMD.SLOTS, SlotCount: 0, Note: note || '' };
}

// stops: [{ code: '00001', name: 'Bus stop name 1', rows: [...] }], in slot
// order. Returns the messages to send, in order.
function stopMessages(stops) {
  var count = Math.min(stops.length, MAX_STOPS);
  if (count === 0) {
    return [statusMessage('')];
  }
  var messages = [];
  for (var s = 0; s < count; s++) {
    messages.push(stopMessage(s, count, stops[s]));
  }
  return messages;
}

module.exports = {
  CMD: CMD,
  ROW_BYTES: ROW_BYTES,
  MAX_STOPS: MAX_STOPS,
  packRows: packRows,
  stopMessage: stopMessage,
  loadingMessage: loadingMessage,
  resultMessage: resultMessage,
  statusMessage: statusMessage,
  stopMessages: stopMessages,
};
