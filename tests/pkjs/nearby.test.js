// Nearby: the stops around the phone, sent to the watch as one message.
// tests/fixtures/nearby_golden.hex is shared with tests/c/test_stop_list.c.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');

const nearby = require('../../src/pkjs/nearby');
const { CMD } = require('../../src/pkjs/protocol');

function readHexFixture(name) {
  const text = fs.readFileSync(path.join(__dirname, '..', 'fixtures', name), 'utf8');
  const hex = text.split('\n').filter((l) => !l.startsWith('#')).join('').replace(/[^0-9a-f]/g, '');
  const bytes = [];
  for (let i = 0; i < hex.length; i += 2) bytes.push(parseInt(hex.slice(i, i + 2), 16));
  return bytes;
}

test('packs stops into the golden bytes the watch expects', () => {
  const found = [
    { stop: { code: '83139', name: 'Opp Blk 1' }, meters: 80 },
    { stop: { code: '01012', name: 'Hotel Grand Pacific' }, meters: 1234 },
  ];
  assert.deepStrictEqual(nearby.packStops(found), readHexFixture('nearby_golden.hex'));
});

test('long names are cut to 31 characters, and distances kept in range', () => {
  const bytes = nearby.packStops([
    { stop: { code: '12345', name: 'Opp Mandai Crematorium & Columbarium' }, meters: 99999.6 },
  ]);
  assert.strictEqual(bytes[1 + 5 + 2], 31);
  assert.deepStrictEqual(bytes.slice(6, 8), [0xfe, 0xff]);  // 65534: the most, below "unknown"
  assert.strictEqual(bytes.length, 1 + 5 + 2 + 1 + 31);
});

test('no more than 10 stops', () => {
  const found = Array.from({ length: 12 }, (_, i) => ({ stop: { code: '1000' + (i % 10), name: 'S' }, meters: i }));
  assert.strictEqual(nearby.packStops(found)[0], 10);
});

test('a list message carries the stops and a note', () => {
  assert.deepStrictEqual(nearby.listMessage([], 'Finding your location...'), {
    Cmd: CMD.NEARBY_LIST, Stops: [0], Note: 'Finding your location...',
  });
});

// One Nearby request, with location and the stop list faked.
const STOPS = [
  { code: '00002', name: 'Near', lat: 1.3005, lng: 103.8 },
  { code: '00003', name: 'Here', lat: 1.3, lng: 103.8 },
  { code: '00009', name: 'Far', lat: 1.4, lng: 103.8 },
];

function run({ stopsReady = true, position, positionError, download } = {}) {
  const sent = [];
  nearby.findNearby({
    stopsReady: () => stopsReady,
    getStops: () => STOPS,
    downloadStops: download || ((done) => done(null)),
    getPosition: (ok, fail) => (positionError ? fail(positionError) : ok(position)),
    send: (m) => sent.push(m),
  });
  return sent;
}

test('finds the closest stops to the phone, after saying it is looking', () => {
  const sent = run({ position: { coords: { latitude: 1.3, longitude: 103.8 } } });
  assert.strictEqual(sent[0].Note, nearby.NOTES.LOCATING);
  const last = sent[sent.length - 1];
  assert.strictEqual(last.Note, '');
  assert.strictEqual(last.Stops[0], 2);  // Here and Near; Far is 11 km away
});

test('no stops close by says so', () => {
  const sent = run({ position: { coords: { latitude: 1.5, longitude: 104.5 } } });
  assert.strictEqual(sent[sent.length - 1].Note, nearby.NOTES.NONE_CLOSE);
  assert.deepStrictEqual(sent[sent.length - 1].Stops, [0]);
});

test('location refused or not found says which', () => {
  let sent = run({ positionError: { code: 1 } });
  assert.strictEqual(sent[sent.length - 1].Note, nearby.NOTES.LOCATION_OFF);
  sent = run({ positionError: { code: 3 } });
  assert.strictEqual(sent[sent.length - 1].Note, nearby.NOTES.NO_LOCATION);
});

test('without the stop list, downloads it first, then finds stops', () => {
  let downloaded = false;
  const sent = run({
    stopsReady: false,
    position: { coords: { latitude: 1.3, longitude: 103.8 } },
    download: (done) => { downloaded = true; done(null); },
  });
  assert.ok(downloaded);
  assert.strictEqual(sent[0].Note, nearby.NOTES.DOWNLOADING);
  assert.strictEqual(sent[sent.length - 1].Stops[0], 2);
});

test('a failed download says so', () => {
  const sent = run({ stopsReady: false, download: (done) => done({ kind: 'no-key' }) });
  assert.strictEqual(sent[sent.length - 1].Note, nearby.NOTES.NO_LIST);
});

test('every note fits the watch (47 characters)', () => {
  for (const note of Object.values(nearby.NOTES)) assert.ok(note.length <= 47, note);
});

test('a stop without a distance is sent as unknown (65535)', () => {
  const bytes = nearby.packStops([{ stop: { code: '83139', name: 'A' } }]);
  assert.deepStrictEqual(bytes.slice(6, 8), [0xff, 0xff]);
});
