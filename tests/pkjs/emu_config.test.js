// The settings page in the emulator. Clay sends it through an old Pebble
// helper page that browsers no longer let reach pebble-tool, so the emulator
// opens the page itself instead.

const test = require('node:test');
const assert = require('node:assert');

const emuConfig = require('../../src/pkjs/emu_config');

const OLD_HELPER = 'http://clay.pebble.com.s3-website-us-west-2.amazonaws.com/#';

// The start of Clay's page, as its generateUrl() builds it for the emulator.
const PAGE = '<html><head><script>window.returnTo="$$RETURN_TO$$",' +
  'window.clayConfig=[{"type":"input","label":"Cost $$ & 100%"}]</script></head></html>';

function clayEmulatorUrl(html) {
  return OLD_HELPER + encodeURIComponent(html);
}

function pageOf(dataUrl) {
  const prefix = 'data:text/html;charset=utf-8,';
  assert.ok(dataUrl.startsWith(prefix), dataUrl.slice(0, 60));
  return decodeURIComponent(dataUrl.slice(prefix.length));
}

// Runs the page's return-address code as the browser would, with `search`
// as the page's location.search.
function returnToFor(html, search) {
  const expr = /window\.returnTo=(.*),window\.clayConfig=/.exec(html)[1];
  return new Function('location', 'return ' + expr)({ search: search });
}

test('the old helper link becomes the page itself', () => {
  const html = pageOf(emuConfig.directUrl(clayEmulatorUrl(PAGE)));
  assert.ok(!html.includes('$$RETURN_TO$$'), 'placeholder left in the page');
  // Everything else is untouched, $ signs and all.
  assert.ok(html.includes('window.clayConfig=[{"type":"input","label":"Cost $$ & 100%"}]'));
});

test('the page sends the form to the address pebble-tool gives it', () => {
  const html = pageOf(emuConfig.directUrl(clayEmulatorUrl(PAGE)));
  // pebble-tool adds this, unencoded, when it opens the page.
  assert.strictEqual(returnToFor(html, '?return_to=http://localhost:50123/close?'),
                     'http://localhost:50123/close?');
  assert.strictEqual(returnToFor(html, '?a=1&return_to=http%3A%2F%2Flocalhost%3A1%2Fclose%3F'),
                     'http://localhost:1/close?');
  // Before pebble-tool's script adds it: Clay's own default.
  assert.strictEqual(returnToFor(html, ''), 'pebblejs://close#');
});

test('any other URL is left as it is', () => {
  const phone = 'data:text/html;charset=utf-8,' + encodeURIComponent('<html></html>');
  assert.strictEqual(emuConfig.directUrl(phone), phone);
  assert.strictEqual(emuConfig.directUrl('https://example.com/#x'), 'https://example.com/#x');
});
