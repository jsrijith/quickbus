// The LTA DataMall client: building the request, and turning what comes back
// into either data or a clear error. The network itself is faked.

const test = require('node:test');
const assert = require('node:assert');

const lta = require('../../src/pkjs/lta');

const KEY = 'test-key-not-real';

test('builds the Bus Arrival request', () => {
  assert.deepStrictEqual(lta.arrivalRequest(KEY, '83139'), {
    url: 'https://datamall2.mytransport.sg/ltaodataservice/v3/BusArrival?BusStopCode=83139',
    headers: { AccountKey: KEY, accept: 'application/json' },
  });
});

test('refuses a missing key or a stop code that isn\'t 5 digits, before any request', () => {
  assert.deepStrictEqual(lta.checkArrivalInput('', '83139'), { kind: 'no-key' });
  assert.deepStrictEqual(lta.checkArrivalInput(null, '83139'), { kind: 'no-key' });
  assert.deepStrictEqual(lta.checkArrivalInput(KEY, '8313'), { kind: 'bad-code' });
  assert.deepStrictEqual(lta.checkArrivalInput(KEY, '8313a'), { kind: 'bad-code' });
  assert.deepStrictEqual(lta.checkArrivalInput(KEY, '831390'), { kind: 'bad-code' });
  assert.strictEqual(lta.checkArrivalInput(KEY, '83139'), null);
});

test('reads a successful response', () => {
  const result = lta.readResponse(200, '{"BusStopCode":"83139","Services":[]}');
  assert.deepStrictEqual(result, { error: null, data: { BusStopCode: '83139', Services: [] } });
});

test('a rejected key is reported as such', () => {
  assert.deepStrictEqual(lta.readResponse(401, '').error, { kind: 'bad-key', status: 401 });
  assert.deepStrictEqual(lta.readResponse(403, '').error, { kind: 'bad-key', status: 403 });
});

test('other HTTP failures keep their status', () => {
  assert.deepStrictEqual(lta.readResponse(500, 'oops').error, { kind: 'http', status: 500 });
  assert.deepStrictEqual(lta.readResponse(429, '').error, { kind: 'http', status: 429 });
});

test('a body that isn\'t JSON is a bad response', () => {
  assert.deepStrictEqual(lta.readResponse(200, '<html>maintenance</html>').error, { kind: 'bad-response' });
});

test('an empty body is LTA saying nothing is running: no services', () => {
  assert.deepStrictEqual(lta.readResponse(200, '').data, { Services: [] });
});

// A fake XMLHttpRequest, recording what was asked and answering on demand.
function fakeXhrClass() {
  const made = [];
  class FakeXhr {
    constructor() {
      this.headers = {};
      made.push(this);
    }
    open(method, url) { this.method = method; this.url = url; }
    setRequestHeader(name, value) { this.headers[name] = value; }
    send() { this.sent = true; }
    respond(status, body) { this.status = status; this.responseText = body; this.onload(); }
  }
  return { FakeXhr, made };
}

test('getBusArrival sends the request and reports the data', () => {
  const { FakeXhr, made } = fakeXhrClass();
  let result = null;
  lta.getBusArrival(KEY, '83139', (error, data) => { result = { error, data }; }, { Xhr: FakeXhr });

  assert.strictEqual(made.length, 1);
  assert.strictEqual(made[0].method, 'GET');
  assert.strictEqual(made[0].url, lta.arrivalRequest(KEY, '83139').url);
  assert.strictEqual(made[0].headers.AccountKey, KEY);
  assert.ok(made[0].sent);

  made[0].respond(200, '{"Services":[]}');
  assert.deepStrictEqual(result, { error: null, data: { Services: [] } });
});

test('getBusArrival reports a bad code without making a request', () => {
  const { FakeXhr, made } = fakeXhrClass();
  let error = null;
  lta.getBusArrival(KEY, '12', (e) => { error = e; }, { Xhr: FakeXhr });
  assert.strictEqual(made.length, 0);
  assert.deepStrictEqual(error, { kind: 'bad-code' });
});

test('getBusArrival reports a network failure and a timeout', () => {
  const { FakeXhr, made } = fakeXhrClass();
  const errors = [];
  lta.getBusArrival(KEY, '83139', (e) => errors.push(e), { Xhr: FakeXhr });
  lta.getBusArrival(KEY, '83139', (e) => errors.push(e), { Xhr: FakeXhr, timeoutMs: 5000 });
  assert.strictEqual(made[1].timeout, 5000);
  made[0].onerror();
  made[1].ontimeout();
  assert.deepStrictEqual(errors, [{ kind: 'network' }, { kind: 'timeout' }]);
});

test('getBusArrival answers only once, whatever the request does', () => {
  const { FakeXhr, made } = fakeXhrClass();
  let calls = 0;
  lta.getBusArrival(KEY, '83139', () => { calls++; }, { Xhr: FakeXhr });
  made[0].ontimeout();
  made[0].respond(200, '{}');
  assert.strictEqual(calls, 1);
});

test('getJson fetches any DataMall URL with the key, the same way', () => {
  const { FakeXhr, made } = fakeXhrClass();
  let result = null;
  const url = 'https://datamall2.mytransport.sg/ltaodataservice/BusStops?$skip=500';
  lta.getJson(KEY, url, (error, data) => { result = { error, data }; }, { Xhr: FakeXhr });
  assert.strictEqual(made[0].url, url);
  assert.strictEqual(made[0].headers.AccountKey, KEY);
  made[0].respond(200, '{"value":[]}');
  assert.deepStrictEqual(result, { error: null, data: { value: [] } });
});

test('getJson without a key asks nothing', () => {
  const { FakeXhr, made } = fakeXhrClass();
  let error = null;
  lta.getJson('', 'https://example.invalid/', (e) => { error = e; }, { Xhr: FakeXhr });
  assert.strictEqual(made.length, 0);
  assert.deepStrictEqual(error, { kind: 'no-key' });
});
