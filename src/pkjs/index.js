// QuickBus: the phone side. This file only connects Pebble's events to the
// other modules, which are free of Pebble calls and tested in Node.

var Clay = require('pebble-clay');
var clayConfig = require('./config');
var home = require('./home');
var lta = require('./lta');
var protocol = require('./protocol');
var search = require('./search');
var createSender = require('./sender').createSender;
var settings = require('./settings');

// Clay builds the settings page. autoHandleEvents is off so that Clay never
// sends the form to the watch: the LTA key must stay on the phone.
var clay = new Clay(clayConfig, null, { autoHandleEvents: false });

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
    function (message) { sender.enqueue([message]); }
  );
}

// Asks LTA for every slot and sends each to the watch as it arrives. A new
// refresh cancels the one before, so its late answers are ignored.
function refreshHome(placeholders) {
  cancelRefresh();
  cancelRefresh = home.refresh(
    settings.load(localStorage),
    lta.getBusArrival,
    function (message) { sender.enqueue([message]); },
    { placeholders: placeholders }
  );
}

// "ready" fires when the watch app opens and the phone side has started.
// Fetching straight away, without waiting for the watch to ask, saves a
// round trip over Bluetooth: that's the one-click path.
Pebble.addEventListener('ready', function () {
  console.log('QuickBus phone side ready');
  refreshHome(true);
});

// The watch asked: the home screen again (Select, or every 30 seconds; its
// times stay on screen meanwhile, so no placeholders), or a stop it searched.
Pebble.addEventListener('appmessage', function (e) {
  var payload = e.payload || {};
  if (payload.Cmd === protocol.CMD.REFRESH) {
    refreshHome(false);
  } else if (payload.Cmd === protocol.CMD.SEARCH) {
    searchStop(payload.StopCode);
  }
});

// The gear icon next to QuickBus in the Pebble app.
Pebble.addEventListener('showConfiguration', function () {
  Pebble.openURL(clay.generateUrl());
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
});
