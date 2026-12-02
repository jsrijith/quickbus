// QuickBus: the phone side. This file only connects Pebble's events to the
// other modules, which are free of Pebble calls and tested in Node.

var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var clayStyle = require('./config_style');
var home = require('./home');
var lta = require('./lta');
var protocol = require('./protocol');
var search = require('./search');
var createSender = require('./sender').createSender;
var settings = require('./settings');
var stops = require('./stops');
var nearby = require('./nearby');
var bookmarks = require('./bookmarks');
var emuConfig = require('./emu_config');

// Clay builds the settings page. autoHandleEvents is off so that Clay never
// sends the form to the watch: the LTA key must stay on the phone.
var clay = new Clay(clayConfig, clayStyle, { autoHandleEvents: false });

var sender = createSender(
  function (message, onAck, onNack) {
    Pebble.sendAppMessage(message, onAck, onNack);
  },
  {
    onFail: function (message) {
      console.log('Gave up sending ' + JSON.stringify({ Cmd: message.Cmd, Slot: message.Slot }));
    },
  }
);

// LTA's stop list, in memory. Loaded from the phone's storage at launch, and
// downloaded in the background when missing or a week old.
var stopIndex = stops.makeIndex([]);
var stopsWaiting = null;  // while downloading: callbacks for when it ends

function loadStops() {
  var saved = stops.load(localStorage, Date.now());
  if (saved.stops.length > 0) {
    stopIndex = stops.makeIndex(saved.stops);
  }
  return saved.stale;
}

// Downloads the stop list; done(error), if given, runs when it ends. Asking
// again while one is running waits for that one.
function downloadStops(done) {
  if (stopsWaiting) {
    if (done) stopsWaiting.push(done);
    return;
  }
  var apiKey = settings.load(localStorage).apiKey;
  if (!apiKey) {
    if (done) done({ kind: 'no-key' });
    return;
  }
  stopsWaiting = done ? [done] : [];
  var started = Date.now();
  function finish(error) {
    var waiting = stopsWaiting;
    stopsWaiting = null;
    waiting.forEach(function (callback) { callback(error); });
  }
  stops.download(apiKey, lta.getJson, function (error, list) {
    if (error) {
      console.log('Stop list download failed: ' + error.kind);
      finish(error);
      return;
    }
    stopIndex = stops.makeIndex(list);
    var stored = stops.save(localStorage, list, Date.now());
    console.log('Stop list: ' + list.length + ' stops, ' + stops.pack(list).length +
                ' characters, in ' + (Date.now() - started) + ' ms; ' +
                (stored ? 'saved on the phone' : 'too big to save, kept for this session'));
    finish(null);
  });
}

// The stops around the phone, for the watch's Nearby list.
function findNearby() {
  nearby.findNearby({
    stopsReady: function () { return stopIndex.count > 0; },
    getStops: function () { return stopIndex.list; },
    downloadStops: downloadStops,
    getPosition: function (ok, fail) {
      navigator.geolocation.getCurrentPosition(ok, fail, {
        enableHighAccuracy: true,
        timeout: 15000,
        maximumAge: 60000,  // a position from the last minute is good enough
      });
    },
    send: function (message) { sender.enqueue([message]); },
  });
}

var cancelRefresh = function () {};
var cancelSearch = function () {};

// Every bus at one stop, for the watch's stop screen. A new search cancels
// the one before.
function searchStop(code) {
  cancelSearch();
  cancelSearch = search.searchStop(
    settings.load(localStorage),
    code,
    lta.getBusArrival,
    function (message) { sender.enqueue([message]); },
    {
      index: stopIndex,
      isSaved: function (stopCode) { return bookmarks.isSaved(bookmarks.load(localStorage), stopCode); },
    }
  );
}

// Holding Select on a stop: save it, or remove it if saved.
function toggleBookmark(code, name) {
  var result = bookmarks.toggle(bookmarks.load(localStorage), code, name);
  bookmarks.save(localStorage, result.list);
  sender.enqueue([bookmarks.stateMessage(code, result)]);
}

// Asks LTA for every slot and sends each to the watch as it arrives. A new
// refresh cancels the one before, so its late answers are ignored.
function refreshHome(placeholders) {
  cancelRefresh();
  cancelRefresh = home.refresh(
    settings.load(localStorage),
    lta.getBusArrival,
    function (message) { sender.enqueue([message]); },
    { placeholders: placeholders, index: stopIndex }
  );
}

// "ready" fires when the watch app opens and the phone side has started.
// Fetching straight away, without waiting for the watch to ask, saves a
// round trip over Bluetooth: that's the one-click path.
Pebble.addEventListener('ready', function () {
  console.log('QuickBus phone side ready');
  var stale = loadStops();
  refreshHome(true);
  // After the home screen's requests, so it never waits for the stop list.
  if (stale) {
    downloadStops();
  }
});

// The watch asked: the home screen again (Select, or every 30 seconds; its
// times stay on screen meanwhile, so no placeholders), or a stop it searched.
Pebble.addEventListener('appmessage', function (e) {
  var payload = e.payload || {};
  if (payload.Cmd === protocol.CMD.REFRESH) {
    refreshHome(false);
  } else if (payload.Cmd === protocol.CMD.SEARCH) {
    searchStop(payload.StopCode);
  } else if (payload.Cmd === protocol.CMD.NEARBY) {
    findNearby();
  } else if (payload.Cmd === protocol.CMD.BOOKMARKS) {
    sender.enqueue([bookmarks.listMessage(bookmarks.load(localStorage))]);
  } else if (payload.Cmd === protocol.CMD.BOOKMARK_TOGGLE) {
    toggleBookmark(payload.StopCode, payload.StopName);
  }
});

// The gear icon next to QuickBus in the Pebble app.
Pebble.addEventListener('showConfiguration', function () {
  var url = clay.generateUrl();
  // In the emulator (pebble emu-app-config), open the page directly: see
  // emu_config.js.
  if (Pebble.platform === 'pypkjs') {
    url = emuConfig.directUrl(url);
  }
  Pebble.openURL(url);
});

// The settings page closed. No response means it was closed without saving.
Pebble.addEventListener('webviewclosed', function (e) {
  if (!e || !e.response) {
    return;
  }
  var result = settings.readForm(clay.getSettings(e.response, false));
  settings.save(localStorage, result.settings);
  // Never log the key itself.
  console.log('Settings saved: ' + result.settings.slots.length + ' slot(s), key ' +
              (result.settings.apiKey ? 'set' : 'missing'));
  result.problems.forEach(function (problem) {
    console.log('Settings: ' + problem);
  });
  refreshHome(true);
  if (stopIndex.count === 0) {
    downloadStops();  // the key may have only just been added
  }
});
