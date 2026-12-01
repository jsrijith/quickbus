// LTA's list of every bus stop: downloaded in pages, kept compactly on the
// phone, and used for names, unknown codes and (next) Nearby.

const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');

const stops = require('../../src/pkjs/stops');

const KEY = 'test-key-not-real';
const PAGE = JSON.parse(fs.readFileSync(
  path.join(__dirname, '..', 'fixtures', 'lta', 'bus_stops_page.json'), 'utf8'));

test('reads a page into code, name and location', () => {
  assert.deepStrictEqual(stops.parsePage(PAGE)[0], {
    code: '01012', name: 'Hotel Grand Pacific', lat: 1.29684825487647, lng: 103.85253591654006,
  });
  assert.strictEqual(stops.parsePage(PAGE).length, 3);
});

test('skips records without a 5-digit code or a location, and a page without a list', () => {
  const page = { value: [
    { BusStopCode: '123', Description: 'Short', Latitude: 1.3, Longitude: 103.8 },
    { BusStopCode: '12345', Description: 'No place' },
    { BusStopCode: '12346', Description: '', Latitude: 1.3, Longitude: 103.8 },
  ] };
  assert.deepStrictEqual(stops.parsePage(page), [{ code: '12346', name: '', lat: 1.3, lng: 103.8 }]);
  assert.deepStrictEqual(stops.parsePage({}), []);
  assert.deepStrictEqual(stops.parsePage(null), []);
});

test('page URLs step through the list 500 at a time', () => {
  assert.strictEqual(stops.pageUrl(0), 'https://datamall2.mytransport.sg/ltaodataservice/BusStops?$skip=0');
  assert.strictEqual(stops.pageUrl(2), 'https://datamall2.mytransport.sg/ltaodataservice/BusStops?$skip=1000');
});

function fakePages(pageSizes) {
  const asked = [];
  const getJson = (apiKey, url, callback) => {
    asked.push(url);
    const n = Number(url.split('$skip=')[1]) / 500;
    const size = pageSizes[n];
    if (size instanceof Error) return callback({ kind: 'network' }, null);
    const value = Array.from({ length: size || 0 }, (_, i) => ({
      BusStopCode: String(10000 + n * 500 + i), Description: 'S', Latitude: 1.3, Longitude: 103.8,
    }));
    callback(null, { value });
  };
  return { asked, getJson };
}

test('downloads pages until one comes back short', () => {
  const { asked, getJson } = fakePages([500, 500, 120]);
  let result = null;
  stops.download(KEY, getJson, (error, list) => { result = { error, list }; });
  assert.strictEqual(asked.length, 3);
  assert.strictEqual(result.error, null);
  assert.strictEqual(result.list.length, 1120);
});

test('a page that fails stops the download with the error', () => {
  const { getJson } = fakePages([500, new Error()]);
  let result = null;
  stops.download(KEY, getJson, (error, list) => { result = { error, list }; });
  assert.deepStrictEqual(result.error, { kind: 'network' });
  assert.strictEqual(result.list, null);
});

test('never asks for more than 40 pages', () => {
  const { asked, getJson } = fakePages(new Array(100).fill(500));
  stops.download(KEY, getJson, () => {});
  assert.strictEqual(asked.length, 40);
});

test('packs the list compactly and back, to 5 decimal places', () => {
  const list = stops.parsePage(PAGE);
  const packed = stops.pack(list);
  assert.strictEqual(typeof packed, 'string');
  assert.deepStrictEqual(stops.unpack(packed), [
    { code: '01012', name: 'Hotel Grand Pacific', lat: 1.29685, lng: 103.85254 },
    { code: '01013', name: "St. Joseph's Ch", lat: 1.29771, lng: 103.85322 },
    { code: '01019', name: 'Bras Basah Cplx', lat: 1.29699, lng: 103.85302 },
  ]);
});

test('a tab or newline in a name can\'t break the packing', () => {
  const list = [{ code: '12345', name: 'A\tB\nC', lat: 1, lng: 2 }];
  assert.strictEqual(stops.unpack(stops.pack(list))[0].name, 'A B C');
});

test('unpacking skips damaged lines', () => {
  assert.deepStrictEqual(stops.unpack('12345\tGood\t1.3\t103.8\nbroken line\n\n'), [
    { code: '12345', name: 'Good', lat: 1.3, lng: 103.8 },
  ]);
});

test('looks a stop up by its code', () => {
  const index = stops.makeIndex(stops.parsePage(PAGE));
  assert.strictEqual(index.count, 3);
  assert.strictEqual(index.find('01013').name, "St. Joseph's Ch");
  assert.strictEqual(index.find('99999'), null);
});

// A fake localStorage, which can be made to refuse big values.
function fakeStorage(limit = Infinity) {
  const data = {};
  return {
    data,
    getItem: (k) => (k in data ? data[k] : null),
    setItem: (k, v) => {
      if (String(v).length > limit) throw new Error('QuotaExceededError');
      data[k] = String(v);
    },
    removeItem: (k) => { delete data[k]; },
  };
}

const DAY = 24 * 3600 * 1000;

test('saves the list and loads it back while it is less than a week old', () => {
  const storage = fakeStorage();
  const list = stops.parsePage(PAGE);
  assert.strictEqual(stops.save(storage, list, 1000), true);
  const loaded = stops.load(storage, 1000 + 6 * DAY);
  assert.strictEqual(loaded.stops.length, 3);
  assert.strictEqual(loaded.stale, false);
  assert.strictEqual(stops.load(storage, 1000 + 8 * DAY).stale, true);
});

test('nothing saved, or damaged: no list', () => {
  assert.deepStrictEqual(stops.load(fakeStorage(), 0), { stops: [], stale: true });
  const storage = fakeStorage();
  storage.setItem(stops.STORAGE_KEY, '{oops');
  assert.deepStrictEqual(stops.load(storage, 0), { stops: [], stale: true });
});

test('a list too big for the phone\'s storage isn\'t saved, and says so', () => {
  const storage = fakeStorage(100);
  assert.strictEqual(stops.save(storage, stops.parsePage(PAGE), 1000), false);
  assert.deepStrictEqual(stops.load(storage, 1000), { stops: [], stale: true });
});
