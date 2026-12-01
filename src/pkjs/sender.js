// Sends messages to the watch one at a time. Pebble allows only one message in
// flight: the next may go only after the watch acknowledges (ack) or refuses
// (nack) the last. A refused message is retried after a short wait, and after
// maxAttempts it is reported to onFail and skipped.
//
// `send(message, onAck, onNack)` does the sending, normally
// Pebble.sendAppMessage. Passing it in keeps this file free of Pebble calls,
// so it is tested in Node (tests/pkjs/sender.test.js).

function createSender(send, options) {
  options = options || {};
  var maxAttempts = options.maxAttempts || 3;
  var retryDelayMs = options.retryDelayMs === undefined ? 200 : options.retryDelayMs;
  var schedule = options.schedule || setTimeout;
  var onFail = options.onFail || function () {};

  var queue = [];
  var busy = false;
  var attempts = 0;

  function sendNext() {
    if (busy || queue.length === 0) {
      return;
    }
    busy = true;
    attempts++;
    try {
      send(queue[0], acked, refused);
    } catch (e) {
      refused();
    }
  }

  function acked() {
    queue.shift();
    attempts = 0;
    busy = false;
    sendNext();
  }

  function refused() {
    busy = false;
    if (attempts >= maxAttempts) {
      var message = queue.shift();
      attempts = 0;
      onFail(message);
      sendNext();
      return;
    }
    busy = true;  // hold the queue while waiting to retry
    schedule(function () {
      busy = false;
      sendNext();
    }, retryDelayMs);
  }

  return {
    // Adds messages to the end of the queue, and starts sending if idle.
    enqueue: function (messages) {
      for (var i = 0; i < messages.length; i++) {
        queue.push(messages[i]);
      }
      sendNext();
    },
  };
}

module.exports = { createSender: createSender };
