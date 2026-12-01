// Turning stops into the messages the phone sends to the watch.
// tests/fixtures/rows_golden.hex is shared with tests/c/test_rows_codec.c,
// so the phone's packing and the watch's unpacking must agree.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');

const protocol = require('../../src/pkjs/protocol');

function readHexFixture(name) {
  const text = fs.readFileSync(path.join(__dirname, '..', 'fixtures', name), 'utf8');
  const hex = text
    .split('\n')
    .filter((line) => !line.startsWith('#'))
    .join('')
    .replace(/[^0-9a-f]/g, '');
  const bytes = [];
  for (let i = 0; i < hex.length; i += 2) {
    bytes.push(parseInt(hex.slice(i, i + 2), 16));
  }
  return bytes;
}

const GOLDEN_ROWS = [
  { service: '10', next: [1764590430, 1764590880, 0], load: [1, 2, 0], type: [1, 2, 0] },
  { service: '960e', next: [0, 0, 0], load: [0, 0, 0], type: [0, 0, 0] },
];

test('packs rows into the golden bytes the watch expects', () => {
  assert.deepStrictEqual(protocol.packRows(GOLDEN_ROWS), readHexFixture('rows_golden.hex'));
});

test('packs no rows as a single zero', () => {
  assert.deepStrictEqual(protocol.packRows([]), [0]);
});

test('each row takes 23 bytes', () => {
  assert.strictEqual(protocol.ROW_BYTES, 23);
  assert.strictEqual(protocol.packRows([GOLDEN_ROWS[0]]).length, 1 + 23);
});

test('cuts a long service to 5 characters', () => {
  const bytes = protocol.packRows([{ service: 'ABCDEFG', next: [], load: [], type: [] }]);
  assert.deepStrictEqual(bytes.slice(1, 6), [65, 66, 67, 68, 69]);
});

test('fills missing buses with zeros', () => {
  const bytes = protocol.packRows([{ service: '10', next: [1764590430] }]);
  assert.strictEqual(bytes.length, 1 + 23);
  assert.deepStrictEqual(bytes.slice(12), new Array(12).fill(0));
});

test('sends unknown load and type values as 0', () => {
  const bytes = protocol.packRows([{ service: '10', next: [1, 0, 0], load: [9, -1, 0], type: [7, 0, 0] }]);
  assert.strictEqual(bytes[1 + 5 + 4], 0);  // first bus's load
  assert.strictEqual(bytes[1 + 5 + 5], 0);  // first bus's type
  assert.strictEqual(bytes[1 + 5 + 6 + 4], 0);  // second bus's load
});

test('keeps at most 16 rows', () => {
  const rows = Array.from({ length: 20 }, (_, i) => ({ service: String(i), next: [] }));
  const bytes = protocol.packRows(rows);
  assert.strictEqual(bytes[0], 16);
  assert.strictEqual(bytes.length, 1 + 16 * 23);
});

test('makes one message per stop, each saying how many slots there are', () => {
  const stops = [
    { code: '00001', name: 'Bus stop name 1', rows: GOLDEN_ROWS },
    { code: '00002', name: 'Bus stop name 2', rows: [] },
  ];
  const messages = protocol.stopMessages(stops);
  assert.strictEqual(messages.length, 2);
  assert.deepStrictEqual(messages[0], {
    Cmd: protocol.CMD.STOP,
    Slot: 0,
    SlotCount: 2,
    StopCode: '00001',
    StopName: 'Bus stop name 1',
    Rows: readHexFixture('rows_golden.hex'),
    Note: '',
  });
  assert.strictEqual(messages[1].Slot, 1);
  assert.strictEqual(messages[1].StopName, 'Bus stop name 2');
  assert.deepStrictEqual(messages[1].Rows, [0]);
});

test('with no stops, tells the watch there are none', () => {
  assert.deepStrictEqual(protocol.stopMessages([]), [{ Cmd: protocol.CMD.SLOTS, SlotCount: 0, Note: '' }]);
});

test('keeps at most 4 stops', () => {
  const stops = Array.from({ length: 6 }, (_, i) => ({ code: '0000' + i, name: 'S', rows: [] }));
  const messages = protocol.stopMessages(stops);
  assert.strictEqual(messages.length, 4);
  assert.ok(messages.every((m) => m.SlotCount === 4));
});

test('a stop message carries the stop\'s note, empty when there is none', () => {
  const stop = { code: '00001', name: 'Home', rows: [], note: 'Loading...' };
  assert.deepStrictEqual(protocol.stopMessage(0, 2, stop), {
    Cmd: protocol.CMD.STOP,
    Slot: 0,
    SlotCount: 2,
    StopCode: '00001',
    StopName: 'Home',
    Rows: [0],
    Note: 'Loading...',
  });
  assert.strictEqual(protocol.stopMessage(1, 2, { code: '00002', name: 'X', rows: [] }).Note, '');
});

test('a loading message is a stop message the watch treats as a placeholder', () => {
  const stop = { code: '00001', name: 'Home', rows: [], note: 'Loading...' };
  const message = protocol.loadingMessage(0, 2, stop);
  assert.strictEqual(message.Cmd, protocol.CMD.LOADING);
  assert.deepStrictEqual({ ...message, Cmd: protocol.CMD.STOP }, protocol.stopMessage(0, 2, stop));
});

test('a status message clears the slots and says why', () => {
  assert.deepStrictEqual(protocol.statusMessage('No LTA key'), {
    Cmd: protocol.CMD.SLOTS,
    SlotCount: 0,
    Note: 'No LTA key',
  });
});

test('a search result is one stop for the stop screen, not a home slot', () => {
  const stop = { code: '83139', name: '', rows: [], note: 'No buses now. Check the code?' };
  assert.deepStrictEqual(protocol.resultMessage(stop), {
    Cmd: protocol.CMD.RESULT,
    StopCode: '83139',
    StopName: '',
    Rows: [0],
    Note: 'No buses now. Check the code?',
    Saved: 0,
  });
  assert.strictEqual(protocol.resultMessage({ ...stop, saved: true }).Saved, 1);
  assert.strictEqual(protocol.CMD.SEARCH, 5);
  assert.strictEqual(protocol.CMD.RESULT, 6);
});
