// Distances on the Earth, and the stops closest to a place. Pure: tested in
// Node (tests/pkjs/geo.test.js).

var EARTH_RADIUS_M = 6371000;

function radians(degrees) {
  return degrees * Math.PI / 180;
}

// The great-circle (haversine) distance between two places, in metres.
function distanceMeters(lat1, lng1, lat2, lng2) {
  var dLat = radians(lat2 - lat1);
  var dLng = radians(lng2 - lng1);
  var a = Math.sin(dLat / 2) * Math.sin(dLat / 2) +
          Math.cos(radians(lat1)) * Math.cos(radians(lat2)) *
          Math.sin(dLng / 2) * Math.sin(dLng / 2);
  return 2 * EARTH_RADIUS_M * Math.asin(Math.min(1, Math.sqrt(a)));
}

// The `count` stops closest to (lat, lng) within `maxMeters`, nearest first:
// [{ stop, meters }], metres rounded.
function nearest(stops, lat, lng, count, maxMeters) {
  var found = [];
  for (var i = 0; i < stops.length; i++) {
    var meters = distanceMeters(lat, lng, stops[i].lat, stops[i].lng);
    if (meters <= maxMeters) {
      found.push({ stop: stops[i], meters: Math.round(meters) });
    }
  }
  found.sort(function (a, b) { return a.meters - b.meters; });
  return found.slice(0, count);
}

module.exports = {
  distanceMeters: distanceMeters,
  nearest: nearest,
};
