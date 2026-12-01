#!/usr/bin/env node
// Fetches a stop's live arrivals from LTA DataMall on the PC, using the same
// lta.js and parse.js the phone runs, and prints them as the watch would show
// them. For trying the API and recording fixtures; the app doesn't use it.
//
//   node scripts/lta_arrivals.js 83139            every bus at stop 83139
//   node scripts/lta_arrivals.js 83139 15,150     only those buses, in that order
//   node scripts/lta_arrivals.js 83139 --save x   also save the raw response to
//                                                 tests/fixtures/lta/recorded/x.json
//
// The key is read from the LTA_KEY environment variable, or else from
// ~/.config/quickbus/lta_key (outside the repo; chmod 600 it). It is never
// printed, and the saved response doesn't contain it.

const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');

const lta = require('../src/pkjs/lta');
const { parseArrivals } = require('../src/pkjs/parse');

const KEY_FILE = path.join(os.homedir(), '.config', 'quickbus', 'lta_key');
const LOADS = ['', 'seats', 'standing', 'limited'];

function readKey() {
  if (process.env.LTA_KEY) {
    return { key: process.env.LTA_KEY.trim(), from: 'LTA_KEY' };
  }
  if (fs.existsSync(KEY_FILE)) {
    return { key: fs.readFileSync(KEY_FILE, 'utf8').trim(), from: KEY_FILE };
  }
  return { key: '', from: null };
}

// The same rule as the watch's time_fmt: round down, "Arr" under a minute.
function minutes(arrival, now) {
  if (!arrival) return '-';
  const m = Math.floor((arrival - now) / 60);
  return m < 1 ? 'Arr' : m >= 60 ? '60+' : String(m);
}

async function main() {
  const args = process.argv.slice(2);
  const saveAt = args.indexOf('--save');
  const saveName = saveAt >= 0 ? args.splice(saveAt, 2)[1] : null;
  const [stopCode, servicesArg] = args;
  const chosen = servicesArg ? servicesArg.split(',') : [];

  const { key, from } = readKey();
  const bad = lta.checkArrivalInput(key, stopCode);
  if (bad) {
    console.error(bad.kind === 'no-key'
      ? `No key: set LTA_KEY, or put it in ${KEY_FILE}`
      : 'Usage: node scripts/lta_arrivals.js <5-digit stop code> [10,20] [--save name]');
    process.exit(1);
  }
  console.log(`Key from ${from}`);

  const request = lta.arrivalRequest(key, stopCode);
  const started = Date.now();
  const response = await fetch(request.url, { headers: request.headers });
  const body = await response.text();
  const result = lta.readResponse(response.status, body);
  console.log(`HTTP ${response.status} in ${Date.now() - started} ms`);
  if (result.error) {
    console.error('Error:', result.error);
    process.exit(1);
  }

  if (saveName) {
    if (!/^[\w-]+$/.test(saveName)) {
      console.error('Save name: letters, digits, - and _ only');
      process.exit(1);
    }
    const dir = path.join(__dirname, '..', 'tests', 'fixtures', 'lta', 'recorded');
    fs.mkdirSync(dir, { recursive: true });
    const file = path.join(dir, saveName + '.json');
    fs.writeFileSync(file, JSON.stringify(result.data, null, 2) + '\n');
    console.log(`Saved ${path.relative(process.cwd(), file)}`);
  }

  const now = Math.floor(Date.now() / 1000);
  const rows = parseArrivals(result.data, chosen);
  console.log(`\nStop ${stopCode}: ${rows.length} bus(es)`);
  for (const row of rows) {
    const times = row.next.map((t) => minutes(t, now).padStart(4)).join('');
    const loads = row.load.map((l) => (LOADS[l] || '').padEnd(9)).join('');
    console.log(`  ${row.service.padEnd(5)}${times}    ${loads}`);
  }
}

main().catch((e) => {
  console.error('Failed:', e.message);
  process.exit(1);
});
