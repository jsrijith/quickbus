// Bookmarks: stops saved from the watch (hold Select on a stop), kept on the
// phone. Pure: storage is passed in, so it is tested in Node
// (tests/pkjs/bookmarks.test.js).

var protocol = require('./protocol');
var nearby = require('./nearby');

var STORAGE_KEY = 'quickbus-bookmarks';
var VERSION = 1;
var MAX = 10;  // MAX_LIST_STOPS on the watch
var MAX_NAME = 31;

// Lines for the watch (it keeps 47 characters).
var NOTES = {
  NONE: 'Hold Select on a stop to bookmark it',
  FULL: 'Bookmarks are full (10)',
};

function isStopCode(code) {
  return /^\d{5}$/.test(String(code));
}

function isSaved(list, code) {
  for (var i = 0; i < list.length; i++) {
    if (list[i].code === code) {
      return true;
    }
  }
  return false;
}

// Saves `code` if it isn't saved, or removes it if it is. Returns
// { list, saved, full }: the new list, whether the stop is now saved, and
// whether it couldn't be because the list is full.
function toggle(list, code, name) {
  code = String(code);
  if (isSaved(list, code)) {
    return {
      list: list.filter(function (b) { return b.code !== code; }),
      saved: false,
      full: false,
    };
  }
  if (!isStopCode(code)) {
    return { list: list, saved: false, full: false };
  }
  if (list.length >= MAX) {
    return { list: list, saved: false, full: true };
  }
  var entry = { code: code, name: String(name || '').slice(0, MAX_NAME) };
  return { list: list.concat([entry]), saved: true, full: false };
}

function save(storage, list) {
  storage.setItem(STORAGE_KEY, JSON.stringify({ version: VERSION, list: list }));
}

// The saved list, checked again: damaged or another version gives none, and
// bad or repeated entries are dropped.
function load(storage) {
  var stored;
  try {
    stored = JSON.parse(storage.getItem(STORAGE_KEY));
  } catch (e) {
    return [];
  }
  if (!stored || stored.version !== VERSION || !(stored.list instanceof Array)) {
    return [];
  }
  var list = [];
  for (var i = 0; i < stored.list.length && list.length < MAX; i++) {
    var b = stored.list[i];
    if (b && isStopCode(b.code) && typeof b.name === 'string' && !isSaved(list, b.code)) {
      list.push({ code: b.code, name: b.name.slice(0, MAX_NAME) });
    }
  }
  return list;
}

// The list for the watch's Bookmarks screen, in Nearby's format.
function listMessage(list) {
  var message = nearby.listMessage(list.map(function (b) {
    return { stop: b };
  }), list.length ? '' : NOTES.NONE);
  message.Cmd = protocol.CMD.BOOKMARK_LIST;
  return message;
}

// The answer to holding Select: whether the stop is now saved.
function stateMessage(code, result) {
  return {
    Cmd: protocol.CMD.BOOKMARK_STATE,
    StopCode: String(code),
    Saved: result.saved ? 1 : 0,
    Note: result.full ? NOTES.FULL : '',
  };
}

module.exports = {
  STORAGE_KEY: STORAGE_KEY,
  NOTES: NOTES,
  isSaved: isSaved,
  toggle: toggle,
  save: save,
  load: load,
  listMessage: listMessage,
  stateMessage: stateMessage,
};
