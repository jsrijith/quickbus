// LTA's list of every bus stop (about 5,000): downloaded in pages of 500,
// kept on the phone compactly, refreshed weekly. It gives stops their names,
// tells a wrong code from a stop with no buses, and finds stops nearby.
// Pure: requests and storage are passed in, so it is tested in Node
// (tests/pkjs/stops.test.js).
//
// LTA's API User Guide, section 2.4: GET .../BusStops?$skip=N, 500 records
// per call, each with BusStopCode, RoadName, Description, Latitude, Longitude.

var STOPS_URL = 'https://datamall2.mytransport.sg/ltaodataservice/BusStops';
var PAGE_SIZE = 500;
var MAX_PAGES = 40;  // far more than LTA has; a stop against looping forever
var STORAGE_KEY = 'quickbus-stops';
var VERSION = 1;
var MAX_AGE_MS = 7 * 24 * 3600 * 1000;

function pageUrl(page) {
  return STOPS_URL + '?$skip=' + page * PAGE_SIZE;
}

// One page of LTA's answer -> [{ code, name, lat, lng }]. Records without a
// 5-digit code or a location are skipped.
function parsePage(response) {
  var records = response && response.value instanceof Array ? response.value : [];
  var list = [];
  for (var i = 0; i < records.length; i++) {
    var r = records[i] || {};
    var code = String(r.BusStopCode || '');
    var lat = Number(r.Latitude);
    var lng = Number(r.Longitude);
    if (!/^\d{5}$/.test(code) || r.Latitude === undefined || r.Longitude === undefined ||
        isNaN(lat) || isNaN(lng)) {
      continue;
    }
    list.push({ code: code, name: String(r.Description || ''), lat: lat, lng: lng });
  }
  return list;
}

// Fetches every page in turn until one comes back short, then calls
// done(error, list). getJson(key, url, callback): lta.getJson.
function download(apiKey, getJson, done) {
  var all = [];
  function fetchPage(page) {
    getJson(apiKey, pageUrl(page), function (error, data) {
      if (error) {
        done(error, null);
        return;
      }
      var list = parsePage(data);
      all = all.concat(list);
      var records = data && data.value instanceof Array ? data.value.length : 0;
      if (records < PAGE_SIZE || page + 1 >= MAX_PAGES) {
        done(null, all);
      } else {
        fetchPage(page + 1);
      }
    });
  }
  fetchPage(0);
}

function clean(text) {
  return String(text).replace(/[\t\n\r]+/g, ' ');
}

// One line per stop, "code<TAB>name<TAB>lat<TAB>lng", to 5 decimal places
// (about a metre): far smaller to store than JSON.
function pack(list) {
  return list.map(function (s) {
    return [s.code, clean(s.name), s.lat.toFixed(5), s.lng.toFixed(5)].join('\t');
  }).join('\n');
}

function unpack(text) {
  var lines = String(text || '').split('\n');
  var list = [];
  for (var i = 0; i < lines.length; i++) {
    var parts = lines[i].split('\t');
    var lat = Number(parts[2]);
    var lng = Number(parts[3]);
    if (parts.length === 4 && /^\d{5}$/.test(parts[0]) && parts[2] !== '' && parts[3] !== '' &&
        !isNaN(lat) && !isNaN(lng)) {
      list.push({ code: parts[0], name: parts[1], lat: lat, lng: lng });
    }
  }
  return list;
}

// { count, find(code) -> stop or null, list }.
function makeIndex(list) {
  var byCode = {};
  for (var i = 0; i < list.length; i++) {
    byCode[list[i].code] = list[i];
  }
  return {
    count: list.length,
    list: list,
    find: function (code) {
      return Object.prototype.hasOwnProperty.call(byCode, code) ? byCode[code] : null;
    },
  };
}

// Returns false if the phone's storage refused it, such as when it's too big.
function save(storage, list, nowMs) {
  try {
    storage.setItem(STORAGE_KEY, JSON.stringify({ version: VERSION, savedAt: nowMs, data: pack(list) }));
    return true;
  } catch (e) {
    try {
      storage.removeItem(STORAGE_KEY);
    } catch (ignored) {
      // nothing more to do
    }
    return false;
  }
}

// { stops, stale }: stale when there is none, it's damaged, or a week old.
function load(storage, nowMs) {
  var stored;
  try {
    stored = JSON.parse(storage.getItem(STORAGE_KEY));
  } catch (e) {
    stored = null;
  }
  if (!stored || stored.version !== VERSION || typeof stored.data !== 'string') {
    return { stops: [], stale: true };
  }
  return { stops: unpack(stored.data), stale: !(nowMs - stored.savedAt < MAX_AGE_MS) };
}

module.exports = {
  STORAGE_KEY: STORAGE_KEY,
  pageUrl: pageUrl,
  parsePage: parsePage,
  download: download,
  pack: pack,
  unpack: unpack,
  makeIndex: makeIndex,
  save: save,
  load: load,
};
