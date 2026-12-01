// Nearby: the stops around the phone, sent to the watch as one list. Pure:
// location, the stop list and sending are passed in, so it is tested in Node
// (tests/pkjs/nearby.test.js).

var protocol = require('./protocol');
var geo = require('./geo');

var MAX_STOPS = 8;        // the watch takes up to 10
var MAX_METERS = 1000;
var MAX_NAME = 31;
var UNKNOWN_DISTANCE = 65535;

// Lines for the list while it's empty (the watch keeps 47 characters).
var NOTES = {
  DOWNLOADING: 'Getting the stop list...',
  LOCATING: 'Finding your location...',
  NONE_CLOSE: 'No stops within 1 km',
  LOCATION_OFF: 'Location is off for Pebble',
  NO_LOCATION: "Couldn't find your location",
  NO_LIST: "Couldn't get the stop list",
};

// [{ stop: { code, name }, meters }] -> bytes, as in
// tests/fixtures/nearby_golden.hex.
function packStops(found) {
  var count = Math.min(found.length, 10);
  var bytes = [count];
  for (var i = 0; i < count; i++) {
    var code = String(found[i].stop.code);
    for (var c = 0; c < 5; c++) {
      bytes.push(c < code.length ? code.charCodeAt(c) & 0xff : 0);
    }
    var meters = found[i].meters === undefined || found[i].meters === null
      ? UNKNOWN_DISTANCE
      : Math.max(0, Math.min(UNKNOWN_DISTANCE - 1, Math.round(found[i].meters)));
    bytes.push(meters & 0xff, (meters >> 8) & 0xff);
    var name = String(found[i].stop.name).slice(0, MAX_NAME);
    bytes.push(name.length);
    for (var n = 0; n < name.length; n++) {
      bytes.push(name.charCodeAt(n) & 0xff);
    }
  }
  return bytes;
}

function listMessage(found, note) {
  return { Cmd: protocol.CMD.NEARBY_LIST, Stops: packStops(found), Note: note || '' };
}

// One Nearby request. env:
//   stopsReady()            whether the stop list is loaded
//   getStops()              the stop list: [{ code, name, lat, lng }]
//   downloadStops(done)     fetches the stop list; done(error)
//   getPosition(ok, fail)   navigator.geolocation.getCurrentPosition
//   send(message)           queue a message for the watch
function findNearby(env) {
  function locate() {
    env.send(listMessage([], NOTES.LOCATING));
    env.getPosition(function (position) {
      var found = geo.nearest(env.getStops(), position.coords.latitude, position.coords.longitude,
                              MAX_STOPS, MAX_METERS);
      env.send(listMessage(found, found.length ? '' : NOTES.NONE_CLOSE));
    }, function (error) {
      // PositionError: 1 = permission denied, 2 = unavailable, 3 = timeout.
      env.send(listMessage([], error && error.code === 1 ? NOTES.LOCATION_OFF : NOTES.NO_LOCATION));
    });
  }

  if (env.stopsReady()) {
    locate();
    return;
  }
  env.send(listMessage([], NOTES.DOWNLOADING));
  env.downloadStops(function (error) {
    if (error) {
      env.send(listMessage([], NOTES.NO_LIST));
    } else {
      locate();
    }
  });
}

module.exports = {
  NOTES: NOTES,
  packStops: packStops,
  listMessage: listMessage,
  findNearby: findNearby,
};
