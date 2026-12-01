# QuickBus

One-click Singapore bus arrival times for the Pebble Time 2. Open the app and see when your buses come to your preset stop, using live data from LTA DataMall.

Work in progress. Coming: favourite stops set from the phone, Nearby stops and bookmarks.

## Building

Needs [pebble-tool](https://developer.repebble.com) and the Pebble SDK.

```sh
pebble build
pebble install --emulator emery       # emulator
pebble install --phone <phone-ip>     # watch, through the Pebble phone app
```

## Layout

```
src/c/       watch app (C)
src/pkjs/    phone side (PebbleKit JS): talks to LTA DataMall
package.json app metadata, platforms, permissions and message keys
wscript      build rules from the SDK
```
