// Bookmarks: stops saved from the watch, kept on the phone.

const test = require('node:test');
const assert = require('node:assert');

const bookmarks = require('../../src/pkjs/bookmarks');
const { CMD } = require('../../src/pkjs/protocol');

function fakeStorage(initial = {}) {
  const data = { ...initial };
  return { data, getItem: (k) => (k in data ? data[k] : null), setItem: (k, v) => { data[k] = String(v); } };
}

test('starts empty', () => {
  assert.deepStrictEqual(bookmarks.load(fakeStorage()), []);
});

test('holding Select adds a stop, and again removes it', () => {
  let r = bookmarks.toggle([], '83139', 'Opp Blk 1');
  assert.deepStrictEqual(r, { list: [{ code: '83139', name: 'Opp Blk 1' }], saved: true, full: false });
  r = bookmarks.toggle(r.list, '01012', 'Hotel Grand Pacific');
  assert.deepStrictEqual(r.list.map((b) => b.code), ['83139', '01012']);  // in the order added
  r = bookmarks.toggle(r.list, '83139', 'Opp Blk 1');
  assert.deepStrictEqual(r, { list: [{ code: '01012', name: 'Hotel Grand Pacific' }], saved: false, full: false });
});

test('no more than 10; the 11th is refused and says so', () => {
  let list = [];
  for (let i = 0; i < 10; i++) list = bookmarks.toggle(list, String(10000 + i), 'S').list;
  const r = bookmarks.toggle(list, '20000', 'One too many');
  assert.strictEqual(r.full, true);
  assert.strictEqual(r.saved, false);
  assert.strictEqual(r.list.length, 10);
  // Removing still works when full.
  assert.strictEqual(bookmarks.toggle(list, '10000', 'S').list.length, 9);
});

test('a code that isn\'t 5 digits is never saved', () => {
  const r = bookmarks.toggle([], '123', 'Bad');
  assert.deepStrictEqual(r.list, []);
  assert.strictEqual(r.saved, false);
});

test('a missing name is kept as empty, and a long one cut to 31 characters', () => {
  assert.strictEqual(bookmarks.toggle([], '83139', undefined).list[0].name, '');
  const long = 'Opp Mandai Crematorium & Columbarium';
  assert.strictEqual(bookmarks.toggle([], '83139', long).list[0].name, long.slice(0, 31));
});

test('saves and loads; damaged or another version gives none, bad entries dropped', () => {
  const storage = fakeStorage();
  bookmarks.save(storage, [{ code: '83139', name: 'Opp Blk 1' }]);
  assert.deepStrictEqual(bookmarks.load(storage), [{ code: '83139', name: 'Opp Blk 1' }]);

  storage.setItem(bookmarks.STORAGE_KEY, '{nope');
  assert.deepStrictEqual(bookmarks.load(storage), []);
  storage.setItem(bookmarks.STORAGE_KEY, JSON.stringify({ version: 9, list: [{ code: '83139', name: 'X' }] }));
  assert.deepStrictEqual(bookmarks.load(storage), []);
  storage.setItem(bookmarks.STORAGE_KEY, JSON.stringify({
    version: 1, list: [{ code: '1', name: 'Bad' }, null, { code: '83139', name: 'Good' }, { code: '83139', name: 'Again' }],
  }));
  assert.deepStrictEqual(bookmarks.load(storage), [{ code: '83139', name: 'Good' }]);
});

test('is a code saved?', () => {
  const list = [{ code: '83139', name: 'A' }];
  assert.strictEqual(bookmarks.isSaved(list, '83139'), true);
  assert.strictEqual(bookmarks.isSaved(list, '01012'), false);
});

test('the list goes to the watch like Nearby, with no distances', () => {
  const message = bookmarks.listMessage([{ code: '83139', name: 'Opp Blk 1' }]);
  assert.strictEqual(message.Cmd, CMD.BOOKMARK_LIST);
  assert.deepStrictEqual(message.Stops.slice(0, 8), [1, 56, 51, 49, 51, 57, 0xff, 0xff]);
  assert.strictEqual(message.Note, '');
  assert.strictEqual(bookmarks.listMessage([]).Note, bookmarks.NOTES.NONE);
});

test('after holding Select, the watch is told the new state', () => {
  assert.deepStrictEqual(bookmarks.stateMessage('83139', { saved: true, full: false }), {
    Cmd: CMD.BOOKMARK_STATE, StopCode: '83139', Saved: 1, Note: '',
  });
  assert.deepStrictEqual(bookmarks.stateMessage('83139', { saved: false, full: true }), {
    Cmd: CMD.BOOKMARK_STATE, StopCode: '83139', Saved: 0, Note: bookmarks.NOTES.FULL,
  });
});

test('every note fits the watch (47 characters)', () => {
  for (const note of Object.values(bookmarks.NOTES)) assert.ok(note.length <= 47, note);
});
