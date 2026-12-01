// Turning an LTA Bus Arrival response into the rows a slot shows: only the
// buses you chose, in your order.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');

const { parseArrivals, LOAD, TYPE } = require('../../src/pkjs/parse');

const FIXTURES = path.join(__dirname, '..', 'fixtures', 'lta');
const fixture = (name) => JSON.parse(fs.readFileSync(path.join(FIXTURES, name + '.json'), 'utf8'));

const NO_BUSES = { next: [0, 0, 0], load: [0, 0, 0], type: [0, 0, 0] };

test('reads every bus of every service, in LTA order, when none are chosen', () => {
  const rows = parseArrivals(fixture('busy_stop'), []);
  assert.deepStrictEqual(rows.map((r) => r.service), ['15', '150', '960e']);
  assert.deepStrictEqual(rows[0], {
    service: '15',
    next: [1723624908, 1723625362, 1723626371],  // the +08:00 times as UTC seconds
    load: [LOAD.SEATS, LOAD.STANDING, LOAD.LIMITED],
    type: [TYPE.SINGLE, TYPE.DOUBLE, TYPE.BENDY],
  });
});

test('keeps only the chosen buses, in the order chosen', () => {
  const rows = parseArrivals(fixture('busy_stop'), ['960e', '15']);
  assert.deepStrictEqual(rows.map((r) => r.service), ['960e', '15']);
});

test('a blank bus slot has no time, load or type', () => {
  const [svc150] = parseArrivals(fixture('busy_stop'), ['150']);
  assert.deepStrictEqual(svc150.next, [1723625722, 1723626922, 0]);
  assert.deepStrictEqual(svc150.load, [LOAD.SEATS, LOAD.SEATS, 0]);
  assert.deepStrictEqual(svc150.type, [TYPE.SINGLE, TYPE.SINGLE, 0]);
});

test('the last bus at night: only the first slot is filled', () => {
  const [svc15] = parseArrivals(fixture('night_stop'), ['15']);
  assert.deepStrictEqual(svc15.next, [1723651090, 0, 0]);
});

test('a chosen bus missing from the response still gets a row, with no buses', () => {
  // LTA leaves out a service that isn't running, so it would otherwise vanish.
  const rows = parseArrivals(fixture('night_stop'), ['15', '16']);
  assert.deepStrictEqual(rows[1], { service: '16', ...NO_BUSES });
});

test('no services at all: every chosen bus has a row with no buses', () => {
  const rows = parseArrivals(fixture('no_services'), ['10', '20']);
  assert.deepStrictEqual(rows, [
    { service: '10', ...NO_BUSES },
    { service: '20', ...NO_BUSES },
  ]);
  assert.deepStrictEqual(parseArrivals(fixture('no_services'), []), []);
});

test('matches services ignoring case and spaces, showing LTA\'s spelling', () => {
  const rows = parseArrivals(fixture('busy_stop'), [' 960E ']);
  assert.strictEqual(rows[0].service, '960e');
  assert.strictEqual(rows[0].next[0], 1723625040);
});

test('a service chosen twice appears once', () => {
  const rows = parseArrivals(fixture('busy_stop'), ['15', '15']);
  assert.strictEqual(rows.length, 1);
});

test('unknown load and type codes, and bad times, become 0', () => {
  const response = {
    Services: [{
      ServiceNo: '10',
      NextBus: { EstimatedArrival: 'not a time', Load: 'XYZ', Type: '??' },
      NextBus2: { EstimatedArrival: '2024-08-14T16:41:48+08:00', Load: 'SEA', Type: 'SD' },
    }],
  };
  const [row] = parseArrivals(response, []);
  assert.deepStrictEqual(row.next, [0, 1723624908, 0]);  // NextBus3 missing entirely
  assert.deepStrictEqual(row.load, [0, LOAD.SEATS, 0]);
  assert.deepStrictEqual(row.type, [0, TYPE.SINGLE, 0]);
});

test('a response without a Services list is treated as no services', () => {
  assert.deepStrictEqual(parseArrivals({}, ['10']), [{ service: '10', ...NO_BUSES }]);
  assert.deepStrictEqual(parseArrivals(null, ['10']), [{ service: '10', ...NO_BUSES }]);
});

test('load and type numbers match the watch (src/c/model/arrivals.h)', () => {
  assert.deepStrictEqual(LOAD, { SEATS: 1, STANDING: 2, LIMITED: 3 });
  assert.deepStrictEqual(TYPE, { SINGLE: 1, DOUBLE: 2, BENDY: 3 });
});

// Real responses recorded with scripts/lta_arrivals.js --save. Whatever is in
// there, it must parse into well-formed rows.
const recordedDir = path.join(FIXTURES, 'recorded');
const recorded = fs.existsSync(recordedDir)
  ? fs.readdirSync(recordedDir).filter((f) => f.endsWith('.json'))
  : [];
for (const file of recorded) {
  test(`recorded response ${file} parses into well-formed rows`, () => {
    const response = JSON.parse(fs.readFileSync(path.join(recordedDir, file), 'utf8'));
    const rows = parseArrivals(response, []);
    assert.strictEqual(rows.length, (response.Services || []).length);
    for (const row of rows) {
      assert.strictEqual(typeof row.service, 'string');
      assert.ok(row.service.length > 0 && row.service.length <= 5, row.service);
      assert.strictEqual(row.next.length, 3);
      for (const t of row.next) {
        assert.ok(t === 0 || (Number.isInteger(t) && t > 1.7e9), `time ${t}`);
      }
      for (const l of row.load) assert.ok(l >= 0 && l <= 3);
      for (const t of row.type) assert.ok(t >= 0 && t <= 3);
    }
  });
}
