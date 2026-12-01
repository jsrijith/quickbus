// The LTA DataMall client. Tested in Node (tests/pkjs/lta.test.js): the
// request is built and the answer read by pure functions, and the request
// object (XMLHttpRequest on the phone) can be replaced with a fake.
//
// LTA's API User Guide, section 2.1: GET .../v3/BusArrival?BusStopCode=...,
// with the key in the AccountKey header. The data updates every 20 seconds.
//
// The key comes from the settings on the phone. Never log it, and never put
// a real one in a file in this repo.

var ARRIVAL_URL = 'https://datamall2.mytransport.sg/ltaodataservice/v3/BusArrival';
var DEFAULT_TIMEOUT_MS = 10000;

// Errors are plain objects with a `kind`:
//   no-key        no key in the settings
//   bad-code      the stop code isn't 5 digits
//   bad-key       LTA refused the key (401 or 403)
//   http          any other HTTP failure, with its status
//   bad-response  the answer wasn't JSON
//   network       no connection
//   timeout       no answer in time

function checkArrivalInput(apiKey, stopCode) {
  if (!apiKey) {
    return { kind: 'no-key' };
  }
  if (!/^\d{5}$/.test(String(stopCode))) {
    return { kind: 'bad-code' };
  }
  return null;
}

function arrivalRequest(apiKey, stopCode) {
  return {
    url: ARRIVAL_URL + '?BusStopCode=' + encodeURIComponent(stopCode),
    headers: { AccountKey: apiKey, accept: 'application/json' },
  };
}

// Returns { error, data }, exactly one of them set.
function readResponse(status, body) {
  if (status === 401 || status === 403) {
    return { error: { kind: 'bad-key', status: status }, data: null };
  }
  if (status < 200 || status >= 300) {
    return { error: { kind: 'http', status: status }, data: null };
  }
  // LTA's guide: when nothing is running, "there will be no response".
  if (!body || !String(body).trim()) {
    return { error: null, data: { Services: [] } };
  }
  try {
    return { error: null, data: JSON.parse(body) };
  } catch (e) {
    return { error: { kind: 'bad-response' }, data: null };
  }
}

// Fetches any DataMall URL with the key, then calls callback(error, data)
// once. options: { Xhr, timeoutMs }.
function getJson(apiKey, url, callback, options) {
  options = options || {};
  if (!apiKey) {
    callback({ kind: 'no-key' }, null);
    return;
  }

  var answered = false;
  function answer(error, data) {
    if (!answered) {
      answered = true;
      callback(error, data);
    }
  }

  var Xhr = options.Xhr || XMLHttpRequest;
  var xhr = new Xhr();
  xhr.open('GET', url);
  xhr.setRequestHeader('AccountKey', apiKey);
  xhr.setRequestHeader('accept', 'application/json');
  xhr.timeout = options.timeoutMs || DEFAULT_TIMEOUT_MS;
  xhr.onload = function () {
    var result = readResponse(xhr.status, xhr.responseText);
    answer(result.error, result.data);
  };
  xhr.onerror = function () { answer({ kind: 'network' }, null); };
  xhr.ontimeout = function () { answer({ kind: 'timeout' }, null); };
  xhr.send();
}

// Fetches the arrivals at one stop, then calls callback(error, data) once.
// options: { Xhr, timeoutMs }.
function getBusArrival(apiKey, stopCode, callback, options) {
  var bad = checkArrivalInput(apiKey, stopCode);
  if (bad) {
    callback(bad, null);
    return;
  }
  getJson(apiKey, arrivalRequest(apiKey, stopCode).url, callback, options);
}

module.exports = {
  arrivalRequest: arrivalRequest,
  checkArrivalInput: checkArrivalInput,
  readResponse: readResponse,
  getJson: getJson,
  getBusArrival: getBusArrival,
};
