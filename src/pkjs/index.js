// QuickBus: the phone side. This file only connects Pebble's events to the
// other modules, which are free of Pebble calls and tested in Node.

var Clay = require('pebble-clay');
var clayConfig = require('./config');
var protocol = require('./protocol');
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

// The saved slots, with no times yet: live times arrive in M5.
function sendHomeStops() {
  var current = settings.load(localStorage);
  sender.enqueue(protocol.stopMessages(settings.stopsWithoutTimes(current)));
}

// "ready" fires when the watch app opens and the phone side has started.
// Sending straight away, without waiting for the watch to ask, saves a round
// trip over Bluetooth: that's the one-click path.
Pebble.addEventListener('ready', function () {
  console.log('QuickBus phone side ready');
  sendHomeStops();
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
  sendHomeStops();
});
