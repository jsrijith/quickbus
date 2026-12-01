// Sending messages to the watch one at a time. Pebble allows only one message
// in flight: the next may go only after the watch acknowledges (ack) or
// refuses (nack) the last.

const test = require('node:test');
const assert = require('node:assert');

const { createSender } = require('../../src/pkjs/sender');

// A fake for Pebble.sendAppMessage that holds each message until the test
// answers it.
function fakeWatch() {
  const pending = [];
  return {
    pending,
    send(message, onAck, onNack) {
      pending.push({ message, onAck, onNack });
    },
    ack() {
      pending.shift().onAck();
    },
    nack() {
      pending.shift().onNack();
    },
  };
}

const now = (fn) => fn();  // run retries at once in tests

test('sends one message at a time, in order', () => {
  const watch = fakeWatch();
  const sender = createSender(watch.send, { schedule: now });
  sender.enqueue([{ n: 1 }, { n: 2 }, { n: 3 }]);

  assert.strictEqual(watch.pending.length, 1);
  assert.deepStrictEqual(watch.pending[0].message, { n: 1 });
  watch.ack();
  assert.deepStrictEqual(watch.pending[0].message, { n: 2 });
  watch.ack();
  assert.deepStrictEqual(watch.pending[0].message, { n: 3 });
  watch.ack();
  assert.strictEqual(watch.pending.length, 0);
});

test('messages queued while one is in flight wait their turn', () => {
  const watch = fakeWatch();
  const sender = createSender(watch.send, { schedule: now });
  sender.enqueue([{ n: 1 }]);
  sender.enqueue([{ n: 2 }]);
  assert.strictEqual(watch.pending.length, 1);
  watch.ack();
  assert.deepStrictEqual(watch.pending[0].message, { n: 2 });
});

test('retries a refused message, then moves on', () => {
  const watch = fakeWatch();
  const failed = [];
  const sender = createSender(watch.send, {
    schedule: now,
    maxAttempts: 3,
    onFail: (message) => failed.push(message),
  });
  sender.enqueue([{ n: 1 }, { n: 2 }]);

  watch.nack();
  assert.deepStrictEqual(watch.pending[0].message, { n: 1 });  // attempt 2
  watch.nack();
  assert.deepStrictEqual(watch.pending[0].message, { n: 1 });  // attempt 3
  watch.nack();
  assert.deepStrictEqual(failed, [{ n: 1 }]);
  assert.deepStrictEqual(watch.pending[0].message, { n: 2 });  // moved on
});

test('a retry that succeeds is not reported as failed', () => {
  const watch = fakeWatch();
  const failed = [];
  const sender = createSender(watch.send, { schedule: now, onFail: (m) => failed.push(m) });
  sender.enqueue([{ n: 1 }]);
  watch.nack();
  watch.ack();
  assert.deepStrictEqual(failed, []);
  assert.strictEqual(watch.pending.length, 0);
});

test('waits before retrying', () => {
  const watch = fakeWatch();
  const waits = [];
  let later = null;
  const sender = createSender(watch.send, {
    retryDelayMs: 250,
    schedule: (fn, ms) => { waits.push(ms); later = fn; },
  });
  sender.enqueue([{ n: 1 }]);
  watch.nack();
  assert.strictEqual(watch.pending.length, 0);  // not yet
  assert.deepStrictEqual(waits, [250]);
  later();
  assert.deepStrictEqual(watch.pending[0].message, { n: 1 });
});

test('a sending error counts as a refusal', () => {
  const failed = [];
  const sender = createSender(() => { throw new Error('no watch'); }, {
    schedule: now,
    maxAttempts: 2,
    onFail: (m) => failed.push(m),
  });
  sender.enqueue([{ n: 1 }]);
  assert.deepStrictEqual(failed, [{ n: 1 }]);
});
