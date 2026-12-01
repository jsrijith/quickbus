#!/usr/bin/env node
// Downloads LTA's whole bus stop list on the PC, using the same stops.js the
// phone runs, and reports its size: how much the phone has to store.
//
//   node scripts/lta_stops.js            count, size and a few stops
//   node scripts/lta_stops.js 83139      also look up one code
//
// The key is read as scripts/lta_arrivals.js does (LTA_KEY, or
// ~/.config/quickbus/lta_key) and never printed.

const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');

const stops = require('../src/pkjs/stops');
const lta = require('../src/pkjs/lta');

const KEY_FILE = path.join(os.homedir(), '.config', 'quickbus', 'lta_key');

function readKey() {
  if (process.env.LTA_KEY) return process.env.LTA_KEY.trim();
  return fs.existsSync(KEY_FILE) ? fs.readFileSync(KEY_FILE, 'utf8').trim() : '';
}

// lta.getJson's shape, on Node's fetch.
async function getJson(apiKey, url, callback) {
  try {
    const response = await fetch(url, { headers: { AccountKey: apiKey, accept: 'application/json' } });
    const result = lta.readResponse(response.status, await response.text());
    callback(result.error, result.data);
  } catch (e) {
    callback({ kind: 'network' }, null);
  }
}

const key = readKey();
if (!key) {
  console.error(`No key: set LTA_KEY, or put it in ${KEY_FILE}`);
  process.exit(1);
}

const started = Date.now();
let pages = 0;
stops.download(key, (k, url, cb) => { pages++; getJson(k, url, cb); }, (error, list) => {
  if (error) {
    console.error('Failed:', error);
    process.exit(1);
  }
  const packed = stops.pack(list);
  console.log(`${list.length} stops in ${pages} pages, ${Date.now() - started} ms`);
  console.log(`Stored on the phone as ${packed.length} characters ` +
              `(${Math.round(packed.length / 1024)} KB), against ` +
              `${Math.round(JSON.stringify(list).length / 1024)} KB as JSON`);
  console.log('First stops:', list.slice(0, 3));
  const longest = list.reduce((a, s) => (s.name.length > a.name.length ? s : a), list[0]);
  console.log(`Longest name (${longest.name.length} characters): "${longest.name}"`);
  const code = process.argv[2];
  if (code) {
    console.log(`Stop ${code}:`, stops.makeIndex(list).find(code));
  }
});
