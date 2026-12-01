// Search by code: every bus at one stop, for the watch's stop screen.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');

const search = require('../../src/pkjs/search');
const { CMD } = require('../../src/pkjs/protocol');

const KEY = 'test-key-not-real';
const fixture = (name) => JSON.parse(
  fs.readFileSync(path.join(__dirname, '..', 'fixtures', 'lta', name + '.json'), 'utf8')
);

function run(apiKey, code) {
  const requests = [];
  const sent = [];
  const cancel = search.searchStop(
    { apiKey, slots: [] },
    code,
    (key, stopCode, callback) => requests.push({ key, stopCode, callback }),
    (m) => sent.push(m)
  );
  return { requests, sent, cancel };
}

test('asks LTA for the code and sends every bus at the stop', () => {
  const { requests, sent } = run(KEY, '83139');
  assert.deepStrictEqual(requests.map((r) => [r.key, r.stopCode]), [[KEY, '83139']]);
  requests[0].callback(null, fixture('busy_stop'));
  assert.strictEqual(sent.length, 1);
  assert.strictEqual(sent[0].Cmd, CMD.RESULT);
  assert.strictEqual(sent[0].StopCode, '83139');
  assert.strictEqual(sent[0].Rows[0], 3);  // all three services
  assert.strictEqual(sent[0].Note, '');
});

test('no buses listed: says so, and that the code may be wrong', () => {
  const { requests, sent } = run(KEY, '99999');
  requests[0].callback(null, fixture('no_services'));
  assert.deepStrictEqual(sent[0].Rows, [0]);
  assert.strictEqual(sent[0].Note, search.NOTES.NO_BUSES);
});

test('an LTA error shows as the stop\'s note', () => {
  const { requests, sent } = run(KEY, '83139');
  requests[0].callback({ kind: 'timeout' }, null);
  assert.strictEqual(sent[0].Note, "LTA didn't answer");
  assert.deepStrictEqual(sent[0].Rows, [0]);
});

test('no key: answers at once without asking LTA', () => {
  const { requests, sent } = run('', '83139');
  assert.strictEqual(requests.length, 0);
  assert.strictEqual(sent[0].Cmd, CMD.RESULT);
  assert.strictEqual(sent[0].StopCode, '83139');
  assert.strictEqual(sent[0].Note, search.NOTES.NO_KEY);
});

test('a code that isn\'t 5 digits is answered at once', () => {
  const { requests, sent } = run(KEY, '12');
  assert.strictEqual(requests.length, 0);
  assert.strictEqual(sent[0].Note, 'Bad stop code');
});

test('cancelling ignores a late answer', () => {
  const { requests, sent, cancel } = run(KEY, '83139');
  cancel();
  requests[0].callback(null, fixture('busy_stop'));
  assert.strictEqual(sent.length, 0);
});

test('every note fits the watch (31 characters)', () => {
  for (const note of Object.values(search.NOTES)) assert.ok(note.length <= 31, note);
});
