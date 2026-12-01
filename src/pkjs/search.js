// Search by code: every bus at one stop, for the watch's stop screen. Pure:
// LTA and sending are passed in, so it is tested in Node
// (tests/pkjs/search.test.js).

var protocol = require('./protocol');
var lta = require('./lta');
var home = require('./home');
var describeError = home.describeError;
var parseArrivals = require('./parse').parseArrivals;

// Short lines for the stop (the watch keeps 31 characters).
var NOTES = {
  NO_KEY: 'No LTA key in phone settings',
  // LTA answers a code that doesn't exist like a stop with nothing running.
  NO_BUSES: 'No buses now. Check the code?',
};

// settings: from settings.load(). getBusArrival(key, code, callback): lta.js.
// send(message): queue a message for the watch. options, all optional:
//   index     LTA's stop list (stops.makeIndex), for the stop's name and to
//             spot unknown codes
//   isSaved   isSaved(code): whether the stop is bookmarked
// Returns cancel(): an answer that arrives after it is ignored, so an older
// search can't overwrite a newer.
function searchStop(settings, code, getBusArrival, send, options) {
  options = options || {};
  var index = options.index;
  var cancelled = false;
  function cancel() {
    cancelled = true;
  }
  var known = index ? index.find(String(code)) : null;
  function answer(rows, note) {
    if (!cancelled) {
      send(protocol.resultMessage({
        code: String(code), name: known ? known.name : '', rows: rows, note: note,
        saved: options.isSaved ? options.isSaved(String(code)) : false,
      }));
    }
  }

  var bad = lta.checkArrivalInput(settings.apiKey, code);
  if (bad) {
    answer([], bad.kind === 'no-key' ? NOTES.NO_KEY : describeError(bad));
    return cancel;
  }

  getBusArrival(settings.apiKey, code, function (error, data) {
    if (error) {
      answer([], describeError(error));
      return;
    }
    var rows = parseArrivals(data, []);
    if (home.isUnknownStop(index, String(code), data)) {
      answer(rows, home.UNKNOWN_STOP);
    } else {
      answer(rows, rows.length ? '' : NOTES.NO_BUSES);
    }
  });
  return cancel;
}

module.exports = {
  NOTES: NOTES,
  searchStop: searchStop,
};
