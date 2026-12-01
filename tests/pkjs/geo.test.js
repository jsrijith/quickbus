// Distances on the Earth, and the stops closest to a place.

const test = require('node:test');
const assert = require('node:assert');

const geo = require('../../src/pkjs/geo');

test('the distance between two places, in metres', () => {
  assert.strictEqual(geo.distanceMeters(1.3, 103.8, 1.3, 103.8), 0);
  // One thousandth of a degree of latitude is about 111 m anywhere.
  assert.strictEqual(Math.round(geo.distanceMeters(1.3, 103.8, 1.301, 103.8)), 111);
  // Two stops on Victoria St from LTA's list, about 140 m apart.
  const d = geo.distanceMeters(1.29684825487647, 103.85253591654006, 1.29770970610083, 103.8532247463225);
  assert.ok(d > 120 && d < 160, String(d));
});

const STOPS = [
  { code: '00001', name: 'Far', lat: 1.32, lng: 103.8 },     // about 2.2 km
  { code: '00002', name: 'Near', lat: 1.3005, lng: 103.8 },  // about 56 m
  { code: '00003', name: 'Here', lat: 1.3, lng: 103.8 },     // 0 m
  { code: '00004', name: 'Mid', lat: 1.305, lng: 103.8 },    // about 556 m
];

test('the closest stops, nearest first, within the limit', () => {
  const found = geo.nearest(STOPS, 1.3, 103.8, 8, 1000);
  assert.deepStrictEqual(found.map((f) => f.stop.name), ['Here', 'Near', 'Mid']);
  assert.deepStrictEqual(found.map((f) => f.meters), [0, 56, 556]);
});

test('no more than asked for', () => {
  assert.strictEqual(geo.nearest(STOPS, 1.3, 103.8, 2, 5000).length, 2);
});

test('nothing near, or no stops at all', () => {
  assert.deepStrictEqual(geo.nearest(STOPS, 1.5, 104.5, 8, 1000), []);
  assert.deepStrictEqual(geo.nearest([], 1.3, 103.8, 8, 1000), []);
});
