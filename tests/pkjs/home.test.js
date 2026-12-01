// One refresh of the home screen: every slot asked of LTA at once, each sent
// to the watch as its answer arrives. LTA is faked.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');

const home = require('../../src/pkjs/home');
const { CMD } = require('../../src/pkjs/protocol');

const KEY = 'test-key-not-real';
const BUSY = JSON.parse(
  fs.readFileSync(path.join(__dirname, '..', 'fixtures', 'lta', 'busy_stop.json'), 'utf8')
);

// A fake getBusArrival that holds each request until the test answers it.
function fakeLta() {
  const requests = [];
  return {
    requests,
    get(apiKey, stopCode, callback) {
      requests.push({ apiKey, stopCode, callback });
    },
    answer(index, error, data) {
      requests[index].callback(error, data);
    },
  };
}

const SETTINGS = {
  apiKey: KEY,
  slots: [
    { name: 'Home', code: '11111', services: ['15', '150'] },
    { name: 'Office', code: '22222', services: [] },
  ],
};

function run(settings, options = {}) {
  const lta = fakeLta();
  const sent = [];
  const cancel = home.refresh(settings, lta.get, (m) => sent.push(m), options);
  return { lta, sent, cancel };
}

test('no key: tells the watch to add one, and asks LTA nothing', () => {
  const { lta, sent } = run({ apiKey: '', slots: SETTINGS.slots });
  assert.strictEqual(lta.requests.length, 0);
  assert.deepStrictEqual(sent, [{ Cmd: CMD.SLOTS, SlotCount: 0, Note: home.NOTES.NO_KEY }]);
});

test('no slots: tells the watch to choose stops', () => {
  const { lta, sent } = run({ apiKey: KEY, slots: [] });
  assert.strictEqual(lta.requests.length, 0);
  assert.deepStrictEqual(sent, [{ Cmd: CMD.SLOTS, SlotCount: 0, Note: home.NOTES.NO_SLOTS }]);
});

test('first sends every slot as loading, with its chosen buses and no note, then asks LTA for all at once', () => {
  const { lta, sent } = run(SETTINGS, { placeholders: true });
  assert.deepStrictEqual(sent.map((m) => [m.Cmd, m.Slot, m.SlotCount, m.StopName, m.Note]), [
    [CMD.LOADING, 0, 2, 'Home', ''],
    [CMD.LOADING, 1, 2, 'Office', ''],
  ]);
  assert.strictEqual(sent[0].Rows[0], 2);  // 15 and 150, no times yet
  assert.deepStrictEqual(lta.requests.map((r) => [r.apiKey, r.stopCode]), [[KEY, '11111'], [KEY, '22222']]);
});

test('without placeholders, nothing is sent until LTA answers', () => {
  const { lta, sent } = run(SETTINGS, { placeholders: false });
  assert.deepStrictEqual(sent, []);
  assert.strictEqual(lta.requests.length, 2);
});

test('each answer is sent for its own slot, in whatever order they come', () => {
  const { lta, sent } = run(SETTINGS);
  lta.answer(1, null, BUSY);
  lta.answer(0, null, BUSY);
  assert.deepStrictEqual(sent.map((m) => [m.Cmd, m.Slot, m.Note]), [[CMD.STOP, 1, ''], [CMD.STOP, 0, '']]);
  assert.strictEqual(sent[0].Rows[0], 3);  // Office: every bus at the stop
  assert.strictEqual(sent[1].Rows[0], 2);  // Home: only 15 and 150
  assert.strictEqual(sent[1].StopCode, '11111');
});

test('an error shows on its slot, which keeps its chosen buses without times', () => {
  const { lta, sent } = run(SETTINGS);
  lta.answer(0, { kind: 'network' }, null);
  assert.strictEqual(sent[0].Slot, 0);
  assert.strictEqual(sent[0].Note, 'No internet on phone');
  assert.strictEqual(sent[0].Rows[0], 2);
});

test('cancelling ignores answers that come later', () => {
  const { lta, sent, cancel } = run(SETTINGS);
  lta.answer(0, null, BUSY);
  cancel();
  lta.answer(1, null, BUSY);
  assert.strictEqual(sent.length, 1);
});

test('each error has a short message that fits the watch', () => {
  const cases = [
    [{ kind: 'bad-key', status: 401 }, 'LTA refused the key'],
    [{ kind: 'network' }, 'No internet on phone'],
    [{ kind: 'timeout' }, "LTA didn't answer"],
    [{ kind: 'http', status: 503 }, 'LTA error 503'],
    [{ kind: 'bad-response' }, 'LTA sent bad data'],
    [{ kind: 'bad-code' }, 'Bad stop code'],
    [{ kind: 'something new' }, 'Something went wrong'],
  ];
  for (const [error, text] of cases) {
    assert.strictEqual(home.describeError(error), text);
    assert.ok(text.length <= 31, text);  // the watch keeps 31 characters
  }
  for (const note of Object.values(home.NOTES)) assert.ok(note.length <= 47, note);
});

test('a slot whose code isn\'t in LTA\'s stop list, with no buses, says so', () => {
  const index = { count: 1, find: (code) => (code === '11111' ? { name: 'Known' } : null) };
  const lta = fakeLta();
  const sent = [];
  home.refresh(SETTINGS, lta.get, (m) => sent.push(m), { index });
  const empty = { Services: [] };
  lta.answer(0, null, empty);  // 11111: known, nothing running
  lta.answer(1, null, empty);  // 22222: not a stop
  assert.strictEqual(sent[0].Note, '');
  assert.strictEqual(sent[1].Note, 'Unknown stop code');
});
