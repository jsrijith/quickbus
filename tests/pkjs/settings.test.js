// The settings from the phone's settings page: the LTA key and up to 4 slots,
// each a stop with a name and the buses chosen there. Checked on the way in,
// saved on the phone, and checked again on the way out.

const test = require('node:test');
const assert = require('node:assert');

const settings = require('../../src/pkjs/settings');

// The form as Clay returns it with getSettings(response, false).
function form(values) {
  const out = {};
  for (const [key, value] of Object.entries(values)) out[key] = { value };
  return out;
}

const KEY = 'test-key-not-real';

test('reads the key and a full slot', () => {
  const { settings: s, problems } = settings.readForm(form({
    LtaKey: KEY,
    Slot1Name: 'Home',
    Slot1Code: '83139',
    Slot1Buses: '15, 150',
  }));
  assert.deepStrictEqual(s, {
    apiKey: KEY,
    slots: [{ name: 'Home', code: '83139', services: ['15', '150'] }],
  });
  assert.deepStrictEqual(problems, []);
});

test('accepts plain values as well as Clay\'s { value } objects', () => {
  const { settings: s } = settings.readForm({ LtaKey: KEY, Slot1Code: '83139' });
  assert.strictEqual(s.slots[0].code, '83139');
});

test('trims everything, and allows spaces inside a stop code', () => {
  const { settings: s } = settings.readForm(form({
    LtaKey: `  ${KEY}  `,
    Slot1Name: '  Home  ',
    Slot1Code: ' 83 139 ',
  }));
  assert.strictEqual(s.apiKey, KEY);
  assert.strictEqual(s.slots[0].name, 'Home');
  assert.strictEqual(s.slots[0].code, '83139');
});

test('buses can be split by commas or spaces, and each appears once', () => {
  const { settings: s } = settings.readForm(form({
    LtaKey: KEY,
    Slot1Code: '83139',
    Slot1Buses: '10,20  30 ,, 960e 960E 10',
  }));
  assert.deepStrictEqual(s.slots[0].services, ['10', '20', '30', '960e']);
});

test('no buses chosen means every bus at the stop', () => {
  const { settings: s } = settings.readForm(form({ LtaKey: KEY, Slot1Code: '83139', Slot1Buses: '  ' }));
  assert.deepStrictEqual(s.slots[0].services, []);
});

test('a slot with no name is called by its number', () => {
  const { settings: s } = settings.readForm(form({ LtaKey: KEY, Slot2Code: '83139' }));
  assert.strictEqual(s.slots[0].name, 'Slot 2');
});

test('empty slots are skipped, and the rest keep their order', () => {
  const { settings: s, problems } = settings.readForm(form({
    LtaKey: KEY,
    Slot1Code: '',
    Slot2Name: 'Office', Slot2Code: '22222',
    Slot3Code: '',
    Slot4Name: 'Gym', Slot4Code: '44444',
  }));
  assert.deepStrictEqual(s.slots.map((x) => x.name), ['Office', 'Gym']);
  assert.deepStrictEqual(problems, []);
});

test('a bad stop code skips the slot and says why', () => {
  const { settings: s, problems } = settings.readForm(form({
    LtaKey: KEY,
    Slot1Name: 'Home', Slot1Code: '8313',
    Slot2Name: 'Office', Slot2Code: '22222',
  }));
  assert.deepStrictEqual(s.slots.map((x) => x.name), ['Office']);
  assert.deepStrictEqual(problems, ['Slot 1: the stop code must be 5 digits']);
});

test('a slot with a name or buses but no stop code says it\'s missing', () => {
  const { settings: s, problems } = settings.readForm(form({
    LtaKey: KEY,
    Slot3Name: 'Gym', Slot3Buses: '10',
  }));
  assert.deepStrictEqual(s.slots, []);
  assert.deepStrictEqual(problems, ['Slot 3: no stop code']);
});

test('a bus number longer than 5 characters is left out and reported', () => {
  const { settings: s, problems } = settings.readForm(form({
    LtaKey: KEY, Slot1Code: '83139', Slot1Buses: '10, ABCDEFG',
  }));
  assert.deepStrictEqual(s.slots[0].services, ['10']);
  assert.deepStrictEqual(problems, ['Slot 1: "ABCDEFG" is too long for a bus number']);
});

test('at most 16 buses per slot', () => {
  const buses = Array.from({ length: 20 }, (_, i) => String(i + 1)).join(',');
  const { settings: s, problems } = settings.readForm(form({ LtaKey: KEY, Slot1Code: '83139', Slot1Buses: buses }));
  assert.strictEqual(s.slots[0].services.length, 16);
  assert.deepStrictEqual(problems, ['Slot 1: only the first 16 buses are kept']);
});

test('a missing key is reported, but the slots are kept', () => {
  const { settings: s, problems } = settings.readForm(form({ Slot1Code: '83139' }));
  assert.strictEqual(s.apiKey, '');
  assert.strictEqual(s.slots.length, 1);
  assert.deepStrictEqual(problems, ['No LTA key']);
});

test('an empty form gives empty settings', () => {
  assert.deepStrictEqual(settings.readForm({}).settings, { apiKey: '', slots: [] });
  assert.deepStrictEqual(settings.readForm(null).settings, { apiKey: '', slots: [] });
});

// A fake localStorage.
function fakeStorage(initial = {}) {
  const data = { ...initial };
  return {
    data,
    getItem: (k) => (k in data ? data[k] : null),
    setItem: (k, v) => { data[k] = String(v); },
  };
}

test('saves and loads the settings', () => {
  const storage = fakeStorage();
  const s = { apiKey: KEY, slots: [{ name: 'Home', code: '83139', services: ['15'] }] };
  settings.save(storage, s);
  assert.deepStrictEqual(settings.load(storage), s);
});

test('nothing saved yet gives empty settings', () => {
  assert.deepStrictEqual(settings.load(fakeStorage()), { apiKey: '', slots: [] });
});

test('saved settings that are damaged or from another version give empty settings', () => {
  const key = settings.STORAGE_KEY;
  assert.deepStrictEqual(settings.load(fakeStorage({ [key]: '{not json' })), { apiKey: '', slots: [] });
  assert.deepStrictEqual(
    settings.load(fakeStorage({ [key]: JSON.stringify({ version: 99, apiKey: KEY, slots: [] }) })),
    { apiKey: '', slots: [] }
  );
});

test('a bad slot in saved settings is dropped, and the good ones kept', () => {
  const key = settings.STORAGE_KEY;
  const stored = {
    version: 1,
    apiKey: KEY,
    slots: [
      { name: 'Bad', code: '12', services: [] },
      { name: 'Good', code: '83139', services: ['15'] },
      { name: 'Odd', code: '22222', services: 'not a list' },
      null,
      { name: 'Too', code: '33333', services: [] },
      { name: 'Many', code: '44444', services: [] },
      { name: 'Slots', code: '55555', services: [] },
    ],
  };
  const loaded = settings.load(fakeStorage({ [key]: JSON.stringify(stored) }));
  assert.deepStrictEqual(loaded.slots.map((x) => x.name), ['Good', 'Too', 'Many', 'Slots']);
  assert.strictEqual(loaded.apiKey, KEY);
});

test('until there are times, each slot shows its chosen buses with no buses yet', () => {
  const s = {
    apiKey: KEY,
    slots: [
      { name: 'Home', code: '11111', services: ['10', '20'] },
      { name: 'Office', code: '22222', services: [] },
    ],
  };
  assert.deepStrictEqual(settings.stopsWithoutTimes(s), [
    {
      code: '11111',
      name: 'Home',
      rows: [
        { service: '10', next: [0, 0, 0], load: [0, 0, 0], type: [0, 0, 0] },
        { service: '20', next: [0, 0, 0], load: [0, 0, 0], type: [0, 0, 0] },
      ],
    },
    { code: '22222', name: 'Office', rows: [] },
  ]);
});
