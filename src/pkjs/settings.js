// The app's settings: the LTA key and up to 4 slots, each a stop with a name
// and the buses chosen there. Pure: storage is passed in (localStorage on the
// phone), so it is tested in Node (tests/pkjs/settings.test.js).
//
// The settings stay on the phone. The key is never sent to the watch.

var STORAGE_KEY = 'quickbus-settings';
var VERSION = 1;
var MAX_SLOTS = 4;
var MAX_SERVICES = 16;      // MAX_BUS_ROWS on the watch
var MAX_SERVICE_LENGTH = 5;

function emptySettings() {
  return { apiKey: '', slots: [] };
}

// A form field's text, whether Clay gave { value: x } or just x.
function field(form, name) {
  var item = form ? form[name] : undefined;
  if (item !== null && typeof item === 'object') {
    item = item.value;
  }
  return item === undefined || item === null ? '' : String(item).trim();
}

function isStopCode(code) {
  return /^\d{5}$/.test(code);
}

// "10, 20 960e" -> ['10', '20', '960e'], each once, ignoring case.
// Problems are added to `problems`, prefixed with `label`.
function readServices(text, label, problems) {
  var parts = text.split(/[\s,]+/);
  var services = [];
  var seen = {};
  for (var i = 0; i < parts.length; i++) {
    var service = parts[i];
    var key = service.toLowerCase();
    if (service === '' || seen[key]) {
      continue;
    }
    if (service.length > MAX_SERVICE_LENGTH) {
      problems.push(label + ': "' + service + '" is too long for a bus number');
      continue;
    }
    seen[key] = true;
    services.push(service);
  }
  if (services.length > MAX_SERVICES) {
    problems.push(label + ': only the first ' + MAX_SERVICES + ' buses are kept');
    services = services.slice(0, MAX_SERVICES);
  }
  return services;
}

// Turns the settings page's form (Clay's getSettings(response, false)) into
// settings. Returns { settings, problems }: problems are short sentences about
// anything left out, for the log and, later, the watch.
function readForm(form) {
  var problems = [];
  var result = emptySettings();
  result.apiKey = field(form, 'LtaKey');

  for (var n = 1; n <= MAX_SLOTS; n++) {
    var label = 'Slot ' + n;
    var name = field(form, 'Slot' + n + 'Name');
    var code = field(form, 'Slot' + n + 'Code').replace(/\s+/g, '');
    var buses = field(form, 'Slot' + n + 'Buses');

    if (code === '') {
      if (name !== '' || buses !== '') {
        problems.push(label + ': no stop code');
      }
      continue;
    }
    if (!isStopCode(code)) {
      problems.push(label + ': the stop code must be 5 digits');
      continue;
    }
    result.slots.push({
      name: name || label,
      code: code,
      services: readServices(buses, label, problems),
    });
  }

  if (result.apiKey === '') {
    problems.push('No LTA key');
  }
  return { settings: result, problems: problems };
}

function isSlot(slot) {
  if (!slot || typeof slot.name !== 'string' || !isStopCode(slot.code) ||
      !(slot.services instanceof Array)) {
    return false;
  }
  for (var i = 0; i < slot.services.length; i++) {
    if (typeof slot.services[i] !== 'string') {
      return false;
    }
  }
  return true;
}

function save(storage, settings) {
  storage.setItem(STORAGE_KEY, JSON.stringify({
    version: VERSION,
    apiKey: settings.apiKey,
    slots: settings.slots,
  }));
}

// The saved settings, checked again: anything damaged falls back to empty
// settings, or to dropping just the bad slot.
function load(storage) {
  var stored;
  try {
    stored = JSON.parse(storage.getItem(STORAGE_KEY));
  } catch (e) {
    return emptySettings();
  }
  if (!stored || stored.version !== VERSION) {
    return emptySettings();
  }

  var result = emptySettings();
  result.apiKey = typeof stored.apiKey === 'string' ? stored.apiKey : '';
  var slots = stored.slots instanceof Array ? stored.slots : [];
  for (var i = 0; i < slots.length && result.slots.length < MAX_SLOTS; i++) {
    if (isSlot(slots[i])) {
      result.slots.push({
        name: slots[i].name,
        code: slots[i].code,
        services: slots[i].services.slice(0, MAX_SERVICES),
      });
    }
  }
  return result;
}

// The slots as stops for the watch, each chosen bus with no times yet: what
// the home screen shows before LTA answers.
function stopsWithoutTimes(settings) {
  return settings.slots.map(function (slot) {
    return {
      code: slot.code,
      name: slot.name,
      rows: slot.services.map(function (service) {
        return { service: service, next: [0, 0, 0], load: [0, 0, 0], type: [0, 0, 0] };
      }),
    };
  });
}

module.exports = {
  STORAGE_KEY: STORAGE_KEY,
  readForm: readForm,
  stopsWithoutTimes: stopsWithoutTimes,
  save: save,
  load: load,
};
