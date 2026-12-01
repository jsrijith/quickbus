// QuickBus: the phone side. This file only connects Pebble's events to the
// other modules, which are free of Pebble calls and tested in Node.

var protocol = require('./protocol');
var createSender = require('./sender').createSender;
var fakeStops = require('./fake_stops');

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

function sendHomeStops() {
  var nowSeconds = Math.floor(Date.now() / 1000);
  sender.enqueue(protocol.stopMessages(fakeStops.homeStops(nowSeconds)));
}

// "ready" fires when the watch app opens and the phone side has started.
// Sending straight away, without waiting for the watch to ask, saves a round
// trip over Bluetooth: that's the one-click path.
Pebble.addEventListener('ready', function () {
  console.log('QuickBus phone side ready');
  sendHomeStops();
});
