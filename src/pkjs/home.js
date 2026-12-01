// One refresh of the home screen: every slot asked of LTA at once, and each
// sent to the watch as soon as its own answer arrives, so a slow stop doesn't
// hold up the others. Pure: LTA and sending are passed in, so it is tested in
// Node (tests/pkjs/home.test.js).

var protocol = require('./protocol');
var parseArrivals = require('./parse').parseArrivals;

// Lines for the whole screen (the watch keeps 47 characters).
var NOTES = {
  NO_KEY: 'Add your LTA key in the phone settings',
  NO_SLOTS: 'Choose your stops in the phone settings',
};

// A short line for a slot (the watch keeps 31 characters).
function describeError(error) {
  switch (error && error.kind) {
    case 'bad-key':      return 'LTA refused the key';
    case 'network':      return 'No internet on phone';
    case 'timeout':      return "LTA didn't answer";
    case 'http':         return 'LTA error ' + error.status;
    case 'bad-response': return 'LTA sent bad data';
    case 'bad-code':     return 'Bad stop code';
    default:             return 'Something went wrong';
  }
}

// The chosen buses with no times: what a slot shows while loading or after
// an error.
function rowsWithoutTimes(slot) {
  return parseArrivals({ Services: [] }, slot.services);
}

// settings: from settings.load(). getBusArrival(key, code, callback): lta.js.
// send(message): queue a message for the watch.
// options.placeholders: first send every slot with its chosen buses and no
// times (on launch), so the watch has the slots before LTA answers. The
// watch's own status line says it's loading.
// Returns cancel(): answers that arrive after it are ignored, so an older
// refresh can't overwrite a newer one.
function refresh(settings, getBusArrival, send, options) {
  options = options || {};
  var cancelled = false;
  function cancel() {
    cancelled = true;
  }

  if (!settings.apiKey) {
    send(protocol.statusMessage(NOTES.NO_KEY));
    return cancel;
  }
  var slots = settings.slots.slice(0, protocol.MAX_STOPS);
  if (slots.length === 0) {
    send(protocol.statusMessage(NOTES.NO_SLOTS));
    return cancel;
  }

  if (options.placeholders) {
    slots.forEach(function (slot, i) {
      send(protocol.loadingMessage(i, slots.length, {
        code: slot.code,
        name: slot.name,
        rows: rowsWithoutTimes(slot),
      }));
    });
  }

  slots.forEach(function (slot, i) {
    getBusArrival(settings.apiKey, slot.code, function (error, data) {
      if (cancelled) {
        return;
      }
      send(protocol.stopMessage(i, slots.length, {
        code: slot.code,
        name: slot.name,
        rows: error ? rowsWithoutTimes(slot) : parseArrivals(data, slot.services),
        note: error ? describeError(error) : '',
      }));
    });
  });
  return cancel;
}

module.exports = {
  NOTES: NOTES,
  describeError: describeError,
  refresh: refresh,
};
