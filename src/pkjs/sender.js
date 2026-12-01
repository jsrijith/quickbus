// Sends messages to the watch one at a time. Pebble allows only one message in
// flight: the next may go only after the watch acknowledges (ack) or refuses
// (nack) the last. A newer message for the same slot replaces one still
// waiting. A refused message is retried after a short wait, and after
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
    // Adds messages to the end of the queue, and starts sending if idle. A
    // message with a Slot replaces a waiting one for the same Slot (real
    // times replace a waiting placeholder), since only the newest matters;
    // one already on its way stays.
    enqueue: function (messages) {
      for (var i = 0; i < messages.length; i++) {
        var replaced = false;
        if (messages[i].Slot !== undefined) {
          for (var q = busy ? 1 : 0; q < queue.length; q++) {
            if (queue[q].Slot === messages[i].Slot) {
              queue[q] = messages[i];
              replaced = true;
              break;
            }
          }
        }
        if (!replaced) {
          queue.push(messages[i]);
        }
      }
      sendNext();
    },
  };
}

module.exports = { createSender: createSender };
