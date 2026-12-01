// Turns an LTA Bus Arrival response (v3) into the rows a slot shows. Pure: no
// Pebble or network calls, so it is tested in Node (tests/pkjs/parse.test.js).
//
// Format from LTA's API User Guide, section 2.1: each service has NextBus,
// NextBus2 and NextBus3, each with EstimatedArrival (ISO 8601, +08:00), Load
// and Type. A slot with no bus has blank strings. A service that isn't running
// is left out of the response altogether.

// The numbers the watch uses (src/c/model/arrivals.h).
var LOAD = { SEATS: 1, STANDING: 2, LIMITED: 3 };
var TYPE = { SINGLE: 1, DOUBLE: 2, BENDY: 3 };

var LOAD_CODES = { SEA: LOAD.SEATS, SDA: LOAD.STANDING, LSD: LOAD.LIMITED };
var TYPE_CODES = { SD: TYPE.SINGLE, DD: TYPE.DOUBLE, BD: TYPE.BENDY };
var BUS_SLOTS = ['NextBus', 'NextBus2', 'NextBus3'];

// "2024-08-14T16:41:48+08:00" -> seconds since the epoch (UTC). 0 if blank or
// not a time.
function toEpochSeconds(text) {
  if (!text) {
    return 0;
  }
  var ms = Date.parse(text);
  return isNaN(ms) ? 0 : Math.floor(ms / 1000);
}

function serviceKey(service) {
  return String(service).trim().toLowerCase();
}

function emptyRow(service) {
  return { service: service, next: [0, 0, 0], load: [0, 0, 0], type: [0, 0, 0] };
}

function readService(entry) {
  var row = emptyRow(String(entry.ServiceNo));
  for (var i = 0; i < BUS_SLOTS.length; i++) {
    var bus = entry[BUS_SLOTS[i]] || {};
    row.next[i] = toEpochSeconds(bus.EstimatedArrival);
    row.load[i] = LOAD_CODES[bus.Load] || 0;
    row.type[i] = TYPE_CODES[bus.Type] || 0;
  }
  return row;
}

// `chosen` is the slot's buses, such as ['10', '20']. Returns one row per
// chosen bus, in that order; a bus missing from the response still gets a row,
// with no times, so it shows as not coming rather than vanishing. With no
// buses chosen, returns every service in LTA's order.
function parseArrivals(response, chosen) {
  var entries = response && response.Services instanceof Array ? response.Services : [];
  var found = {};
  var all = [];
  for (var i = 0; i < entries.length; i++) {
    if (entries[i] && entries[i].ServiceNo) {
      var row = readService(entries[i]);
      found[serviceKey(row.service)] = row;
      all.push(row);
    }
  }

  if (!chosen || chosen.length === 0) {
    return all;
  }

  var rows = [];
  var seen = {};
  for (var c = 0; c < chosen.length; c++) {
    var key = serviceKey(chosen[c]);
    if (key === '' || seen[key]) {
      continue;
    }
    seen[key] = true;
    rows.push(found[key] || emptyRow(String(chosen[c]).trim()));
  }
  return rows;
}

module.exports = {
  LOAD: LOAD,
  TYPE: TYPE,
  parseArrivals: parseArrivals,
};
