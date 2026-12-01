// What the phone sends the watch, as plain objects that
// Pebble.sendAppMessage() takes. Pure: no Pebble calls, so it is tested in
// Node (tests/pkjs/protocol.test.js).
//
// One message per stop. A stop's buses go in one byte array (Rows), whose
// layout is in tests/fixtures/rows_golden.hex. The watch unpacks it in
// src/c/model/rows_codec.c, and both sides are tested against that file.

var CMD = {
  STOP: 2,   // one slot's stop and its buses
  SLOTS: 3,  // only how many slots there are (used when there are none)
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

// stops: [{ code: '00001', name: 'Bus stop name 1', rows: [...] }], in slot
// order. Returns the messages to send, in order.
function stopMessages(stops) {
  var count = Math.min(stops.length, MAX_STOPS);
  if (count === 0) {
    return [{ Cmd: CMD.SLOTS, SlotCount: 0 }];
  }
  var messages = [];
  for (var s = 0; s < count; s++) {
    messages.push({
      Cmd: CMD.STOP,
      Slot: s,
      SlotCount: count,
      StopCode: stops[s].code,
      StopName: stops[s].name,
      Rows: packRows(stops[s].rows),
    });
  }
  return messages;
}

module.exports = {
  CMD: CMD,
  ROW_BYTES: ROW_BYTES,
  packRows: packRows,
  stopMessages: stopMessages,
};
